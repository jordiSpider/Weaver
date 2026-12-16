====================================
Serialization Test Coverage
====================================

This page describes the tests for checkpoint serialization and checkpoint-change behavior. For runtime modes and resume-configuration structure, see :doc:`/developer_guide/serialization`.

Functional test layout
======================

The tests live under ``tests/functional/serialization/``. Checkpoint fixtures are grouped by format:

.. code-block:: text

   tests/functional/serialization/configs/
   ├── text/<case-name>/
   ├── binary/<case-name>/
   └── changes/
       ├── population_addition/
       ├── animal_species_additions/
       ├── resource_species_additions/
       ├── obstacle_patch_additions/
        ├── moisture_patch_additions/
        └── habitat_domain_patch_additions/

Each ``text/<case-name>/`` and ``binary/<case-name>/`` directory is a complete configuration conforming to the current schema. CMake discovers each case and registers three checkpoint tests for it. The current case is ``minimal_landscape`` in both formats. The root is configurable with ``WEAVER_SERIALIZATION_TEST_CONFIG_ROOT`` and must contain both format directories, each with at least one case. A new change scenario additionally needs a runner and explicit CMake registration.

The harness separates execution from result inspection:

* ``run_checkpoint_tests.py`` runs the generate, deserialize, and compare phases.
* ``run_population_change_tests.py``, ``run_animal_species_additions_tests.py``, ``run_resource_species_additions_tests.py``, ``run_obstacle_patch_additions_tests.py``, ``run_moisture_patch_additions_tests.py``, and ``run_habitat_domain_patch_additions_tests.py`` implement the current checkpoint-change scenarios.
* ``output_analyzers/base.py`` defines the analyzer interface; ``output_analyzers/filesystem.py`` currently reads the generated text outputs and checks checkpoint state, population changes, resource columns and biomass changes, animal life-stage transitions, obstacle flags, and habitat-domain records. CMake selects it through ``WEAVER_FUNCTIONAL_OUTPUT_ANALYZER`` (currently ``filesystem``).
* ``failure_artifacts.py`` preserves configurations, outputs, and logs on failure.

C++ serialization unit tests
=============================

The GoogleTest target ``weaver_unit_tests`` also contains focused round-trip tests under ``tests/unit/serialization/``. Each case serializes and deserializes a value with both Boost text and binary archives, then checks its observable state rather than comparing archive bytes. The initial set covers ``TimeStep``, ``Day``, ``PreciseDouble``, ``DryMass``, ``WetMass``, ``Length``, and all three cached temperature scales in ``Temperature``.

Run the unit tests with the platform workflow preset:

.. code-block:: console

   cmake --workflow --preset windows-unit-tests
   cmake --workflow --preset linux-unit-tests

These workflows run the unit tests but do not generate a code-coverage report by themselves. Coverage collection must compile the test target and the Weaver libraries containing the serialization code with the selected coverage instrumentation.

Run the full suite with the platform workflow preset:

.. code-block:: console

   cmake --workflow --preset windows-functional-tests
   cmake --workflow --preset linux-functional-tests

From an existing build, CTest's ``functional`` label runs the functional cases and their fixture setup:

.. code-block:: console

   ctest --preset windows-functional-tests -L functional --output-on-failure
   ctest --preset linux-functional-tests -L functional --output-on-failure

Checkpoint serialization tests
==============================

For every ``<format>/<case>`` configuration, where ``<format>`` is ``text`` or ``binary``, CMake registers:

``serialization_<format>_<case>_generate_checkpoint``
   Runs ``FromConfig`` and verifies that a non-empty checkpoint of the requested format was produced. It stages the initial checkpoint for the next phase.

``serialization_<format>_<case>_deserialize_checkpoint``
   Restores from the staged checkpoint using the matching ``FromTextCheckpoint`` or ``FromBinaryCheckpoint`` mode.

``serialization_<format>_<case>_compare_checkpoint_state``
   Compares the initial checkpoint before and after restoration. The current filesystem analyzer requires their bytes to match exactly.

CTest fixtures sequence these phases; a failure skips the dependent phases for that case.

Diagnosing checkpoint mismatches
================================

The compare phase requires the checkpoint written after restoring to be byte-for-byte identical to the original. A text mismatch reports the first differing byte, corresponding line and column, a short decoded excerpt, and hexadecimal byte windows from both files; a binary mismatch reports a hexadecimal byte window. The raw windows are useful when the text diff has no changed hunk because different bytes decode to the same replacement characters. Different lengths or hashes alone do not identify the cause, so use the reported context to determine which serialized field first diverges.

The ``minimal_landscape`` functional fixtures enable ``simulation.checkpoints.serializationDebug``. When enabled, Weaver writes a ``.trace.tsv`` sidecar next to each checkpoint without changing the checkpoint format. Each record maps a serialized field to its byte range and source location; the comparison reports the narrowest field covering the first differing byte and also checks that the original and restored traces match. This diagnostic mode adds runtime and disk overhead and is disabled by default when the property is omitted.

