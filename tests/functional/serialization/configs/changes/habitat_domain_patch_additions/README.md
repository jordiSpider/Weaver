# Habitat-domain patch addition

This configuration is used by the text and binary checkpoint functional tests. It enables `saveCellsEachDay` and runs one timestep so Weaver writes `habitat_domain_cells.txt`. The runner creates a one-cell cubic patch at `x=800..850`, `y=0..50` for `Cricotopus_spx`, instar `1`. The filesystem analyzer compares the file from an unchanged resume with the changed resume and requires exactly the expected `(X=16, Y=0, species=Cricotopus_spx, instar=1)` record to be added.
