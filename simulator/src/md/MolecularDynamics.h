// Molecular dynamics through the MD package's MolecularDynamo; one advance() is one step.
// Without a bath: constant energy, with the temperature brought to the target by
// rescaling in the warm-up. With a bath: MolecularDynamo's Langevin thermostat.
#ifndef MOLECULARDYNAMICS_H
#define MOLECULARDYNAMICS_H
#include "Simulation.h"
#include "System.h"
#include <memory>

class MolecularDynamo;

class MolecularDynamics : public Simulation {
public:
    MolecularDynamics(System& system, double timeStep, double temperature, unsigned int rescaleEvery = 200);
    ~MolecularDynamics() override;

    std::string method() const override { return "MD"; }
    void advance(Phase phase) override;
    Sample sample() const override;
    const System& system() const override { return _system; }

    void setTemperature(double temperature) override;

    // Langevin heat bath with friction gamma (1/t0); 0 for none
    void setBath(double friction, unsigned int seed);
    double bath() const { return _bath; }

    double timeStep() const { return _dt; }
    double time() const { return _time; }

    void step();

private:
    void connect();

    System& _system;
    std::unique_ptr<MolecularDynamo> _dynamo;
    unsigned long _generation = 0;     // of the Model the dynamo works on
    double _dt;
    double _target;                    // wanted temperature
    unsigned long _wait;               // steps until the next rescaling
    double _time = 0;
    unsigned long _count = 0;          // steps since the last rescaling
    unsigned long _used = 0;           // of which this many are in the sums
    double _sumK = 0;
    double _sumK2 = 0;
    double _bath = 0;
    unsigned int _seed = 1;
    unsigned int _connections = 0;
};

#endif
