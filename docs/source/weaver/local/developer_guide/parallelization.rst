.. _parallelization-guide:

==================
Parallel execution
==================

Weaver's CLI and GUI run the same model inside a oneTBB task arena. The
simulation advances through its phases in order; selected operations within a
phase can run concurrently. Parallel execution is not a separate simulation
mode, and requesting multiple threads does not make every loop parallel.

This page describes the current implementation, primarily in
``include/App/Manager/TbbManager.h``, ``TbbAdaptiveWrapper.h``,
``src/App/Model/IBM/Landscape/Landscape.cpp`` and the spatial-tree map. The
:ref:`parallel execution API <reference-api-parallelization>` contains the
Doxygen-generated declarations referenced below.

Thread configuration and entry points
=====================================

:cpp:func:`TbbManager::configure_pool <configure_pool>` uses ``std::thread::hardware_concurrency()``
with a minimum of one as its hardware limit. A positive request is capped at
that limit; zero selects the limit. It creates a oneTBB ``global_control`` and
an arena with the resulting concurrency. :cpp:func:`TbbManager::initialize_and_name_pool <initialize_and_name_pool>` runs a
small parallel loop in the arena; a :cpp:class:`TbbManager::NamedObserver` names threads entering it
``Sim_Worker_<index>`` or ``Main_IO_Worker`` for the participating non-worker
at index one. Linux names are truncated to 15 characters. These names are for
diagnostics, not dedicated roles: ``Main_IO_Worker`` is not a separate I/O
service.

CLI
---

``--parallel N`` passes the requested count to the manager without reserving a
UI slot. If omitted or set to zero, the console asks for a count; Enter selects
``hardware_concurrency()``. The interactive prompt accepts positive values up
to the reported hardware concurrency, whereas an explicit larger command-line
value is capped by the manager. The calling thread enters the arena and runs
``model->run``; it can participate in TBB work. A count of one selects the
sequential branch of the adaptive loops described below.

GUI
---

The Nana event loop runs on the UI thread. The **Threads** selector ranges from
one to the reported hardware concurrency and initially selects the maximum.
The GUI calls ``configure_pool`` with UI reservation enabled: after capping the
request, the arena receives one fewer slot than the requested total. At least
two slots are required; choosing one, or running on hardware reporting fewer
than two, causes configuration to fail. For example, a request of four gives a
simulation arena concurrency of three, not four. The UI reservation is an
accounting limit, not CPU affinity or a guarantee of dedicated cores.

Once configured, the GUI disables the start button and launches a detached
``std::thread`` that enters the simulation arena and calls ``model->run``.
An atomic ``simulationRunning`` flag prevents a second start while it runs.
Messages from the model reach the screen through the mechanism described in
:ref:`parallelization-gui-log`, and the same timer re-enables the button when
the run ends. Exceptions from the
simulation thread are queued as errors. The worker is detached, not joined by
the GUI destructor; code changing shutdown or object lifetimes must account
for that distinction.

.. _parallelization-gui-log:

Message display in the GUI
==========================

Nana widgets may only be touched from the UI thread, while the model emits
messages from the simulation thread and from oneTBB workers. The GUI therefore
never writes to the log widget from the model side: messages travel through a
queue and are displayed by the UI thread.

.. code-block:: text

   model / TBB workers          UI thread (Nana)
   -------------------          ----------------
   LogManager::emit*()
     -> GUI handler (lambda)
        -> SafeQueue::push()  ->  logUpdateTimer (100 ms)
                                    -> SafeQueue::try_pop() loop
                                    -> LogTextbox::append()

#. **Emission.** The model reports through the ``LogManager`` namespace
   (``emit``, ``emitWarning``, ``emitError``), which knows nothing about the
   view. Each call builds a ``LogMessage`` and invokes the handler installed
   with :cpp:func:`LogManager::setHandler <setHandler>`. The handler runs on the emitting
   thread, and ``LogManager`` adds no locking, so the handler must be
   thread-safe.
#. **Handler.** ``GUI::startSimulation`` installs the handler before starting
   the run. It discards messages that are not marked ``ignore_silent`` when the
   *Verbose* checkbox is off, prefixes the rest with a coloured ``[SIM]`` or
   ``[IO ]`` tag and level (``INFO``, ``WARNING``, ``ERROR``), and calls
   :cpp:func:`SafeQueue::push`. Nothing else happens on the emitting thread, so
   workers never block on the UI.
