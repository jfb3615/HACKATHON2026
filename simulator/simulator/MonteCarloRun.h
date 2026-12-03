// MC's Metropolis class behind the Simulation interface, used as it is.
// One advance() is one sweep.  In warm-up the trial step is nudged towards
// 50 % acceptance; in production it stays fixed, otherwise detailed balance
// no longer holds.
#ifndef SIMULATOR_MONTECARLORUN_H
#define SIMULATOR_MONTECARLORUN_H

#include "simulator/Simulation.h"
#include "Metropolis.h"

class MonteCarloRun : public Simulation {
public:
    // model has to outlive this object; delta is the starting trial step
    MonteCarloRun(Model& model, double temperature, double delta = 0.1);

    std::string method() const override { return "MC"; }
    void advance(Phase phase) override;
    Record record() const override;
    const Model& model() const override { return _model; }

    double delta() const { return _delta; }

private:
    Model& _model;
    Metropolis _sampler;
    double _temperature;
    double _delta;
    double _acceptance = -1;
    unsigned long _sweeps = 0;
};

#endif
