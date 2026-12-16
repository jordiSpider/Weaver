=============
Build System
=============

Weaver CLI application
======================

Weaver's CLI is the command-line application and can be built without the graphical interface. The workflow presets configure and build the CLI in one step. Run one of the commands below from the root of the Weaver source tree, after installing the requirements for that operating system. On the first configuration, vcpkg downloads and builds the dependencies for the selected preset; this requires an internet connection.

Choose a build configuration for your needs:

* **Debug** includes debug information and is intended for development.
* **Release** enables release optimizations.
* **RelWithDebInfo** combines release optimizations with debug information.
* Linux also provides a **Debug with AddressSanitizer** preset for detecting memory errors.

.. tab-set::

   .. tab-item:: Windows

      Run one command to select the configuration:

      **Debug**

      .. code-block:: powershell

         cmake --workflow --preset windows-cli-only-debug

      **Release**

      .. code-block:: powershell

         cmake --workflow --preset windows-cli-only-release

      **RelWithDebInfo**

      .. code-block:: powershell

         cmake --workflow --preset windows-cli-only-relWithDebInfo

      The CLI executable is written to ``bin/Windows/<Configuration>/WeaverCLI.exe``. The Debug build adds the ``_d`` suffix to the executable name (``WeaverCLI_d.exe``).

   .. tab-item:: Linux

      Run one command to select the configuration:
   
      **Debug**

      .. code-block:: bash

         cmake --workflow --preset linux-cli-only-debug

      **Debug with AddressSanitizer**

      .. code-block:: bash

         cmake --workflow --preset linux-cli-only-debug-asan

      **Release**

      .. code-block:: bash

         cmake --workflow --preset linux-cli-only-release

      **RelWithDebInfo**

      .. code-block:: bash

         cmake --workflow --preset linux-cli-only-relWithDebInfo

      The CLI executable is written to ``bin/Linux/<Configuration>/weaver-cli``. The AddressSanitizer build uses the ``weaver-cli_d_asan`` executable name.

Weaver GUI application
======================

The graphical interface is optional and is enabled by the full-suite presets. These workflows build both the GUI and CLI applications; they use the GUI dependencies listed under the ``gui`` vcpkg feature. Run a command from the root of the Weaver source tree, after installing the requirements for that operating system. On first configuration, vcpkg may need to download and build the GUI dependencies, so an internet connection is required.

The available configurations are **Debug**, **Release**, and **RelWithDebInfo**. Linux also provides a **Debug with AddressSanitizer** preset. Choose a single command for your operating system and configuration:

.. tab-set::

   .. tab-item:: Windows

      Run one command to select the configuration:

      **Debug**

      .. code-block:: powershell

         cmake --workflow --preset windows-full-suite-debug

      **Release**

      .. code-block:: powershell

         cmake --workflow --preset windows-full-suite-release

      **RelWithDebInfo**

      .. code-block:: powershell

         cmake --workflow --preset windows-full-suite-relWithDebInfo

      The GUI executable is written to ``bin/Windows/<Configuration>/WeaverGUI.exe``.

   .. tab-item:: Linux

      Before running these workflows, meet the **GUI** requirement under :ref:`Additional requirements for specific tasks <additional-task-requirements>`.

      Run one command to select the configuration:

      **Debug**

      .. code-block:: bash

         cmake --workflow --preset linux-full-suite-debug

      **Debug with AddressSanitizer**

      .. code-block:: bash

         cmake --workflow --preset linux-full-suite-debug-asan

      **Release**

      .. code-block:: bash

         cmake --workflow --preset linux-full-suite-release

      **RelWithDebInfo**

      .. code-block:: bash

         cmake --workflow --preset linux-full-suite-relWithDebInfo

      The GUI executable is written to ``bin/Linux/<Configuration>/weaver-gui``. The AddressSanitizer build uses the ``weaver-gui_d_asan`` executable name.

Profiler
========

For performance comparisons on Windows, build both CLI variants with **RelWithDebInfo**. This configuration enables release optimizations while retaining debug symbols, which are useful to attribute profiling results to source code. The baseline and candidate presets write their executables, libraries, and archives to separate output directories so the builds do not overwrite each other. Run each workflow from the Weaver source tree, using the baseline preset for the reference revision and the candidate preset for the revision you want to measure:

.. code-block:: powershell

   # Build the reference version
   cmake --workflow --preset windows-cli-only-relWithDebInfo-profile-baseline

   # Build the version being evaluated
   cmake --workflow --preset windows-cli-only-relWithDebInfo-profile-candidate

