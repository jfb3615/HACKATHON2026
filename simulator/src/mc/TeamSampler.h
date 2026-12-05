// Metropolis in a file of its own: Metropolis.h has a global struct Sample, like the framework
#ifndef TEAMSAMPLER_H
#define TEAMSAMPLER_H
#include <memory>

class Metropolis;
class Model;

class TeamSampler {
public:
    TeamSampler(Model& model, double temperature, unsigned int seed);
    ~TeamSampler();

    double sweep(double delta);   // N tries; returns the accepted fraction
    bool move(double delta);

private:
    std::unique_ptr<Metropolis> _metropolis;
};

#endif
