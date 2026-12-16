
=====
Usage
=====

The project provides two main executable variants:

1. **Non-GUI version** — Command-line or interactive console interface.  
2. **GUI version** — Graphical interface for parameter configuration.

.. note::

   The **working directory** of the program is always the **root directory of the program installation**.  
   All relative paths used in configuration files or command-line options are resolved with respect to this directory.

Both share the same internal logic and configuration parameters,  
but differ in how user input is provided:

- The **Non-GUI version** can receive parameters through the **command line**  
  or request them **interactively** if some parameters are missing.
- The **GUI version** provides a **visual interface** to specify the same parameters.

On Windows, when the Non-GUI executable opens its own interactive console (for
example, when launched by double-clicking it), it waits for a key before
closing so that its output and errors remain visible. It does not wait when run
in an existing console or with redirected input or output. On other platforms,
console closing is controlled by the terminal or launcher.

Each version can also be compiled in two **build modes**:

- **Normal build** — Prioritizes numerical accuracy.  
- **Fast build** — Prioritizes performance, allowing small precision trade-offs.

Command-line Options
====================

The Non-GUI version accepts the following options:

.. code-block:: text

    Options:
      --mode <string>               Execution mode: FromConfig, FromTextCheckpoint or FromBinaryCheckpoint (prompts if omitted)
      -I, --input_config <string>   Input configuration directory
      -O, --output_folder <string>  Output folder (optional)
      --silent                      Run the program in silent mode
      --parallel <integer>          Number of threads (0 prompts interactively)
      -h, --help                    Print usage information

The GUI's **Threads** selector includes one slot reserved for the interface,
so its simulation arena has one fewer slot than the selected total. See
:ref:`parallelization-guide` for limits, CLI behavior and implementation details.

Modes of Execution
==================

The ``--mode`` parameter defines how the simulation is initialized.  
It directly affects the interpretation of the ``--input_config`` argument.
If ``--mode`` is omitted, the Non-GUI version asks you to select a mode. For
non-interactive runs, provide one of the mode names explicitly.

.. list-table::
   :header-rows: 1
   :widths: 25 30 45

   * - Mode
     - Input Type
     - Description
   * - ``FromConfig``
     - Initial world configuration
     - The ``--input_config`` path must point to a directory containing  
       JSON files that describe the **initial state** of the simulation world.
   * - ``FromTextCheckpoint``
     - Checkpoint (text format)
     - The ``--input_config`` path must point to a directory containing:  
       
       1. A **checkpoint file in text format**, representing the state of a previous simulation.  
       2. One or more **JSON files** defining modifications to apply  
          to that checkpoint before resuming the simulation.
   * - ``FromBinaryCheckpoint``
     - Checkpoint (binary format)
     - The ``--input_config`` path must point to a directory containing:  
       
       1. A **checkpoint file in binary format**, representing the state of a previous simulation.  
       2. One or more **JSON files** describing adjustments or updates  
          to apply before resuming execution.

See :ref:`configuration` for details on the expected directory structure.

Output Folder
=============

The ``--output_folder`` parameter specifies where simulation results are saved.  

- If **provided**, its value must be a valid directory path.  
- If **omitted**, the program automatically suggests a **default output path**,  
  displayed to the user through the console (Non-GUI) or interface (GUI).  

The default path depends on the **operating system**, for example:

- On Windows: ``C:\Users\<user>\Documents\Weaver\<version>\<edition>\output``
- On Linux: ``/home/<user>/Documents/Weaver/<version>/<edition>/output``
- On macOS: ``/Users/<user>/Documents/Weaver/<version>/<edition>/output``

Each installed release uses its own version and edition folder. For example,
Weaver ``26.10.02`` Desktop and Server use separate output folders, and both
can coexist with Weaver ``26.11.23`` Desktop.

Example:

.. code-block:: bash

    # Default behavior (output folder suggested automatically)
    ./Weaver-non-gui.exe --mode FromConfig --input_config ./configs/initial_world

    # Custom output folder
    ./Weaver-non-gui-fast.exe --mode FromTextCheckpoint \
                 --input_config ./configs/world_from_text_checkpoint \
                 --output_folder ./results/resumed_simulation

Interactive Input (Non-GUI)
===========================

If some parameters are not provided through the command line,  
the program will request them interactively:

.. code-block:: text

    > ./Weaver-non-gui
    Select Mode:
      1) FromConfig
      2) FromTextCheckpoint
      3) FromBinaryCheckpoint
    Enter mode number: <selected number>
    ---------------------------------------------
    Please specify config directory.
    Input config: <selected path>
    ---------------------------------------------
    Please specify output directory.
    Output folder [default: "C:\Users\<user>\Documents\Weaver\<version>\<edition>\output"] (press ENTER to default): <selected path>
    ---------------------------------------------
    Please specify if you want to display the simulation output.
    Do you want to show output [Y/n]: <response>
    ---------------------------------------------
    ...


Graphical Interface (GUI)
=========================

The GUI version provides the same configuration capabilities as the Non-GUI version,  
but through a graphical interface.  

Each field in the interface corresponds to a command-line option:

- **Select run mode** → ``--mode``  
- **Input config** → ``--input_config``  
- **Output Folder** → ``--output_folder``  
- **Show Output** → ``--silent``  
- **Threads** → ``--parallel`` (with one slot reserved for the GUI)

Example launch:

.. code-block:: bash

    ./Weaver-gui.exe

    ./Weaver-gui-fast.exe

.. figure:: ../_static/images/gui_main_window.png
    :alt: Graphical interface of the program
    :align: center
    :scale: 75%

    Main window of the graphical version.  
    Users can configure the simulation parameters directly through this interface.

Summary
=======

+-------------------+----------------------------+---------------------------------------+
| Version           | Interface Type             | Build Modes                           |
+===================+============================+=======================================+
| Non-GUI           | Command-line / Interactive | Normal / Fast                         |
+-------------------+----------------------------+---------------------------------------+
| GUI               | Graphical user interface   | Normal / Fast                         |
+-------------------+----------------------------+---------------------------------------+
