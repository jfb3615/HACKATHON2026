# simulator

This folder is the program that runs MD and MC: several runs at once, each in
its own thread, with a window to start, pause and stop them and to watch
energy, pressure, g(r) and the atoms while they go. At the end every run is
written to text files for the report. There is no physics in here. It all
comes from Model, MD, MC and PostProcess.

Below is how the simulator calls your code and what I need from each
package. You don't have to change your classes to fit an interface of mine.
I write a small adapter for each method in `src/`. For MC that adapter
exists already and runs the `Metropolis` class as it is in the repo.

## How a run works

A run is one Model, one method and the measurements attached to it, and it
lives entirely in one thread:

```text
model = Model(N, rho, T, seed)
sim   = MD or MC adapter, given the model
for step = 1 ... warmup + production:
    sim.advance(WARMUP or PRODUCTION)
    every k steps in production:
        record = sim.record()
        each measurement: observe(model, record)
        copy record and positions for the window and the files
    wait here if paused, leave if stopped
```

Only this thread touches the model, the method and the measurements. The
window only reads the copies. So none of the packages needs locks or threads
of its own.

## The interface

This is `simulator/Simulation.h`:

```cpp
enum class Phase { WARMUP, PRODUCTION };

struct Record {                 // one moment, whole box
    unsigned long step;
    double time;                // MD: time.  MC: sweeps
    double temperature;         // MD: from the velocities.  MC: of the chain
    double kinetic;             // MD: sum m v^2 / 2.  MC: 3/2 N T
    double potential;           // sum over pairs of u(r)
    double virial;              // sum over pairs of r . F
    double pressure;            // N T / V + virial / (3 V)
    double acceptance;          // MC: last sweep.  MD: -1
    double stepSize;            // MD: dt.  MC: trial step
    bool production;
};

class Simulation {
public:
    virtual std::string method() const = 0;      // "MD" or "MC"
    virtual void advance(Phase phase) = 0;       // one step or one sweep
    virtual Record record() const = 0;
    virtual const Model& model() const = 0;
};

class Observer {
public:
    virtual void observe(const Model& model, const Record& record) = 0;
};
```

`advance` is called once per step. In warm-up a method may adjust itself
(rescale velocities, change the MC step); in production it may not, since
that is when we measure. `record` is called every few steps and should be
cheap, no loop over pairs. `observe` is called only in production, between
two steps, and must not change the model.

## What every package should do

We use Lennard-Jones units in all the code (sigma, epsilon, m and k_B are 1).
For argon T* = T / 119.8 K, sigma is 0.3405 nm and the unit of pressure is
41.9 MPa. Kelvin and bar only appear when something is printed.

One step means one MD time step or one MC sweep of N trial moves.

Anything random should use a `std::mt19937` that belongs to the object and is
seeded from a constructor argument. With `std::random_device` two runs with
the same settings give different numbers and we can't test anything.

