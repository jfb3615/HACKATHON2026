// Molecular dynamics: placeholder until MolecularDynamo::step() is in the MD package.
// a run with method MD fails on its first step and says why
#ifndef MOLECULARDYNAMICS_H
#define MOLECULARDYNAMICS_H
#include "Simulation.h"
#include "System.h"

class MolecularDynamics : public Simulation {
public:
    MolecularDynamics(System& system, double timeStep, double temperature, unsigned int rescaleEvery = 200);

    std::string method() const override { return "MD"; }
    void advance(Phase phase) override;
    Sample sample() const override;
    const System& system() const override { return _system; }

    void setTemperature(double temperature) override;
    void setBath(double collisions, unsigned int seed);
    double bath() const { return _bath; }

    double timeStep() const { return _dt; }
    double time() const { return _time; }

    void step();

private:
    System& _system;
    double _dt;
    double _target;
    double _time = 0;
    double _bath = 0;
};

#endif