#. **Queue.** :cpp:class:`SafeQueue` wraps a ``std::queue`` with a mutex.
   ``push`` locks, appends and notifies a condition variable. The blocking
   :cpp:func:`SafeQueue::pop` waits on that condition variable, whereas
   :cpp:func:`SafeQueue::try_pop` returns immediately with ``false`` when the
   queue is empty. The GUI only uses ``try_pop``, because a blocking wait would
   freeze the event loop.
#. **Drain.** A ``nana::timer`` fires every 100 ms on the UI thread. Its
   callback pops messages until the queue is empty, appends each one to the
   ``LogTextbox`` and refreshes the widget. It also re-enables the start button
   once ``simulationRunning`` is false. Messages are therefore displayed in
   queue order with up to 100 ms of delay, and many messages are shown in a
   single refresh.
#. **Run end and errors.** The simulation thread pushes the final
   ``Simulation complete.`` message itself, or an ``[SIM][ERROR]`` message built
   from the caught exception, and only then clears ``simulationRunning``. The
   timer thus always drains the closing message before the button is
   re-enabled.

The messages carry ANSI colour codes (``LogManager::RED``, ``GREEN``,
``CYAN``, ``YELLOW`` and ``RESET``) that are meant for the CLI console; the
GUI queues the same strings unchanged.

See :cpp:class:`SafeQueue` and the *Parallel execution* section of the
:ref:`API reference <reference-api-parallelization>`.

Adaptive loops: sequential or parallel by crossover
===================================================

Most per-animal and per-cell loops do not call ``tbb::parallel_for``
directly. They go through :cpp:func:`TbbAdaptiveWrapper::Execute`, which receives the
container, a half-open range ``[start, end)``, a ``crossoverPerThread`` value
and two callbacks that perform the same operation:

* **Sequential mode** (``seqOp``): one thread processes the whole range with a
  plain ``for`` loop. It avoids the cost of creating and scheduling tasks.
* **Parallel mode** (``parOp``): the range is processed with
  ``tbb::parallel_for`` over a ``tbb::blocked_range``. oneTBB decides how to
  split the range and which threads take part.

The wrapper first clamps the range to the container size and returns if it is
empty. It then reads the arena's maximum concurrency and chooses the mode:

.. code-block:: text

   activeThreads = tbb::this_task_arena::max_concurrency()
   threshold     = activeThreads * crossoverPerThread

   parallel   if (endIndex - startIndex) >= threshold and activeThreads > 1
   sequential otherwise

Small ranges therefore stay sequential, where task overhead would cost more
than it saves, and large ranges are distributed. Because the threshold is
multiplied by the arena concurrency, the same constant adapts to the thread
count selected in the CLI or GUI; with one thread the sequential mode is always
used. Both callbacks must be equivalent and finish before the next phase starts.

The ``crossoverPerThread`` constant is passed at each call site in
``Landscape.cpp`` and differs per operation, since each has a different cost
per element (for example 1 for cell output formatting, 19 for the animals'
background actions and 1321 for the very cheap
``updateTimeStepsWithoutFood``). These values come from
``benchmarks/parallel_treshold_benchmark``, not from a general rule.

Calculating a crossover
-----------------------

For each operation, the benchmark runs the sequential and parallel versions on
the first *N* elements, using 4 threads and *N* between 1 and 2048. It takes the
median of 5 runs per mode, each in a freshly created context, and considers the
parallel version better when it is at least 5% faster. A binary search finds the
smallest *N* where this holds, and the result is divided by the thread count and
rounded up.

Example: if the smallest winning size is *N* = 76 with 4 threads, the value to
store is :math:`\lceil 76 / 4 \rceil = 19` elements per thread. With an arena
of 8 threads the wrapper then uses the parallel mode from
:math:`8 \times 19 = 152` elements; with 2 threads, from 38. The measurement is
specific to the machine and workload, so it should be repeated if the loop body
changes significantly.

The simulation phases run in sequence, and parallelism exists only inside a
phase. Some steps stay sequential regardless of size, notably predation
execution, initial animal placement and removal of dead animals. Values that
workers accumulate (maxima, counters, output text) are kept in
``tbb::enumerable_thread_specific`` containers and merged by the calling thread
after the loop, so tasks do not share them.

