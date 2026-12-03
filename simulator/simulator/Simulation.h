// What the simulator calls.  Simulation moves a Model on by one step and
// reports the numbers of that moment; there is one adapter per method (MD,
// MC) in src/.  Observer is shown the Model every few steps, for g(r) and
// the like.
//
// Both are only ever called from the thread of their own run, one call at a
// time, so they need no locks.  Lennard-Jones units throughout.
#ifndef SIMULATOR_SIMULATION_H
#define SIMULATOR_SIMULATION_H

#include <string>

class Model;

// In warm-up a method may adjust itself (rescale velocities, tune the MC
// step).  In production it may not, that's when we measure.
enum class Phase { WARMUP, PRODUCTION };

// The numbers of one moment, for the whole box (not per atom).
struct Record {
    unsigned long step = 0;     // MD time steps or MC sweeps since the run began (set by the run)
    double time = 0;            // MD: time in units of sigma sqrt(m / epsilon).  MC: equal to step
    double temperature = 0;     // MD: from the velocities now.  MC: the temperature of the chain
    double kinetic = 0;         // MD: sum of m v^2 / 2.  MC: 3/2 N T
    double potential = 0;       // sum over pairs of u(r), as the Model computes it
    double virial = 0;          // sum over pairs of r . F (positive when the pair repels)
    double pressure = 0;        // N T / V + virial / (3 V)
    double acceptance = -1;     // MC: accepted fraction of the last sweep.  MD: -1
    double stepSize = 0;        // MD: time step.  MC: size of a trial move
    bool production = false;    // false during warm-up (set by the run)
};

class Simulation {
public:
    virtual ~Simulation() = default;

    // "MD" or "MC", as in the configuration files
    virtual std::string method() const = 0;

    // One MD time step, or one MC sweep of N trial moves.  Throws
    // std::runtime_error if the state goes bad, e.g. an energy that isn't finite.
    virtual void advance(Phase phase) = 0;

    // The numbers of the present configuration.  Should be cheap, no loop
    // over pairs.  The run fills in step and production.
    virtual Record record() const = 0;

    // for the observers, and to copy the positions out
    virtual const Model& model() const = 0;
};

class Observer {
public:
    virtual ~Observer() = default;

    // Called between two steps.  Don't change the Model, and be quick: the
    // simulation waits meanwhile.
    virtual void observe(const Model& model, const Record& record) = 0;
};

#endif
