===========================
Checkpoint Serialization
===========================

Weaver checkpoints store the landscape state needed to resume a simulation. This is separate from the simulation's result files: result files are written for analysis, while a checkpoint is an input to a later run.

Checkpoint formats and modes
============================

Weaver currently supports two checkpoint formats:

* **Text** checkpoints use the ``.txt`` extension and are loaded with ``FromTextCheckpoint``.
* **Binary** checkpoints use the ``.bin`` extension and are loaded with ``FromBinaryCheckpoint``.

The format is selected when running the program. A resume configuration must contain a checkpoint whose extension matches the selected mode.

On Linux, use ``weaver-cli``; on Windows and macOS, use ``WeaverCLI``. The CLI accepts a configuration directory and a separate output directory:

.. code-block:: console

	weaver-cli --mode FromConfig --input_config <configuration-directory> --output_folder <output-directory>
   weaver-cli --mode FromTextCheckpoint --input_config <resume-configuration> --output_folder <output-directory>
   weaver-cli --mode FromBinaryCheckpoint --input_config <resume-configuration> --output_folder <output-directory>

When a simulation starts from a configuration, checkpoint writing is controlled by ``simulation.checkpoints`` in ``simulation_params.json``. Set ``enabled`` to ``true`` to enable it; ``binaryEnabled`` selects the output format, and ``recordEach`` controls periodic checkpoints. The initial checkpoint is written at the start of the run. The checkpoint name includes the current and total time-step numbers and an ``_initial`` suffix, for example:

.. code-block:: text

   <output-directory>/<configuration>__<timestamp>/checkpoints/checkpoint_0000000000_0000000001_initial.bin

The extension is ``.txt`` for a text checkpoint. Periodic and final checkpoints are stored in the same ``checkpoints/`` directory.

For serialization diagnostics, set the optional ``simulation.checkpoints.serializationDebug`` property to ``true``. Weaver then writes a ``.trace.tsv`` sidecar beside each checkpoint, mapping serialized fields to their byte ranges and source locations. The sidecar does not change the checkpoint contents; tracing is disabled by default and adds runtime and disk overhead.

Resume configuration structure
==============================

The input to either checkpoint-resume mode is a directory. At minimum, it contains the simulation parameters, landscape life parameters, and a ``checkpoint/`` directory with the matching checkpoint file:

.. code-block:: text

   resume_config/
   ├── simulation_params.json
   ├── landscape_life_params.json
   ├── checkpoint/
   │   └── checkpoint_..._initial.txt   # or .bin
   ├── animals/                         # optional species additions
   ├── resources/                       # optional resource-species additions
   ├── population_changes/additions/    # optional animal population additions
   ├── patches/                         # optional patch additions
   ├── ontogeneticLinksPreference.csv   # required when adding species
   └── ontogeneticLinksProfitability.csv

Only files relevant to the requested resume operation need to be supplied. The map itself is restored from the checkpoint, so ``landscape_map_params.json`` is not part of the current checkpoint-resume fixture. ``landscape_life_params.json`` is still read from the resume configuration. Existing species and patch configuration files should not be copied into the resume directory unless they are intended to be applied again.

Changes applied during a resume use the current configuration schema:

* Animal species JSON files go under ``animals/``. A newly added animal species must have an ``individualsPerInstar`` population vector and valid species/genetics configuration.
* Resource-species JSON files go under ``resources/``.
* Animal population additions go under ``population_changes/additions/``. Each JSON identifies a species and an ``individualsPerInstar`` vector; its length must match that species' number of instars.
* When adding species, provide both ontogenetic-link CSV matrices at the root of the resume configuration.
* New patch files go under their corresponding directory beneath ``patches/``.

The checkpoint itself contains the serialized state of species already present. Configuration files in the resume directory describe only the changes to apply. For a newly added animal species, Weaver creates initial genomes before instantiating its configured individuals so that the species' pseudovalue ranges are initialized from those genomes.

Serialization functional tests
==============================

The functional tests for checkpoint generation, restoration, state comparison, and changes applied during resume are documented separately in :doc:`/testing/serialization_tests`. This keeps test execution and result-analysis details distinct from the serialization behavior and resume-configuration format described here.
