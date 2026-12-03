#ifndef MONITOR_H
#define MONITOR_H

#include "Metropolis.h"
#include <vector>
#include <cstddef>

class MCMC_Monitor {
public:
    MCMC_Monitor() = default;

    void record(const Sample& sample);

    // calculate averages over all recorded sweeps
    double meanEnergy() const;
    double meanVirial() const;
    double meanAcceptance() const;

    // statistical analysis
    double energyAutocorrelation(std::size_t lag) const;

    // access recorded samples
    const std::vector<Sample>& getSamples() const;

    // clear stored data
    void reset();

private:
    std::vector<Sample> samples;
};

#endif