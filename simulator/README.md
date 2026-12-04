# simulator

This is the program that runs our simulations. The EXPLORE page shows one
live system that you steer on the phase diagram. The EXPERIMENTS page runs
several simulations at once, one per thread, and writes the results to text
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
runs a configuration file without a window. The tests are run with
`ctest` in `build/simulator`.

The parts that use our packages are `src/model` (Model), `src/mc` (MC),
`src/md` (MD) and `src/vis` (Visualization). MD and the 3D view are still
placeholders. Until MD is in, the live page and the processes run MC.

Jiaqi Gan, 2026-12-03
