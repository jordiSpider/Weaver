============
Installation
============

Choose the installation guide that matches how you plan to use Weaver:

- **End users** can install a ready-to-use release package.
- **Developers** can obtain the source code, install the required tools, and build Weaver.

End-user installation
---------------------

For most users, we recommend installing Weaver and managing its versions with **Weaver Manager**. Download Weaver Manager from the `Weaver Manager releases <https://github.com/jordiSpider/Weaver/releases?q=manager>`_ page.

See the `Weaver Manager installation instructions <../../../weaver-manager/latest/getting-started.html#install-weaver-manager>`_, then follow the instructions for `installing a specific Weaver version from the Manager <../../../weaver-manager/latest/getting-started.html#install-a-version>`_.

The instructions below describe installing Weaver independently, outside Weaver Manager. This option is intended for users who are already familiar with the project. Download the installer included with a Weaver release from the `Releases`_ page, then follow the instructions for your operating system.

.. tab-set::

   .. tab-item:: Windows

      Download the Windows MSI for the Weaver version and edition you want from the `Releases`_ page. The installer guides you through the following phases.

      **Phase 1 — Windows Defender SmartScreen**

      Windows may show a **Windows protected your PC** message when you start the installer. Continue only if you downloaded the MSI from the official Weaver `Releases`_ page. If Windows offers **More info** and **Run anyway**, verify the source before choosing **Run anyway**; otherwise, cancel the installer.

      .. figure:: ../_static/images/installation/windows/01-smartscreen.png
         :alt: Windows Defender SmartScreen warning shown when starting the Weaver installer.
         :width: 85%
         :align: center

         Windows Defender SmartScreen warning. Continue only after verifying that the installer came from the official Weaver releases page.

      **Phase 2 — Administrator permission and welcome**

      Weaver installs for all users on the computer, so Windows asks for administrator permission. Review the User Account Control prompt and allow the installer to make changes only if you started the official Weaver MSI. The installer then opens its welcome page; select **Next** to continue.

      **Phase 3 — Software license**

      Review the Weaver license agreement. Accept its terms and select **Next** to continue.

      .. figure:: ../_static/images/installation/windows/03-license.png
         :alt: License agreement page in the Weaver Windows installer.
         :width: 85%
         :align: center

         License agreement page. Review and accept the terms to continue.

      **Phase 4 — Program installation folder**

      Choose the program installation root, or keep the default ``C:\Program Files\Weaver``. The installer places this version and edition in a separate subfolder, such as ``Weaver\<version>\Desktop`` or ``Weaver\<version>\Server``. This lets different versions and editions be installed side by side. Select **Change...** to choose another root, then continue.

      .. figure:: ../_static/images/installation/windows/04-program-folder.png
         :alt: Weaver installer page for choosing the program installation folder.
         :width: 85%
         :align: center

         Program installation folder page showing the default ``C:\Program Files\Weaver`` root.

      **Phase 5 — Choose components to install**

      The available components depend on the edition and on what the release package contains. **Weaver CLI Tools** is required. The **Weaver Graphical Interface** is optional when included in a Desktop installer; it is not available in a Server installer. Some packages also include optional **R packages**. These require R and internet access to install dependencies that are not bundled with R. Select or clear optional components as needed, then continue.

      .. figure:: ../_static/images/installation/windows/05-components.png
         :alt: Component selection page showing the Weaver features available in this installer.
         :width: 85%
         :align: center

         Component selection page. The available choices depend on the edition and release package.

      **Phase 6 — Application data folder**

      Choose where Weaver should store its configuration and user data, or keep the default ``Documents\Weaver`` root. The installer creates a separate subfolder for this version and edition, for example ``Documents\Weaver\<version>\Desktop``. Select **Change...** to choose another root, then continue.

      .. figure:: ../_static/images/installation/windows/06-application-data-folder.png
         :alt: Weaver installer page for choosing the application data folder.
         :width: 85%
         :align: center

         Application data folder page showing the default ``Documents\Weaver`` root.

      **Phase 7 — Start Menu shortcut**

      The installer creates Start Menu entries in a folder named for Weaver, the edition, and the version. Depending on the installed components, the entries launch the **Simulator** and/or **Terminal**. On the shortcut page, you can optionally select **Create a desktop shortcut for all users**; it is unchecked by default. A Desktop installer creates a Simulator shortcut only when the graphical interface is installed, while a Server installer creates a Terminal shortcut. Select **Next** to continue.

      .. figure:: ../_static/images/installation/windows/07-desktop-shortcut.png
         :alt: Weaver installer option to create a desktop shortcut for all users.
         :width: 85%
         :align: center

         Optional desktop shortcut setting. Start Menu entries are created by the installer automatically.

      **Phase 8 — Install and finish**

      Review the installation summary and select **Install**. Wait for setup to complete without closing the installer. Installing the optional R packages may take longer because their dependencies are downloaded and installed during setup. When the completion page appears, select **Finish** to close the installer.

      .. figure:: ../_static/images/installation/windows/08-installation-complete.png
         :alt: Weaver installer completion page confirming installation has finished.
         :width: 85%
         :align: center

         Installation complete. Select **Finish** to close setup.

      After installation, open the version-specific Weaver folder in the Start Menu. Launch **Simulator** if you installed the Desktop edition with the graphical interface, or **Terminal** to run Weaver's command-line tools.

   .. tab-item:: Linux

      **Supported systems**

      Weaver's Linux installers are available only in Debian ``.deb`` format. Installers for other Linux distributions are not currently available.

      **Editions and components**

      Each installation requires one matching core package. The GUI is available only for Desktop; R integration is optional for either edition, with different functionality in each:

      .. list-table:: Linux package components
         :header-rows: 1
         :widths: 18 41 41

         * - Package
           - Desktop
           - Server
         * - Core (required)
           - Command-line tools and shared Weaver files.
           - Command-line tools and shared Weaver files.
         * - GUI (optional)
           - Graphical simulator, application-menu entry, and ``weaver-gui`` command.
           - Not available.
         * - R (optional)
           - R modules and the Shiny web hub.
           - Headless R integration; no web hub.

      The filenames end in ``-Core.deb``, ``-GUI.deb``, or ``-R.deb``. Optional packages depend on the matching core package, so they cannot be installed by themselves. The core package displays the complete MIT license for acceptance before unpacking; declining or not accepting stops its installation. The license is also installed at ``/usr/share/doc/weaver-VERSION-EDITION/copyright``.

      **Install Weaver**

      Open a terminal in a directory accessible to the package manager and use the exact filenames downloaded from the `Releases`_ page. Replace ``EDITION`` with ``Desktop`` or ``Server``:

      .. code-block:: bash

         sudo apt update
         sudo apt install ./Weaver-EDITION-VERSION-OS-ARCH-Core.deb

      This installs the mandatory core and CLI only. To install all Desktop components in one transaction, provide all three matching assets:

      .. code-block:: bash

         sudo apt install \
           ./Weaver-Desktop-VERSION-OS-ARCH-Core.deb \
           ./Weaver-Desktop-VERSION-OS-ARCH-GUI.deb \
           ./Weaver-Desktop-VERSION-OS-ARCH-R.deb

      For Server with R integration, install the matching core and R assets together:

      .. code-block:: bash

         sudo apt install \
           ./Weaver-Server-VERSION-OS-ARCH-Core.deb \
           ./Weaver-Server-VERSION-OS-ARCH-R.deb

      You can also add a component later by installing its matching asset: ``-GUI.deb`` for Desktop, or ``-R.deb`` for either edition. Installing the R component requires internet access while its R dependencies are downloaded. APT installs the declared system development-library dependencies when it installs that package.

      **Unattended installation**

      Preseed explicit license acceptance, then select APT's non-interactive Debconf frontend. Add any optional package files to the install command if needed:

      .. code-block:: bash

         echo 'weaver/license-accepted boolean true' | sudo debconf-set-selections
         sudo env DEBIAN_FRONTEND=noninteractive apt install ./Weaver-EDITION-VERSION-OS-ARCH-Core.deb

      **Launch Weaver**

      If you installed the Desktop GUI, open **Weaver Desktop** from your application menu or run ``weaver-gui`` from a terminal. The CLI is available as ``weaver-cli``. In automatic mode, each command selects the highest installed version; for ``weaver-cli``, Desktop wins when Desktop and Server have the same version.

      .. code-block:: bash

         weaver-cli
         weaver-gui

      Select a CLI version or restore automatic priority selection with:

      .. code-block:: bash

         sudo update-alternatives --config weaver-cli
         sudo update-alternatives --auto weaver-cli

      If you installed the GUI, manage its version independently:

      .. code-block:: bash

         sudo update-alternatives --config weaver-gui
         sudo update-alternatives --auto weaver-gui

      You can also run a particular installation directly by replacing ``VERSION`` with its installed version:

      .. code-block:: bash

         /opt/Weaver/VERSION/Desktop/bin/weaver-cli
         /opt/Weaver/VERSION/Server/bin/weaver-cli
         /opt/Weaver/VERSION/Desktop/bin/weaver-gui

      See :doc:`usage` for command-line options and examples.

      **Install another version or remove Weaver**

      Each version has a separate package name and installation directory. Install a newer version using its matching core and optional assets; the existing version remains installed until you remove it.

      Removing the optional GUI package also removes its ``weaver-gui`` command. If another GUI version is still installed, automatic selection switches to the highest-priority remaining version.

      To remove Weaver, remove any optional packages first, then the core. Replace ``VERSION`` with the installed version and use the commands for the relevant edition; omit optional packages that are not installed:

      .. code-block:: bash

         # Desktop
         sudo apt remove weaver-VERSION-desktop-gui
         sudo apt remove weaver-VERSION-desktop-r
         sudo apt remove weaver-VERSION-desktop

         # Server
         sudo apt remove weaver-VERSION-server-r
         sudo apt remove weaver-VERSION-server

      Removing or purging the core clears the stored license response, so reinstalling it asks for acceptance again.

      **Troubleshooting**

      * **APT warns that it is downloading unsandboxed as root.** This usually means the ``.deb`` or one of its parent directories is not accessible to APT's ``_apt`` user. Copy it to ``/tmp`` and install it there, for example: ``cp ./file.deb /tmp/file.deb && sudo apt install /tmp/file.deb``. The warning is not itself an installation failure, but using an accessible location avoids the fallback.
      * **The R component fails while installing R packages.** It needs internet access to download its R dependencies. Check connectivity and retry the package configuration after restoring access with ``sudo dpkg --configure -a``. APT should install the system development libraries declared by the R package; if it cannot resolve them, verify that the asset matches a supported operating system and release.
      * **APT reports unmet dependencies.** Run ``sudo apt update`` and confirm that the core and optional package files are from the same release, operating system, and architecture. Install the local ``.deb`` with ``apt install ./file.deb`` rather than ``dpkg -i``, so APT can resolve its dependencies.