The executables are created at ``bin/Windows/RelWithDebInfo/profiles/baseline/WeaverCLI.exe`` and ``bin/Windows/RelWithDebInfo/profiles/candidate/WeaverCLI.exe`` respectively. Use each executable with the same input data and profiler settings when comparing results.

Benchmarks
==========

The benchmark workflows build the CLI in **Release** mode with the Google Benchmark targets enabled. The benchmark dependency is fetched through the vcpkg ``benchmarks`` feature during configuration, so the first run may require an internet connection. Run the workflow for your operating system from the root of the Weaver source tree:

.. tab-set::

   .. tab-item:: Windows

      Build the benchmark with:

      .. code-block:: powershell

         cmake --workflow --preset windows-benchmarks

      The executable is written to ``benchmarks\bin\Windows\Release\weaver_parallel_treshold_benchmark.exe``. Run it with:

      .. code-block:: powershell

         .\benchmarks\bin\Windows\Release\weaver_parallel_treshold_benchmark.exe

   .. tab-item:: Linux

      Build the benchmark with:

      .. code-block:: bash

         cmake --workflow --preset linux-benchmarks

      The executable is written to ``benchmarks/bin/Linux/Release/weaver_parallel_treshold_benchmark``. Run it with:

      .. code-block:: bash

         ./benchmarks/bin/Linux/Release/weaver_parallel_treshold_benchmark

Project checks
==============

Both workflows automate project checks, but they have different purposes: the architecture workflow checks the structure and dependencies between CMake modules, while the regression workflow runs the CLI and checks its simulation output against stored reference results. Before running either workflow, meet the **Python scripts** requirement under :ref:`Additional requirements for specific tasks <additional-task-requirements>`. Run them from the root of the Weaver source tree:

Architecture check
------------------

The platform-specific architecture preset analyses module dependencies against the project's architecture rules and baseline. It runs the ``architecture_check`` target and does not compile the Weaver CLI or GUI. Run the workflow and open its generated graph using the instructions for your operating system:

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         cmake --workflow --preset windows-architecture

      Open the generated graph in your browser:

      .. code-block:: powershell

         Start-Process .\build\Windows\windows-architecture\architecture.html

   .. tab-item:: Linux

      .. code-block:: bash

         cmake --workflow --preset linux-architecture

      Open the generated graph in your browser:

      .. code-block:: bash

         xdg-open ./build/Linux/linux-architecture/architecture.html

Each node represents a CMake module and each arrow shows an include dependency between modules. Hover over a node to see its file count, lines of code, fan-in/fan-out, instability, and cycle status. Drag nodes to rearrange the graph and use the mouse wheel to zoom; red nodes indicate modules in a cycle. The ``architecture.json`` file beside the HTML contains the underlying data, and the workflow also prints a summary and any detected violations in the terminal.

Deterministic regression check
------------------------------

The ``windows-regression`` and ``linux-regression`` presets build the platform's CLI in **Release** mode, run the fixed-seed scenario in ``tests/regression/scenario``, and compare its output with the same references in ``tests/regression/golden``. The outputs are intended to match across platforms.

The check runs the CLI with one thread. Execution times, version information, and the copied ``config/`` folder are excluded from comparison. Text outputs are kept in full for inspection, and numeric values are compared with a relative tolerance of ``1e-12``. Binary snapshots are decoded to JSON: animal counts are compared exactly and floating-point values use the same tolerance. The check never changes the references. If outputs differ, the actual differing files and a ``differences.txt`` report are saved under ``build/regression-actual/run_*``.

Build and run the regression workflow with the preset for your operating system:

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         cmake --workflow --preset windows-regression

   .. tab-item:: Linux

      .. code-block:: bash

         cmake --workflow --preset linux-regression

To rerun the check without rebuilding, run CTest from the source-tree root with the matching preset. You can also invoke the script directly with an existing Release executable. Pass ``--repeat N`` to run the scenario N times and compare every run with the same reference; for example, ``--repeat 3`` performs three runs:

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         ctest --preset windows-regression
         python tools/regression_check.py --exe .\bin\Windows\Release\WeaverCLI.exe

         # Example: repeat the scenario three times
         python tools/regression_check.py --exe .\bin\Windows\Release\WeaverCLI.exe --repeat 3

   .. tab-item:: Linux

      .. code-block:: bash

         ctest --preset linux-regression
         python tools/regression_check.py --exe ./bin/Linux/Release/weaver-cli

         # Example: repeat the scenario three times
         python tools/regression_check.py --exe ./bin/Linux/Release/weaver-cli --repeat 3

