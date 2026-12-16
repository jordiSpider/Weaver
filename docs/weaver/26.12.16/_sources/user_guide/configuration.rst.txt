.. _configuration:

=============
Configuration
=============

.. note::

   During installation, two main configuration folders are created:

   - **config/** — located in the program’s installation directory.  
     This folder contains **default configuration examples** provided with the program.

   - **user_config/** — Created automatically in the user’s *Documents* folder (or the system-specific equivalent).  
     This folder is intended for user-defined configurations.  
     While configurations can be stored anywhere, it is recommended to place them here for convenience.

Program configurations define **all the parameters of the simulation**.  
Each configuration is composed of several **JSON** and **CSV** files organized in a hierarchical directory structure.  
Together, these files describe the environment, species, interactions, and runtime behavior of the simulation.

Types of Configurations
=======================

There are two main configuration modes, depending on how the landscape state is initialized:

- **Initial Landscape Configuration (Mode: FromConfig)**  
   The simulation starts from an empty landscape.  
   All parameters and entities are defined through JSON files and all species interactions are defined through CSV files.  
   This mode provides full control over every aspect of the simulation setup.

- **Checkpoint-based Configuration (Mode: FromTextCheckpoint or FromBinaryCheckpoint)**  
   The simulation starts from a previously saved landscape state (a *checkpoint*).  
   In this case, the configuration directory contains:
   
   - A **checkpoint file** (either text or binary, depending on the mode).
   - Additional **JSON** files defining modifications or updates to apply over the loaded landscape.
   - The same **CSV** files that describe species interactions.

Folder Structure
================

**Initial Landscape configuration:**

.. code-block:: text

   my_landscape_config/
   ├── simulation_params.json
   ├── landscape_life_params.json
   ├── landscape_map_params.json
   ├── ontogeneticLinksPreference.csv
   ├── ontogeneticLinksProfitability.csv
   ├── animals/
   │   ├── animal_1.json
   │   ├── animal_2.json
   │   └── .....
   ├── resources/
   │   ├── resource_1.json
   │   ├── resource_2.json
   │   └── .....
   └── patches/
       ├── habitat_domain/
       ├── moisture/
       ├── obstacle/
       └── resource/

**Checkpoint-based configuration:**

.. code-block:: text

   my_checkpoint_config/
   ├── simulation_params.json
   ├── landscape_life_params.json
   ├── ontogeneticLinksPreference.csv  (when adding species/resources)
   ├── ontogeneticLinksProfitability.csv  (when adding species/resources)
   ├── checkpoint/
   │   └── checkpoint.bin / checkpoint.txt
   ├── animals/  (required; may be empty)
   ├── resources/  (required; may be empty)
    ├── population_changes/
    │   └── additions/  (required; may be empty)
   └── patches/  (required; patch subdirectories may be empty)
       ├── habitat_domain/
       ├── moisture/
       ├── obstacle/
       └── resource/

File Descriptions
=================

simulation_params.json  
----------------------

.. important::
   The file name **must be exactly** ``simulation_params.json``.  
   The program explicitly looks for this file to load global simulation control parameters.

Defines high-level control aspects of the simulation:
- Enabling or disabling data outputs.
- Total simulation time.
- Time step between iterations.
- Stop and checkpoint conditions.
- Control of output frequency and verbosity.

landscape_life_params.json
--------------------------

.. important::
   The file name **must be exactly** ``landscape_life_params.json``.
   These settings are read both for new simulations and when resuming from a checkpoint, and configuration values override checkpoint values.

Defines:
- Minimum exploitable resource.
- Competition between resource species.
- Exit time threshold, PDF threshold, and field metabolic rate multiplier.

landscape_map_params.json
-------------------------

.. important::
   The file name **must be exactly** ``landscape_map_params.json``.
   It defines the landscape type and map configuration and is only needed when starting from a configuration, not when resuming from a checkpoint.

Defines:
- Landscape simulation type and map type.
- Landscape dimensions and resolution.
- Base humidity, temperature, nutrients, and map-wide settings.

habitat_domain_patch.json  
-------------------------

.. note::
   The file name **can be arbitrary**, provided it is stored within the appropriate
   subfolder ``habitat_domain/``.  
   You can define **multiple habitat domain patch** files to compose complex environmental maps.

Defines habitat domains for animal species.

moisture_patch.json  
-------------------

.. note::
   The file name **can be arbitrary**, provided it is stored within the appropriate
   subfolder ``moisture/``.  
   You can define **multiple moisture patch** files to compose complex environmental maps.

Defines prioritized regions that locally modify:
- Humidity.
- Temperature.
- Resource capacity.

obstacle_patch.json  
-------------------

.. note::
   The file name **can be arbitrary**, provided it is stored within the appropriate
   subfolder ``obstacle/``.  
   You can define **multiple obstacle patch** files to compose complex environmental maps.

Defines prioritized zones that act as **impassable obstacles** for all species.

resource.json  
-------------

.. important::
   The file name **can be arbitrary**, provided it is stored within the appropriate
   subfolder ``resource/``.

Defines all the parameters of a resource species.

resource_patch.json  
-------------------

.. note::
   The file name **can be arbitrary**, provided it is stored within the appropriate
   subfolder ``resource/patches/``.  
   You can define **multiple resource patch** files to compose complex environmental maps.

Defines prioritized zones that promote resource growth.

animal.json  
-----------

.. important::
   The file name **can be arbitrary**, provided it is stored within the appropriate
   subfolder ``animals/``.

Defines all the parameters of an animal species.

Population additions
--------------------

Checkpoint-based configurations can add individuals to animal species already present in the checkpoint by placing JSON files in ``population_changes/additions/``. Each file names the species and gives the number of individuals to add at each instar. Multiple files targeting the same species are accumulated.

.. code-block:: json

   {
     "species": "Cricotopus_spx",
     "individualsPerInstar": [0, 2, 0, 0, 0]
   }

The species name must match an animal species already loaded from the checkpoint; species newly defined in ``animals/`` cannot be targeted by these additions. The array length must match that species' number of instars and at least one count must be greater than zero. The ``population_changes/`` grouping leaves room for a corresponding ``removals/`` directory when removal behavior and its rules are defined.

ontogeneticLinksPreference.csv 
------------------------------

.. important::
   The file name **must be exactly** ``ontogeneticLinksPreference.csv``.  
   The file must be in the configuration root. The program loads it to read inter-species preference data.

Defines the **preference relationships** between species (animals and resources).  
Each entry specifies how much a given species prefers interacting (e.g., feeding) with another.

Typical contents include:
- Predator–prey or consumer–resource preference strength.
- Symbiotic or competitive interactions between animal species.

ontogeneticLinksProfitability.csv 
---------------------------------

.. important::
   The file name **must be exactly** ``ontogeneticLinksProfitability.csv``.  
   The file must be in the configuration root. It provides the **profitability relationships** between species.

Defines the **energy or benefit gain** that a species obtains when interacting with another.

checkpoint.bin / checkpoint.txt  
-------------------------------

.. note::
   The file name **can be arbitrary**, provided it is stored within the appropriate
   subfolder ``checkpoint/``. 

Represents a saved state of the simulation (binary or text format).  
Used in checkpoint-based configurations to resume or modify a simulation.

Configuration Parameters
========================

Every configuration file follows a **strict JSON schema** that defines its expected structure
and data types.  
When a simulation starts, all JSON files are automatically **validated against these schemas**
before execution.  

Weaver selects the directory-structure definition according to the run mode. A fresh run requires
the map parameters, animal/resource definitions, and both root-level ontogenetic matrices. A
checkpoint run instead requires a checkpoint, simulation and life parameters, and the input
directories used for optional additions or patches; it does not require map parameters. The two
ontogenetic matrices may be omitted when no animals or resources are being added, but must be
provided together when either matrix or any such addition is supplied.

For more information on how this validation is implemented and enforced, see :ref:`JSON validator <json-validator>`.

Refer to the dedicated sections below for details on each file type:

.. toctree::
   :maxdepth: 1

   json/simulation_params
   json/landscape_params
   json/habitat_domain_patch
   json/moisture_patch
   json/obstacle_patch
   json/resource
   json/resource_patch
   json/species/species
   json/ontogeneticLinksPreference
   json/ontogeneticLinksProfitability