Developer installation
----------------------

This guide will cover the source-code workflow: required software, obtaining the repository, building Weaver, and using the project's tools.

Requirements by operating system
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Required tools for building Weaver
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. tab-set::

   .. tab-item:: Windows

      Requirements depend on the part of Weaver you want to build. The following tools are needed for the native application and are shared by its CLI, optional GUI, tests, and benchmarks:

      * **Git** to obtain the source code (see the section above).
      * **Visual Studio 2026** (Community, Professional, or Enterprise) with the **Desktop development with C++** workload. The current Windows presets target x64, use the Visual Studio 18 2026 generator, and compile as C++20; install the MSVC compiler and a Windows SDK through the workload.
      * **CMake 3.25 or newer.** The project declares 3.25 as its minimum, but the current presets request the Visual Studio 18 2026 generator, so use a CMake release that supports that generator. Visual Studio's **Desktop development with C++** workload includes a compatible CMake version; a separate CMake installation is not required when using it.
      * **vcpkg.** The Weaver presets require ``VCPKG_ROOT`` to point to a vcpkg root containing ``scripts/buildsystems/vcpkg.cmake``. Visual Studio 2026 sets this environment variable automatically for its bundled vcpkg, so you do not need to define it yourself when using that copy. If ``VCPKG_ROOT`` is missing or the Visual Studio toolchain is damaged, follow :ref:`Troubleshooting: Visual Studio vcpkg installation <troubleshooting-visual-studio-vcpkg-installation>` to repair or modify Visual Studio.

        If you install vcpkg externally to Visual Studio, bootstrap it with ``bootstrap-vcpkg.bat`` and set ``VCPKG_ROOT`` to that installation's root. For example, in PowerShell, replace the path with your external vcpkg directory:

        .. code-block:: powershell

           $root = 'C:\dev\vcpkg'; if (-not (Test-Path "$root\scripts\buildsystems\vcpkg.cmake")) { throw 'The vcpkg toolchain was not found at that path' }; [Environment]::SetEnvironmentVariable('VCPKG_ROOT', $root, 'User'); $env:VCPKG_ROOT = $root

        .. warning::

           Restart any terminal and Visual Studio instances that were already open before setting or changing ``VCPKG_ROOT``. They retain the old environment and will not see the updated value.

        .. _troubleshooting-visual-studio-vcpkg-installation:

        .. admonition:: Troubleshooting: Visual Studio vcpkg installation

           If ``VCPKG_ROOT`` is not defined when using Visual Studio's bundled vcpkg, or CMake reports a parse error in ``VC\vcpkg\scripts\buildsystems\vcpkg.cmake:1`` (for example, the file appears to start with ``-- Configuring incomplete, errors occurred!``), the Visual Studio installation may have been interrupted or the bundled vcpkg files may be damaged.

           1. Close Visual Studio and any terminals using it.
           2. Open **Visual Studio Installer**, select the Visual Studio 2026 instance, choose **More > Repair**, and let the repair finish. Restart Windows if requested.
           3. Open a new PowerShell window. Confirm that Visual Studio defined ``VCPKG_ROOT``, then verify the toolchain file:

              .. code-block:: powershell

                 $env:VCPKG_ROOT
                 $toolchain = Join-Path $env:VCPKG_ROOT 'scripts\buildsystems\vcpkg.cmake'
                 Test-Path $toolchain
                 Get-Content $toolchain -TotalCount 3

              ``VCPKG_ROOT`` should show the Visual Studio vcpkg directory, ``Test-Path`` should return ``True``, and the file should contain CMake code or comments, not a CMake error message. If the repair does not restore them, use **Modify** in Visual Studio Installer and verify that the C++ workload and vcpkg component are installed. Then rerun the CMake workflow.

        The presets use vcpkg manifest mode to install the dependencies listed in ``vcpkg.json`` during configuration, so network access is needed the first time those dependencies are fetched.

        The ``builtin-baseline`` in ``vcpkg.json`` pins the built-in registry snapshot used to resolve dependency versions. Weaver currently uses commit `9e593bb18ea69cc5095e012465dcd675a822ed0 <https://github.com/microsoft/vcpkg/commit/9e593bb18ea69cc5095e012465dcd675a822ed0>`_. This pins the port versions, not the version of the vcpkg executable itself.

      .. list-table:: vcpkg dependencies declared by Weaver
         :header-rows: 1
         :widths: 20 40 40

         * - Manifest feature
           - Ports
           - Included when
         * - Root ``dependencies`` (always enabled)
           - ``magic-enum``, ``fmt``, ``nlohmann-json``
           - Every configuration.
         * - ``app``
           - ``cxxopts``, ``boost-geometry``, ``boost-serialization``, ``rapidcsv``, ``tbb``, ``vcpkg-pkgconfig-get-modules``
           - Building the application or benchmarks. Provides CLI argument parsing, geometry and serialization, CSV support, parallelism, and pkg-config modules.
         * - ``obstacle-engine``
           - ``libnoise``
           - Building the application or benchmarks, or building/packaging the R integration.
         * - ``gui``
           - ``nana``
           - When the GUI is enabled.
         * - ``benchmarks``
           - ``benchmark``
           - When benchmark targets are enabled.
         * - ``unit-tests``
           - ``gtest``
           - When the C++ unit tests are enabled.

   .. tab-item:: Linux

      .. warning::

        Linux support is currently available only for Ubuntu distributions. Other distributions are not officially supported.

      The Linux presets use **GCC/G++** with **C++20** and the **Unix Makefiles** generator. The following tools are required for the CLI and are shared by Linux builds, tests, and benchmarks:

      * **Git** to obtain Weaver and vcpkg.
      * **GCC/G++** with C++20 support and **GNU Make**.
      * **CMake 3.25 or newer.** Check the installed version with ``cmake --version``; some distribution repositories may provide an older release. If so, install a newer version from the `official CMake downloads <https://cmake.org/download/>`_.
      * **curl** and **pkg-config**, used by vcpkg when resolving and building dependencies.

      On Ubuntu, install the system packages with:

      .. code-block:: bash

         sudo apt update
         sudo apt install -y git build-essential cmake curl pkg-config zip unzip tar

      Weaver uses vcpkg in manifest mode to install the C++ libraries declared in ``vcpkg.json``. Install vcpkg separately from the Weaver source tree, bootstrap it, and configure ``VCPKG_ROOT`` to persist across Bash terminals:

      .. code-block:: bash

         git clone https://github.com/microsoft/vcpkg.git "$HOME/vcpkg"
         "$HOME/vcpkg/bootstrap-vcpkg.sh"
         echo 'export VCPKG_ROOT="$HOME/vcpkg"' >> "$HOME/.bashrc"
         source "$HOME/.bashrc"

      Run the ``echo`` command once to add the setting to Bash's startup file; ``source`` applies it immediately to the current terminal, and future interactive Bash terminals will load it automatically. If you use another shell, add the same ``export`` line to that shell's startup file instead. The first CMake configuration downloads and builds the selected vcpkg dependencies, so an internet connection is required.

