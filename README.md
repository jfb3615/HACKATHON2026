# HACKATHON2026

A molecular simulation of argon in C++, written for the Computational Physics 2026 Hackathon at the University of Pittsburgh. Molecular dynamics and Metropolis Monte Carlo run on the same Lennard-Jones model. A desktop application shows the atoms, the phase diagram and the measurements while the simulation runs.

![EXPLORE: an atom is followed, the state is changed on the phase diagram, a crystal is melted](simulator/docs/explore.gif)

![EXPERIMENTS: five runs in parallel, with time series, autocorrelation, replay and results](simulator/docs/experiments.gif)

## Features

- Molecular dynamics with velocity rescaling or a Langevin heat bath, and Metropolis Monte Carlo. Both use the same potential and can run side by side on the same state.
- A live system that is steered by clicking on the phase diagram, at constant volume or constant pressure.
- Six predefined processes across a phase boundary: melting, freezing, condensation, evaporation, isothermal compression and isobaric heating.
- Batch runs in parallel, with time series, g(r) and the autocorrelation function for each run.
- Averages of temperature, internal energy, pressure and heat capacity, with errors from the integrated autocorrelation time.
- A 3D view of the atoms in the periodic box. Any atom can be selected to read its position, speed, force and potential energy.
- Command-line programs for runs without a window, and results in CSV.

## Requirements

- A C++20 compiler
- CMake 3.16 or later
- Eigen 3, Qt 6, Qat, Coin and SoQt

These are the packages of the course. The code is built on macOS and Linux.

## Building

```bash
git clone https://github.com/jfb3615/HACKATHON2026.git
cd HACKATHON2026
cmake -S . -B build
cmake --build build -j
```

The programs are written to `build/bin`.

## Usage

```bash
./build/bin/argon
```

The application opens on the EXPLORE page. On first use a short guide goes through the parts of the window; F1 shows it again.

| Command | Description |
|---|---|
| `argon` | Open the application on the live view |
| `argon --hackathon` | Open with the six runs of the handout on the list |
| `argon runs.cfg` | Open with the runs of a configuration file on the list |
| `argonbatch runs.cfg results` | Do the runs of a configuration file without a window |
| `argonbatch --hackathon results` | Do the six runs of the handout without a window |
| `argonbatch --processes results` | Do the six processes without a window |
| `argondata results` | List the contents of a results folder |
| `animate results/melt film.gif` | Make an animated GIF of a recorded process |

A configuration file has one block per run. Examples are in `simulator/config`.

```ini
[liquid-md]
method       = MD
temperature  = 0.751
density      = 0.82
cells        = 4        # N = 256
warmup       = 20000
production   = 200000
```

## Output

Each run has a folder with these files:

| File | Contents |
|---|---|
| `series.csv` | Temperature, energies, pressure and density at each sample |
| `rdf.csv` | Pair correlation function g(r) |
| `autocorrelation.csv` | Autocorrelation of the potential energy |
| `final.xyz` | Final positions and velocities; a later run can start from this file |
| `run.cfg` | Configuration of the run |
| `frames.bin` | Recorded frames of a process |

The results folder also contains `summary.csv`, with the averages and errors of all runs, and `README.txt`, which describes every column.

## Repository layout

```
Model/           Lennard-Jones system: positions, forces, energy, pressure
MC/              Metropolis Monte Carlo
MD/              Molecular dynamics: integrators and thermostats
PostProcess/     g(r), statistics, structure, autocorrelation
Visualization/   3D scene of the atoms (Coin, SoQt)
simulator/       The application and the command-line programs
report/          Summary report (LaTeX)
```

`Model`, `MC`, `MD`, `PostProcess` and `Visualization` are libraries. Each keeps its headers in a folder of its own name, its sources in `src` and its tests in `test`. The simulator links all five. Its calls to `Model`, `MC` and `MD` are confined to `simulator/src/adapters`.

## Tests

```bash
ctest --test-dir build
```

This runs the three test programs of the simulator. The libraries have test programs of their own in `build/bin`: `testModel`, `testMC`, `testMD` and `corrtest`.

## Model and units

The atoms interact through the Lennard-Jones potential, truncated at 2.5 σ and shifted to zero at the cutoff. The energies and pressures reported by the programs include the standard tail corrections and are therefore estimates for the full Lennard-Jones potential. The phase diagram is that of the full potential.

The code works in reduced units. For argon:

| Quantity | Unit | Value |
|---|---|---|
| Length | σ | 3.405 Å |
| Energy | ε | 1.654 × 10⁻²¹ J (ε/k<sub>B</sub> = 119.8 K) |
| Time | σ (m/ε)<sup>1/2</sup> | 2.15 ps |
| Pressure | ε/σ³ | 41.9 MPa |

State points of the handout:

| State | T | P | T\* | ρ\* |
|---|---|---|---|---|
| Gas | 100 K | 1 bar | 0.835 | 0.0029 |
| Liquid | 90 K | 10 bar | 0.751 | 0.82 |
| Solid | 70 K | 5 bar | 0.584 | 0.98 |

## Authors

| Name | Part |
|---|---|
| Nathan | Model |
| Shalini | Markov chain Monte Carlo |
| Lucas | Molecular dynamics |
| Youssef | Post-processing |
| Jiaqi | Integration, simulator |
| Elias | Visualization |
| Francis | Summary report |
| Joseph F. Boudreau | Project manager |

## License

This project is licensed under the GNU Lesser General Public License,
version 3 or later (`LGPL-3.0-or-later`). See [`LICENSE`](LICENSE) for the
full license text.
