# Animal species additions to a checkpoint

This scenario runs for both text and binary checkpoints. It generates an initial checkpoint from `minimal_landscape`, resumes it with one new animal species, and checks the start-of-step snapshot for exactly one individual of that species.

To keep the fixture small and schema-current, the runner clones the base `Cricotopus_spx` species configuration as `Cricotopus_spx_clone` and sets its initial population to one individual in the first instar. It extends both ontogenetic-link matrices with matching `Cricotopus_spx_clone` columns, copied from the source species' predator columns, and adds zero-valued prey rows for the clone. The test-specific `simulation_params.json` enables the initial animal snapshot used by the output analyzer.
