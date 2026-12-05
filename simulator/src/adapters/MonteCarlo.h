// Monte Carlo through the MC package's Metropolis; one advance() is one sweep.
#ifndef MONTECARLO_H
#define MONTECARLO_H
#include "Simulation.h"
#include "System.h"
#include "TeamSampler.h"
#include <memory>

class MonteCarlo : public Simulation {
public:
    MonteCarlo(System& system, double temperature, double displacement, unsigned int seed = 1);

    std::string method() const override { return "MC"; }
    void advance(Phase phase) override;
    Sample sample() const override;
    const System& system() const override { return _system; }

    void setTemperature(double temperature) override;

    double temperature() const { return _temperature; }
    double displacement() const { return _displacement; }
    double acceptance() const { return _acceptance; }      // of the last sweep
    unsigned long sweeps() const { return _sweeps; }

    bool move();

private:
    void connect();

    static constexpr double TARGET = 0.5;
    static constexpr unsigned int REFRESH = 100;   // sweeps between full recalculations of the energy

    System& _system;
    std::unique_ptr<TeamSampler> _sampler;
    unsigned long _generation = 0;     // of the Model the sampler works on
    double _temperature;
    double _displacement;
    double _acceptance = 0;
    bool _driven = false;
    unsigned long _sweeps = 0;
    unsigned int _seed;
    unsigned int _connections = 0;     // each new sampler gets the next seed
};

#endif