If a change intentionally alters simulation outputs, regenerate the shared references with ``--update`` using the executable built from the intended code. This replaces the files in ``tests/regression/golden``; review ``git diff -- tests/regression/golden`` before committing the updated references.

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         python tools/regression_check.py --exe .\bin\Windows\Release\WeaverCLI.exe --update

   .. tab-item:: Linux

      .. code-block:: bash

         python tools/regression_check.py --exe ./bin/Linux/Release/weaver-cli --update

C++ test suites
===============

Windows and Linux provide unit-test and functional-test workflows. Linux also has a separate unit-test coverage workflow.

Unit tests
----------

The ``windows-unit-tests`` and ``linux-unit-tests`` presets build the C++ unit-test executable in **Debug** mode and run the unit suite.

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         cmake --workflow --preset windows-unit-tests

   .. tab-item:: Linux

      .. code-block:: bash

         cmake --workflow --preset linux-unit-tests

To rerun the tests after the workflow has configured and built them, use the matching CTest preset:

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         ctest --preset windows-unit-tests

   .. tab-item:: Linux

      .. code-block:: bash

         ctest --preset linux-unit-tests

Linux unit-test coverage
------------------------

The ``linux-unit-coverage`` preset builds the C++ unit tests with GCC coverage instrumentation, runs them, and generates overall and serialization-specific coverage reports. Before running it, meet the **Python scripts** and **Code coverage** requirements under :ref:`Additional requirements for specific tasks <additional-task-requirements>`:

.. code-block:: bash

   cmake --workflow --preset linux-unit-coverage

After the workflow completes, open ``build/Linux/linux-unit-coverage/coverage/index.html`` for the overall coverage report or ``build/Linux/linux-unit-coverage/coverage/serialization.html`` for the serialization-function report.

Functional tests
----------------

The ``windows-functional-tests`` and ``linux-functional-tests`` presets build the CLI in **RelWithDebInfo** mode and run end-to-end tests, including text and binary checkpoint generation, restoration and comparison, plus configuration-change scenarios. These tests are driven by Python scripts, so meet the **Python scripts** requirement under :ref:`Additional requirements for specific tasks <additional-task-requirements>`. Run the matching workflow:

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         cmake --workflow --preset windows-functional-tests

   .. tab-item:: Linux

      .. code-block:: bash

         cmake --workflow --preset linux-functional-tests

To rerun the suite without rebuilding, use the matching CTest preset:

.. tab-set::

   .. tab-item:: Windows

      .. code-block:: powershell

         ctest --preset windows-functional-tests

   .. tab-item:: Linux

      .. code-block:: bash

         ctest --preset linux-functional-tests

Installer packages
==================

The packaging workflows configure the selected build, compile it in **Release** mode, and create installer packages. The server variant contains the CLI; the desktop variant contains both the CLI and GUI. Both Windows presets include the ``weaverR`` package in the installer as a private R library rather than installing it into the developer's local R library. Linux presets also build ``weaverR`` as a separate optional package component. Run the workflow from the root of the Weaver source tree:

.. tab-set::

   .. tab-item:: Windows

      These presets require both the **Windows installer packages** and **R packages or R integration** requirements listed under :ref:`Additional requirements for specific tasks <additional-task-requirements>`, because they bundle the ``weaverR`` library.

      **Server (CLI only)**

      .. code-block:: powershell

         cmake --workflow --preset windows-pack-server

      **Desktop (GUI and CLI)**

      .. code-block:: powershell

         cmake --workflow --preset windows-pack-desktop

      The workflows generate Windows Installer (MSI) packages in the ``installer`` directory at the root of the source tree.

   .. tab-item:: Linux

      Before building, meet the **Linux installer packages** and **R packages or R integration** requirements under :ref:`Additional requirements for specific tasks <additional-task-requirements>`. The Desktop preset also requires **GUI** requirement.

      **Server (CLI only)**

      .. code-block:: bash

         cmake --workflow --preset linux-pack-server

      **Desktop (GUI and CLI)**

      .. code-block:: bash

         cmake --workflow --preset linux-pack-desktop

      The workflows generate Debian ``.deb`` packages in the ``installer`` directory at the root of the source tree. Each edition has a required Core package; Desktop also has an optional GUI package, and both editions have an optional R package. The optional packages depend on their matching Core package.

Weaver R packages
=================

These workflows create and install the ``weaverR`` package and the C++ libraries it needs. These native libraries are also used by Weaver's C++ executables, but the R-package workflows do **not** build the CLI or GUI executables themselves. Both variants use the Release configuration and install any missing R package dependencies from the configured CRAN mirror, so an internet connection is required.

Choose the package variant that matches your use case:

