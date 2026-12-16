# Add individuals to an existing checkpoint species

This scenario adds two `Cricotopus_spx` individuals to the second instar of the base `minimal_landscape` checkpoint. It is run against both text and binary checkpoints. After the deserialization test succeeds, the runner uses the initial checkpoint produced by that test and compares a resume without changes against a resume with this addition, using each run's initial animal snapshot before the first simulation step.

The checkpoint under test is therefore the deserialized run's initial checkpoint, not a separately generated checkpoint or a final checkpoint.