On failure, inspect ``failure.json`` and the copied ``outputs/`` under the reported ``functional_failures/`` directory. ``config_used/`` contains the exact resume configuration and staged checkpoint. Other ``functional_*`` tests marked ``Not Run`` are dependent on the failed comparison fixture; they are skipped rather than independently failing.

Checkpoint-change tests
=======================

The current ``minimal_landscape`` case registers these scenarios for both text and binary:

``functional_<format>_population_change_addition``
   Uses the initial checkpoint retained by the comparison phase. It compares an unchanged resume with one applying the configured addition, checking the initial animal snapshot by species and instar before simulation steps change the population.

``functional_<format>_animal_species_additions``
   Depends on the comparison fixture but generates a separate checkpoint for its own scenario. It clones ``Cricotopus_spx`` as ``Cricotopus_spx_clone``, extends both ontogenetic-link matrices, resumes with one individual, and asserts the initial population count. It does not currently assert individual trait values.

``functional_<format>_resource_species_additions``
   Depends on the same checkpoint-comparison and failure-artifact cleanup fixtures as the other change tests. It compares a resume without changes against one adding ``Biofilm_clone`` without a patch. The runner clones the ``Biofilm`` resource JSON and changes its name automatically. Both runs enable ``saveCellsEachDay``; the output analyzer asserts that the ``Biofilm_clone`` column is absent from the unchanged landscape and present after applying the change.

``functional_<format>_resource_patch_additions``
   Uses the same dependencies but does not add a species. It clones the existing ``Biofilm`` patch and moves it to ``x=1050..1250``, ``y=0..1000``, outside the existing patch's ``x=0..1000`` area. With ``saveCellsEachDay`` enabled, the analyzer compares baseline and changed snapshots and requires Biofilm mass to increase in every output cell covered by the new patch. Only the species-addition test extends the ontogenetic-link matrices; this patch-only test leaves them unchanged.

``functional_<format>_obstacle_patch_additions``
   Uses the same checkpoint-comparison and failure-artifact cleanup fixtures. The runner creates a baseline resume and a changed resume, with no species or resource changes. For the changed resume it clones the existing obstacle patch configuration and moves it to ``x=800..850``, ``y=0..50``, outside the original obstacle patch at ``x=0..750``. This covers one 50-by-50 unit cell. With ``saveCellsEachDay`` enabled, the filesystem analyzer requires the ``obstacle`` column to be ``0`` in the baseline and ``1`` after the patch in the target cell (output indices ``X=16``, ``Y=0``).

``functional_<format>_moisture_patch_additions``
   Uses the same checkpoint-comparison and failure-artifact cleanup fixtures. The runner clones the existing ``moisture_river`` and ``moisture_ground`` patches, assigns them higher priority, and sets both temperature cycles to ``[450, 450]``. The original shapes and all other source parameters are retained, so the two patches cover the whole landscape without changing its humidity or resource-capacity settings. Both resumes save animal snapshots at the start and end of the first timestep; the filesystem analyzer confirms both runs start with the same Cricotopus life stages, the unchanged resume retains ``ACTIVE`` individuals, and no ``ACTIVE`` individuals remain in the changed run while ``SHOCKED`` individuals are present. No resource species or resource patch is added.

``functional_<format>_habitat_domain_patch_additions``
   Uses the same checkpoint-comparison and failure-artifact cleanup fixtures. The runner adds a cubic habitat-domain patch covering the single cell ``x=800..850``, ``y=0..50`` and marking ``Cricotopus_spx`` instar ``1`` as habitat domain. Both resumes enable ``saveCellsEachDay``; the filesystem analyzer reads ``habitat_domain_cells.txt`` and requires the target ``(X=16, Y=0, species=Cricotopus_spx, instar=1)`` record to appear only in the changed resume, with no other records added or removed.

For the current cases, this is six checkpoint tests plus fourteen change tests. CTest also runs ``functional_failure_artifacts_cleanup`` as a setup fixture.

Failure artifacts
=================

At the beginning of a CTest functional run, ``functional_failure_artifacts_cleanup`` removes artifacts from the previous run. A failing runner preserves ``config_used/`` (the exact Weaver input, including a staged checkpoint), source configurations, generated outputs, ``stdout.txt``, ``stderr.txt``, and ``failure.json`` under:

.. code-block:: text

   <functional-build-dir>/functional_failures/<test-name>/<UTC timestamp>_<process id>/

The location can be changed with ``WEAVER_FUNCTIONAL_FAILURE_ARTIFACTS_DIR``; it must be a dedicated directory below the functional-test build directory. Artifacts remain until the next functional-test run.