* **Headless** provides script-based optimisation without the Shiny hub or GUI-related R dependencies.
* **Full** includes the central Shiny hub and GUI-related R modules. This selects the full R package variant; it does not build the Weaver graphical application.

Before building, meet the common build requirements for your operating system, as well as the **R packages or R integration** requirement under :ref:`Additional requirements for specific tasks <additional-task-requirements>`.

Run the matching workflow from the root of the Weaver source tree:

.. tab-set::

   .. tab-item:: Windows

      **Headless weaverR package**

      .. code-block:: powershell

         cmake --workflow --preset windows-R-packages

      **Full weaverR package**

      .. code-block:: powershell

         cmake --workflow --preset windows-R-packages-full

   .. tab-item:: Linux

      **Headless weaverR package**

      .. code-block:: bash

         cmake --workflow --preset linux-R-packages

      **Full weaverR package**

      .. code-block:: bash

         cmake --workflow --preset linux-R-packages-full

The package is installed in the first writable R library. If that library is not writable, the workflow uses the personal library specified by ``R_LIBS_USER``; make sure it is set to a writable location in that case.

**Using the installed package**

In R, load the package and check which version was installed:

.. code-block:: r

   library(weaverR)
   packageVersion("weaverR")

Both variants provide configuration validation and obstacle-mask generation. For example, validate a configuration directory or generate a small sample mask:

.. code-block:: r

   validation <- validate_configuration("path/to/configuration")
   validation$valid

   mask <- generate_obstacle_porosity(
     map_width_cells = 40,
     map_height_cells = 30,
     cell_size = 1,
     bottom_left_x = 0,
     bottom_left_y = 0,
     top_right_x = 40,
     top_right_y = 30,
     fraction = 0.3,
     minimum_pore_width = 2,
     feature_size = 8,
     octaves = 3,
     seed = 1L
   )
   dim(mask)

The headless and full variants also export ``run_optimiser`` for script-based optimisation. It takes an optimisation configuration, an output directory, the absolute path to the Weaver CLI executable, and the base configuration directory. Replace the example paths with files and directories for your project. For example, use ``bin/Windows/<Configuration>/WeaverCLI.exe`` on Windows or ``bin/Linux/<Configuration>/weaver-cli`` on Linux, matching the configuration you built:

.. code-block:: r

   optimization_config <- jsonlite::fromJSON(
     "path/to/optimization-config.json",
     simplifyVector = FALSE
   )

   result <- run_optimiser(
     optimization_config = optimization_config,
     output_path = "path/to/results",
     program = "C:/path/to/WeaverCLI.exe",
     base_config_path = "path/to/base/configuration",
     seed = 123L,
     total_cores = 8L,
     program_cores = 2L
   )

The full variant additionally provides the Shiny hub, which can be launched with:

.. code-block:: r

   run_hub()

Local documentation
===================

The local documentation generator is a separate CMake project rooted in ``docs/``. Run its workflow from that directory (not from the repository root); the presets use Ninja and generate the Weaver documentation as ``latest``:

.. code-block:: console

   cd docs
   cmake --workflow --preset generate-local-weaver

The workflow prepares the documentation branding, generates the Doxygen API XML, creates a virtual environment in the CMake build directory, installs the pinned Python dependencies from ``docs/requirements-docs.txt`` into it, and builds the HTML site. Before running it, meet the **Python scripts**, **Ninja**, and **HTML documentation** requirements under :ref:`Additional requirements for specific tasks <additional-task-requirements>`. The output is written to ``docs/build/weaver/latest/``; open ``index.html`` in that directory to browse the site.

The local Weaver documentation generator installs these pinned Python packages:

.. list-table:: Python dependencies for local documentation
   :header-rows: 1

   * - Package
     - Version
     - Purpose
   * - ``Sphinx``
     - ``8.1.3``
     - Builds the documentation pages from reStructuredText.
   * - ``pydata-sphinx-theme``
     - ``0.19.0``
     - Provides the HTML site theme.
   * - ``sphinx-design``
     - ``0.6.1``
     - Provides layout components such as tabs and cards.
   * - ``Breathe``
     - ``4.36.0``
     - Integrates Doxygen XML into the Sphinx API reference.
   * - ``sphinx-copybutton``
     - ``0.5.2``
     - Adds copy buttons to code blocks.
     
Updating the vcpkg baseline
===========================

Weaver uses vcpkg in manifest mode. The ``builtin-baseline`` field in
``vcpkg.json`` pins the registry baseline used to resolve dependency versions.
When intentionally updating dependency versions, update this baseline and the
manifest as needed, then configure and build the affected presets to verify the
dependency changes.
