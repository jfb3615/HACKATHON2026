#ifndef METROPOLIS_H
#define METROPOLIS_H

#include "Model/Model.h"
#include <random>
#include <cstddef>

struct Sample {
    double U;
    double W;
    double acceptance;
};

class Metropolis {
public:
    Metropolis(Model& physicalSystem, double temperature);

    bool move(double delta);
    Sample sweep(double delta);

private:
    Model& physicalSystem;
    double beta;

    std::mt19937 engine;
    std::uniform_real_distribution<double> uniform;
    std::uniform_int_distribution<std::size_t> particle;
    std::normal_distribution<double> displacement;

    unsigned int accepted = 0;
    unsigned int attempted = 0;
};

#endif