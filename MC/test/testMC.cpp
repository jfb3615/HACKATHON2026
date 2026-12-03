
#include "Model/Model.h"
#include "Metropolis.h"

#include <iostream>

int main() {

    // simulation parameters
    constexpr unsigned int N = 100;

    constexpr double density = 0.8;
    constexpr double temperature = 1.0;

    constexpr unsigned int burnInSteps = 20000;
    constexpr unsigned int samplingSteps = 100000;
    constexpr unsigned int tuneInterval = 1000;

    constexpr double minAcceptance = 0.30;
    constexpr double maxAcceptance = 0.70;

    // initialize physical system and MCMC sampler
    Model system(N, density, temperature);
    Metropolis sampler(system, temperature);

    double delta = 0.1;

    // --------------------------------------------------------------
    // BURN-IN
    // --------------------------------------------------------------

    std::cout << "Starting burn-in...\n";

    unsigned int accepted = 0;
    unsigned int attempted = 0;

    for (unsigned int step = 0; step < burnInSteps; ++step) {

        Sample sample = sampler.sweep(delta);

        accepted += static_cast<unsigned int>(sample.acceptance * N);
        attempted += N;

        if ((step + 1) % tuneInterval == 0) {

            double rate = static_cast<double>(accepted) / attempted;

            if (rate < minAcceptance) {
                delta *= 0.9;
            }
            else if (rate > maxAcceptance) {
                delta *= 1.1;
            }

            std::cout << "Burn-in step: " << step + 1 << " | Acceptance rate: " << rate << '\n';

            accepted = 0;
            attempted = 0;
        }
    }

    std::cout << "Burn-in complete.\n\n";

    // --------------------------------------------------------------
    // SAMPLING
    // --------------------------------------------------------------

    std::cout << "Starting sampling...\n";

    accepted = 0;
    attempted = 0;

    for (unsigned int step = 0; step < samplingSteps; ++step) {

        Sample sample = sampler.sweep(delta);

        accepted += static_cast<unsigned int>(sample.acceptance * N);
        attempted += N;

        if ((step + 1) % tuneInterval == 0) {

            double rate = static_cast<double>(accepted) / attempted;

            std::cout << "Sampling step: " << step + 1 << " | Acceptance rate: " << rate << '\n';
        }
    }

    // --------------------------------------------------------------
    // RESULTS
    // --------------------------------------------------------------

    std::cout << "\nSimulation completed.\n";

    std::cout << "Overall acceptance rate: "
              << static_cast<double>(accepted) / attempted
              << '\n';

    return 0;
}