.. _additional-task-requirements:

Additional requirements for specific tasks
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. tab-set::

   .. tab-item:: Windows

      * **GUI:** no separate GUI library installation is needed; its dependencies are declared in the vcpkg manifest and fetched when configuring a GUI preset. Choose a CLI-only preset if you do not need the GUI.
      * **R packages or R integration:** install `R for Windows <https://cran.r-project.org/bin/windows/base/>`_ version **4.2.0 or newer**, including ``Rscript``. When preparing a bundled R library, use the same R major and minor version as the target environment.
      * **Windows installer packages:** install the `WiX Toolset 3.x <https://github.com/wixtoolset/wix3/releases>`_ command-line tools (``candle.exe`` and ``light.exe``) and make them discoverable by CPack, for example by adding them to ``PATH`` or setting ``WIX`` to the WiX installation root. CPack is included with CMake. WiX is only needed to create the Windows MSI installer, not to compile or run Weaver.
      * **Python scripts:** install Python **3.10 or newer** with ``pip`` and ensure CMake can find its interpreter.
      * **Ninja:** the local documentation presets use it as their CMake generator. The **Desktop development with C++** workload for Visual Studio 2026 includes Ninja, so no separate installation is needed.
      * **HTML documentation:** install `Doxygen <https://www.doxygen.nl/download.html>`_ **1.9.8 or newer** and add it to ``PATH``. Doxygen generates the API XML used by the local Weaver documentation.

   .. tab-item:: Linux

      * **R packages or R integration:** install **R 4.2.0 or newer**, including ``Rscript``, development tools, and the native libraries required by its package dependencies. On Ubuntu, install them with:

        .. code-block:: bash

           sudo apt install -y r-base-dev libcurl4-openssl-dev libuv1-dev libssl-dev libfontconfig1-dev libharfbuzz-dev libfribidi-dev libfreetype-dev

      * **GUI:** its libraries are declared in the vcpkg manifest and fetched when configuring a GUI preset. Building the GUI also requires ``autoconf``, ``autoconf-archive``, ``automake``, and ``libtool`` (which provides ``libtoolize``) to build the ``gperf`` dependency. The ``nana`` GUI library additionally requires the Xorg development packages ``libx11-dev``, ``libxft-dev``, and ``libxcursor-dev``. On Ubuntu, install all of these packages with:

        .. code-block:: bash

           sudo apt install -y autoconf autoconf-archive automake libtool libx11-dev libxft-dev libxcursor-dev

        Choose a CLI-only preset if you do not need the GUI.
      * **Python scripts:** install Python **3.10 or newer** with ``pip`` and virtual-environment support, and ensure CMake can find its interpreter. On Ubuntu, install them with:

        .. code-block:: bash

           sudo apt install -y python3-full python3-pip

      * **Linux installer packages:** make sure ``dpkg-deb`` (provided by the ``dpkg`` package) is available. CPack, included with CMake, uses it to generate Debian ``.deb`` packages.

      * **Ninja:** the local documentation presets use it as their CMake generator. On Ubuntu, install it with:

        .. code-block:: bash

           sudo apt install -y ninja-build

      * **HTML documentation:** on Ubuntu, install Doxygen with:

        .. code-block:: bash

           sudo apt install -y doxygen

        Use version **1.9.8 or newer** and ensure ``doxygen`` is available on ``PATH``. Doxygen generates the API XML used by the local Weaver documentation.

      * **Code coverage:** install ``gcovr`` and ensure it is available on ``PATH``. On Ubuntu, install it with:

        .. code-block:: bash

           sudo apt install -y gcovr


Get the source code
~~~~~~~~~~~~~~~~~~~

This procedure is the same on Windows and Linux. Install `Git <https://git-scm.com/downloads>`_ first, then open a terminal (or PowerShell on Windows) and choose a directory where you want to keep the project source.

Clone the Weaver repository and change into the new working directory:

.. code-block:: console

   git clone https://github.com/jordiSpider/Weaver.git
   cd Weaver

The ``Weaver`` directory is now the source tree. Run subsequent CMake configure and build commands from this directory unless the relevant instructions specify otherwise.

For more information about the project structure, available CMake presets, and build workflows, see the :doc:`Build system <../developer_guide/build_system>` section.
