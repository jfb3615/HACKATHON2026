#include "Monitor.h"
#include <numeric>

void MCMC_Monitor::record(const Sample& sample) {
    samples.push_back(sample);
}

double MCMC_Monitor::meanEnergy() const {
    if (samples.empty()) return 0.0;

    double sum = 0.0;
    for (const auto& s : samples) {
        sum += s.U;
    }
    return sum / samples.size();
}

double MCMC_Monitor::meanVirial() const {
    if (samples.empty()) return 0.0;

    double sum = 0.0;
    for (const auto& s : samples) {
        sum += s.W;
    }
    return sum / samples.size();
}

double MCMC_Monitor::meanAcceptance() const {
    if (samples.empty()) return 0.0;

    double sum = 0.0;
    for (const auto& s : samples) {
        sum += s.acceptance;
    }
    return sum / samples.size();
}