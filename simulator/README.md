# simulator

This is the program that runs our simulations. The EXPLORE page shows one
live system that you steer on the phase diagram. The EXPERIMENTS page runs
several simulations at once, one per thread, and saves the results as CSV
files. The physics comes from Model, MC and MD; this folder only connects
them to the window.

![EXPLORE](docs/explore.png)

![EXPERIMENTS](docs/experiments.png)

Build and run from the top of the repo:

```
cmake -S . -B build
cmake --build build -j
./build/simulator/argon
```

`argon --hackathon` opens with the runs of the handout, and `argonbatch`
runs a configuration file without a window. Each run gets a folder with
`series.csv`, `rdf.csv`, `autocorrelation.csv`, `final.xyz` and its own
`run.cfg`, and the results folder has a `README.txt` that explains every
column. The tests are run with `ctest` in `build/simulator`.

The parts that use our packages are `src/model` (Model), `src/mc` (MC),
`src/md` (MD) and `src/vis` (Visualization). On the live page MD and MC
run side by side, and either can be switched off. The potential is
Lennard-Jones cut at 2.5 sigma and shifted to zero there, as in Model.
The energies and pressures shown add the tail corrections, so they
estimate full Lennard-Jones, like the phase diagram.

Jiaqi Gan, 2026-12-04
