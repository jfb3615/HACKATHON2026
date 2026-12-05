#ifndef METROPOLIS_H
#define METROPOLIS_H

#include "Model/Model.h"
#include <random>
#include <cstddef>

struct Sample {
    double U;            // potential energy of the system
    double W;            // virial of the system
    double acceptance;   // fraction of proposed moves accepted
};

class Metropolis {
public:
    // Constructs the Metropolis sampler for a physical system
    // at the specified temperature. The same seed gives the same chain.
    Metropolis(Model& physicalSystem, double temperature, unsigned int seed = 1);

    // Attempts to move a randomly selected particle.
    // Returns true if the proposed move is accepted and false otherwise.
    // delta controls the maximum size of the proposed displacement.
    bool move(double delta);

    // Performs one Monte Carlo sweep, attempting to move every particle
    // once on average. Returns the energy, virial, and acceptance rate.
    Sample sweep(double delta);

private:
    Model& physicalSystem;    // the physical system being simulated
    double beta;              // inverse of temperature

    // normally distributed displacement
    std::mt19937 engine;
    std::uniform_real_distribution<double> uniform;
    std::uniform_int_distribution<std::size_t> particle;
    std::normal_distribution<double> displacement;

    unsigned int accepted = 0;
    unsigned int attempted = 0;
};

#endif