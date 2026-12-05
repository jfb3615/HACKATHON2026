// The two interfaces that the framework is built on
#ifndef SIMULATION_H
#define SIMULATION_H
#include <stdexcept>
#include <string>

class System;

// The observables at one moment
struct Sample {
    unsigned long step = 0;       // MD time steps or MC sweeps since the run began
    double time = 0;              // MD: time in units of t0.  MC: the same as step
    double temperature = 0;       // MD: 2K/(3N-3) at this moment
    double kinetic = 0;           // MD: kinetic energy at this moment.  MC: 3/2 N T
    double potential = 0;         // potential energy of the cut and shifted model
    double virial = 0;            // -1/2 sum r.F of the model
    double pressure = 0;          // N T / V - (2/3) virial / V with the temperature above
    double energyCorrection = 0;  // add to potential for the full Lennard-Jones estimate
    double pressureCorrection = 0;   // add to pressure for the full Lennard-Jones estimate
    double acceptance = -1;       // MC: accepted fraction of the last sweep.  MD: -1
    double stepSize = 0;          // MD: time step.  MC: largest displacement
    bool production = false;      // false while warming up

    // filled in by the Run, for following a system from one phase to another
    double density = 0;           // N / V at this moment
    double wanted = 0;            // the temperature the run asks for at this moment
    double order = 0;             // how crystalline: bond order Q6 over that of perfect fcc, so 1 for fcc and about 0 for a fluid
    double neighbours = 0;        // mean number of atoms within the cutoff of an atom
};

class Simulation {
public:
    enum class Phase { WARMUP, PRODUCTION };

    virtual ~Simulation() = default;

    // "MD", "MC", ... the name used in configuration files
    virtual std::string method() const = 0;

    // One unit of work: an MD time step or an MC sweep of N attempted moves
    virtual void advance(Phase phase) = 0;

    // The observables of the configuration as it is now
    virtual Sample sample() const = 0;

    // The system being simulated
    virtual const System& system() const = 0;

    // Asks for another temperature from now on
    virtual void setTemperature(double temperature) {
        (void)temperature;
        throw std::logic_error(method() + " cannot change its temperature during a run");
    }
};

class Observer {
public:
    virtual ~Observer() = default;

    // Called from the thread that runs the simulation, between two steps.
    virtual void observe(const System& system, const Sample& sample) = 0;
};

#endif