Please keep `std::cout` and file writing out of the libraries, and don't
start threads in them. If something goes wrong, throw: `std::invalid_argument`
for a bad argument, `std::runtime_error` if the state goes bad (an energy
that isn't finite, say). The simulator catches it, marks that run as failed
and shows the message, and the other runs carry on.

`potentialEnergy()` and `virial()` are sums over pairs, and the virial is
the sum of r . F, positive when the pair repels. The pressure is then
N T / V + virial / (3 V), the same for MD and MC.

## Model

The simulator uses the constructor `Model(N, rho, T, seed)` and `getN()`,
`getL()`, `getRho()`, `getX()`, `getV()`, `kineticEnergy()`,
`potentialEnergy()` and `virial()`.

While testing the MC adapter I compared the running energy with a full
recalculation (108 atoms, rho = 0.8, T = 1, then `update()`):

```text
sweep  500: running U/N  -8.29   recomputed U/N  -2.92
sweep 2000: running U/N  -4.52   recomputed U/N  -2.71
```

The two should be equal. In `move(i, dx)`, when a pair is beyond the cutoff
the loop skips it with `continue` and leaves the old `Us[i][j]`, `Us[j][i]`,
`Vs[i][j]` and `Vs[j][i]` in place, so a pair that has moved apart keeps its
energy. Setting those four to zero before the `continue` should fix it.
`update()` has the same `continue`, so it leaves old entries behind for the
next `move` too.

The recomputed value is also off. The cutoff is `L/4`, which for 108 atoms
at this density is 1.28 sigma, inside the first shell of neighbours. The
known U/N here is about -5.3. Could we use a fixed cutoff of 3 sigma as the
handout says (at most L/2 for small boxes), with the potential shifted so it
is zero at the cutoff? And two functions for the part beyond the cutoff,
assuming the atoms are spread evenly there:

```text
energyCorrection():    per atom  (8/3) pi rho (rc^-9 / 3 - rc^-3)
pressureCorrection():            (16/3) pi rho^2 (2/3 rc^-9 - rc^-3)
```

The other things I'd need, roughly in order of importance:

- an option to start on an fcc lattice (N = 4 n^3). Random positions overlap
  at liquid and solid density and the energy blows up;
- in `kick(i, dv)` the change of kinetic energy is `dv^2 + v.dv`, I think it
  should be `dv^2 / 2 + v.dv` with m = 1;
- after the bulk `kick(dvs)` the stored kinetic energy isn't updated until
  the next `update()`. MD needs it right after its last half kick, so an
  `updateKinetic()` would help;
- a trial move that doesn't move anything, `tryMove(i, dx)` returning the
  change of energy and virial, plus `accept(...)`. Then MC doesn't have to
  move an atom back when the move is rejected;
- the mutexes aren't needed if each model is only used from one thread, and
  `move` takes six of them for every trial move. Up to you.

I'll test the Model by comparing the running energy with `update()` after
1000 sweeps, the forces with a numerical derivative of the energy, and the
fcc start by counting 12 neighbours per atom.

## MD

Something along these lines, names are only a suggestion:

```cpp
class MolecularDynamics {
public:
    MolecularDynamics(Model& model, double dt, double temperature, unsigned int seed);
    void step();                        // one velocity Verlet step
    void rescale(double temperature);   // I only call it during warm-up
    double temperature() const;         // 2 K / (3N - 3)
    double time() const;
};
```

With the Model as it is, one step could look like this:

```text
step():
    model.kick(dt/2 * model.getA())     # half kick, a from the last update()
    model.move(dt * model.getV())       # drift
    model.update()                      # new forces, energy, virial
    model.kick(dt/2 * model.getA())     # second half kick
    model.updateKinetic()               # see Model above
    time += dt
```

My adapter calls `step()` and, during warm-up, rescales towards the wanted
temperature every few hundred steps. I'll check that the total energy stays
within 1e-3 per atom over 5000 steps at dt = 0.004, that halving dt makes the
error four times smaller, and that reversing the velocities brings the atoms
back to where they started.

## MC

`Metropolis` works with the adapter as it is. The one thing I really need is
a seed argument in the constructor in place of `std::random_device`.

Smaller things: once Model has `tryMove` and `accept`, it would be good to
use them. `Sample` is a very general name and the simulator includes all the
packages at once, so a different name or a namespace would avoid trouble
later. The adapter tunes the step during warm-up (2 % per sweep towards 50 %
acceptance) and freezes it in production. If you'd rather do the tuning in
your class, tell me and I'll call yours instead.

I'll check that 30 to 70 % of moves are accepted in the liquid, and that MC
and MD agree on energy and pressure within their errors at the same state.

## PostProcess

For the window and the report I need g(r) and averages with honest error
bars, for example:

```cpp
class PairCorrelation {
public:
    PairCorrelation(double rMax, double binWidth);   // rMax at most L/2
    void add(const Model& model);                    // one configuration
    size_t bins() const;
    double r(size_t bin) const;                      // middle of the bin
    double g(size_t bin) const;                      // 2 V / (N (N-1)) * pairs / shell volume
};

namespace Statistics {
    double mean(const std::vector<double>& x);
    double error(const std::vector<double>& x);      // with the autocorrelation time
    std::vector<double> autocorrelation(const std::vector<double>& x, size_t maxLag);
}
```

I'll wrap `add` in an Observer. MC's `MCMC_Monitor` does part of the
statistics already, maybe agree with MC on which one we keep. If g(r) is
used to get energy and pressure, bins of 0.01 sigma or less.

Even one file in `src/` now would let the package be switched on in the
build, and the simulator can't link without it.

## Visualization

A widget the window can hold, which draws what it is handed:

```cpp
void show(const std::vector<Eigen::Vector3d>& positions, double boxLength);
void colour(const std::vector<double>& values);      // optional, 0..1 per atom
```

It's called from the GUI thread with a copy of the positions. Please don't
keep a reference to a Model, the model of a running simulation changes in
another thread.

## Report

Each run will leave a folder like this:

```text
results/<set>/
    summary.csv         one row per run: name, method, N, T, rho, U/N, error, P, error, C_V, ...
    runs.cfg            the settings that made this set
    <run>/records.dat   one line per record, first line names the columns
    <run>/gr.dat        r and g(r)
```

If you need something else in there, tell me.

## Build

`add_subdirectory(PostProcess)` and `add_subdirectory(simulator)` in the top
`CMakeLists.txt` once both have code. The `CMakeLists.txt` here only uses
Model and MC for now, so it builds today. PostProcess and Visualization go in
when they build.

## What's here now

`simulator/Simulation.h` has the interface. `MonteCarloRun` is the MC
adapter. `FakeSimulation` does no physics and only counts how often it is
called, so I can test the threads, the queue and the window before MD
exists. `test/testInterfaces.cpp` runs both through the interface:

```text
ok  fake: one advance() per step
ok  fake: WARMUP only during warm-up
ok  fake: observed every 10 production steps
ok  fake: a failure reaches the run as an exception
MC: delta 0.059, acceptance 0.39
ok  MC: acceptance between 30 and 70 % after warm-up
ok  MC: observed every 10 production sweeps
ok  MC: temperature and kinetic energy of the chain
```

Next I'm writing the run thread with pause and stop, the queue, the
configuration file and the result files, then the window.

## To decide together

- Cutoff: 3 sigma like the handout, or 2.5?
- 256 atoms (fast) or 864 (better) for the final runs?
- Does MC step tuning stay in my adapter or go into MC?
- Which statistics do we keep, PostProcess or MC's monitor?

Jiaqi Gan, 2026-12-03
