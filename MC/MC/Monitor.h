#ifndef MONITOR_H
#define MONITOR_H

#include "Metropolis.h"
#include <vector>
#include <cstddef>

class MCMC_Monitor {
public:
    MCMC_Monitor() = default;

    // Store observables from one Monte Carlo sweep
    void record(const Sample& sample);

    // Calculate averages over all recorded sweeps
    double meanEnergy() const;
    double meanVirial() const;
    double meanAcceptance() const;

    // Statistical analysis
    double energyAutocorrelation(std::size_t lag) const;

    // Access recorded samples
    const std::vector<Sample>& getSamples() const;

    // Clear stored data
    void reset();

private:
    std::vector<Sample> samples;
};

#endif