Spatial-tree updates
--------------------

The spatial tree has a separate form of parallelism. ``SpatialTree::update``
starts at the root with ``MAX_PARALLEL_DEPTH``, initialized as
``min(4u, mapDepth - 2u)``. A branch below that depth uses
``tbb::parallel_invoke`` for its children (see :cpp:func:`invoke_children_parallel`). At or beyond the limit it visits
children sequentially in shuffled order. In either case it updates the parent
after the child calls complete. This recursion uses the same arena as the
model; it is not governed by ``TbbAdaptiveWrapper``'s crossover thresholds.
The map update is skipped at time step zero in ``Landscape::updateMap``.

File writing
============

Worker threads never write to files. Output is split into a parallel
*formatting* stage and a serialized *writing* stage.

#. **Header.** Before the loop, the calling thread asks ``StorageBridge`` to
   open the file and write its header
   (:cpp:func:`StorageBridge::writeHeaderPackToDisk`).
#. **Formatting in parallel.** Inside the sequential or parallel callback each
   thread obtains its own ``fmt::memory_buffer`` through
   ``enumerable_thread_specific::local()`` and appends formatted text to it.
   Buffers are reserved from an estimated size, divided by the arena
   concurrency in parallel mode. No lock is needed because no buffer is shared.
#. **Writing serialized.** After the loop returns, the calling thread iterates
   over all thread buffers and passes each nonempty one to
   :cpp:func:`StorageBridge::writeContentPackToDisk`. The call appends the block to the file and clears
   the buffer, so it can be reused in the next phase.
#. **Close.** :cpp:func:`StorageBridge::writeClosePackToDisk` closes the file when its output for that
   time step is complete. Single-shot files use :cpp:func:`StorageBridge::writeFullFilePackToDisk`,
   which writes header and content and closes in one call.

There is no dedicated writer thread: the write happens synchronously on the
thread that called the wrapper, between parallel loops. Because each worker's
block is contiguous, lines are never interleaved within a record, but blocks
appear in buffer-iteration order. Row order in these files therefore does not
match the container order and can vary between runs or thread counts;
consumers should not rely on it.

``StorageBridge`` details
-------------------------

* It keeps a process-wide map of open ``FILE*`` streams keyed by path and opens
  files in append-binary mode. Each stream gets a 64 KiB buffer to reduce
  system calls. An opening failure is logged as an I/O error and the block is
  not written.
* Writes use unlocked C functions (``_fwrite_nolock`` on MSVC/MinGW,
  ``fwrite_unlocked`` on Linux, ``std::fwrite`` elsewhere), and neither the map
  nor the streams are protected by a mutex. The bridge is therefore **not
  thread-safe**: all calls must come from one thread at a time. The pattern
  above guarantees this, and new code must not call it from inside a parallel
  loop.
* In disk-output mock mode (CLI ``--enableDiskOutputMock``, GUI checkbox,
  :cpp:func:`StorageBridge::setDiskOutputMockEnabled`) the
  bridge clears the submitted buffers without opening or writing files. This
  is useful for benchmarks. Output that bypasses the bridge, such as
  checkpoints, is not mocked.

Other shared state
------------------

``TerrainCell::addAnimal``/``eraseAnimal`` and ``Landscape::registerAnimal``
lock a mutex around insertion or removal. These locks protect only those
operations, not arbitrary concurrent access to the vectors.

Randomness and reproducibility
==============================

``Random`` maintains separate 32-bit and 64-bit thread-local generators.
The first access on each thread assigns a seed using the master seed and an
atomic incrementing offset; the 64-bit generator also adds 10000. This avoids
sharing a generator between workers, but offsets and work assignment depend
on thread scheduling. Consequently the same master seed does not guarantee
identical results or output ordering across runs, thread counts or execution
modes. Initialization is performed once; changing the master seed later in
the same process is not a reset of existing thread-local engines.

When extending parallel work, keep shared mutations synchronized or confined
to a phase, reduce thread-local results only after tasks finish, and keep disk
writes serialized. Check correctness with both one and multiple arena slots,
as well as ranges below and above the relevant crossover.
