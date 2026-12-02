
#include "Metropolis.h"
#include "Model/Model.h"

#include <cmath>
#include <random>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include <numeric>

// --------------------------------------------------------------
// METROPOLIS HASTINGS
// --------------------------------------------------------------

Metropolis::Metropolis(Model& physicalSystem, double temperature)
    : physicalSystem(physicalSystem),
      beta(0.0),
      engine(std::random_device{}()),
      uniform(0.0, 1.0),
      particle(0, physicalSystem.getN() - 1),
      displacement(0.0, 1.0)
{
    if (temperature <= 0.0) {
        throw std::invalid_argument("Temperature must be positive");
    }

    beta = 1.0 / temperature;
}

bool Metropolis::move(double delta)
{
    const std::size_t i = particle(engine);

    Eigen::Vector3d dx(
        delta * displacement(engine),
        delta * displacement(engine),
        delta * displacement(engine)
    );

    // Apply the displacement and returns delta U.
    const double dU = physicalSystem.move(i, dx).first;

    const bool accept =
        (dU <= 0.0) ||
        (uniform(engine) < std::exp(-beta * dU));

    // Restore the old position if the trial is rejected.
    if (!accept) {
        physicalSystem.move(i, -dx);
    }

    ++attempted;

    if (accept) {
        ++accepted;
    }

    return accept;
}

Sample Metropolis::sweep(double delta)
{
    accepted = 0;
    attempted = 0;

    for (std::size_t i = 0; i < physicalSystem.getN(); ++i) {
        move(delta);
    }

    return {
        physicalSystem.potentialEnergy(),
        physicalSystem.virial(),
        attempted > 0
            ? static_cast<double>(accepted) / attempted
            : 0.0
    };
}