Managing Installed Versions
============================

Available actions
-----------------

All installed versions appear as a list in the **Installed Versions** tab. Each version has its own entry with a set of action buttons for opening or managing that installation. Expand **Actions** to show the available shortcuts.

.. warning::

	  If an installed version does not meet an action's requirements, using that action displays a warning that identifies the missing requirements.

.. |button-open-installation-folder| image:: _static/images/managing-versions/open-installation-folder.png
   :width: 220px
   :alt: Open installation folder button
.. |button-open-data-folder| image:: _static/images/managing-versions/open-data-folder.png
   :width: 220px
   :alt: Open data folder button
.. |button-open-weaver-cli| image:: _static/images/managing-versions/open-weaver-cli.png
   :width: 220px
   :alt: Open Weaver CLI button
.. |button-open-r| image:: _static/images/managing-versions/open-r.png
   :width: 220px
   :alt: Open R button
.. |button-open-weaver-hub| image:: _static/images/managing-versions/open-weaver-hub.png
   :width: 220px
   :alt: Open Weaver Hub button
.. |button-open-weaver-gui| image:: _static/images/managing-versions/open-weaver-gui.png
   :width: 220px
   :alt: Open Weaver GUI button
.. |button-modify| image:: _static/images/managing-versions/modify.png
   :width: 220px
   :alt: Modify button
.. |button-uninstall| image:: _static/images/managing-versions/uninstall.png
   :width: 220px
   :alt: Uninstall button

Common actions
~~~~~~~~~~~~~~

The following actions are available across operating systems. Some are shown only for **Desktop** editions or when the required application or feature is installed.

Open installation folder
^^^^^^^^^^^^^^^^^^^^^^^^

* **Button image:** |button-open-installation-folder|
* **Desktop edition required:** :bdg-success:`No`
* **Required programs:** :bdg-success:`None`
* **Required components:** :bdg-success:`None`
* **Functionality:** Opens the folder containing the installed program files.

Open data folder
^^^^^^^^^^^^^^^^

* **Button image:** |button-open-data-folder|
* **Desktop edition required:** :bdg-success:`No`
* **Required programs:** :bdg-success:`None`
* **Required components:** :bdg-success:`None`
* **Functionality:** Opens the mutable-data folder for this version and edition, when it exists.

Open Weaver CLI
^^^^^^^^^^^^^^^

* **Button image:** |button-open-weaver-cli|
* **Desktop edition required:** :bdg-success:`No`
* **Required programs:** :bdg-success:`None`
* **Required components:** :bdg-success:`None`
* **Functionality:** Opens the installed CLI in a terminal: Command Prompt on Windows, Terminal.app on macOS, or an available Linux terminal emulator such as GNOME Terminal, Konsole, XFCE Terminal, or xterm. On Linux, a supported terminal emulator must be installed. On Windows, the terminal waits for a key after the CLI exits, then closes. On macOS and Linux, the terminal remains open so you can review the output.

Open R
^^^^^^

* **Button image:** |button-open-r|
* **Desktop edition required:** :bdg-success:`No`
* **Required programs:** :bdg-warning:`R`
* **Required components:** :bdg-warning:`R packages`
* **Functionality:** Launches R with the selected installation's private R library. R must be installed and discoverable on the system.

Open Weaver Hub
^^^^^^^^^^^^^^^

* **Button image:** |button-open-weaver-hub|
* **Desktop edition required:** :bdg-warning:`Yes`
* **Required programs:** :bdg-warning:`R 4.2 or newer`
* **Required components:** :bdg-warning:`R packages`
* **Functionality:** Opens Weaver Hub. The R package must be installed, and R 4.2 or newer with a discoverable ``Rscript`` executable is required.

Open Weaver GUI
^^^^^^^^^^^^^^^

* **Button image:** |button-open-weaver-gui|
* **Desktop edition required:** :bdg-warning:`Yes`
* **Required programs:** :bdg-success:`None`
* **Required components:** :bdg-warning:`Weaver Graphical Interface`
* **Functionality:** Opens Weaver GUI. The graphical-interface feature must be installed.

Operating-system-specific actions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The following actions depend on the operating system.

.. tab-set::

   .. tab-item:: Windows

	  **Modify**

	  * **Button image:** |button-modify|
	  * **Desktop edition required:** :bdg-success:`No`
	  * **Required programs:** :bdg-success:`None`
	  * **Required components:** :bdg-success:`None`
	  * **Functionality:** Opens Windows Installer maintenance for the selected version, where you can change its installed components.

	  **Uninstall**

	  * **Button image:** |button-uninstall|
	  * **Desktop edition required:** :bdg-success:`No`
	  * **Required programs:** :bdg-success:`None`
	  * **Required components:** :bdg-success:`None`
	  * **Functionality:** Asks for confirmation, then removes the selected version through Windows Installer.

   .. tab-item:: Linux

	  .. Linux-specific actions will be documented here.

   .. tab-item:: macOS

	  .. macOS-specific actions will be documented here.
