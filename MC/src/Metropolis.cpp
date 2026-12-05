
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

// Constructor: initializes the Metropolis sampler for a given physical
// system and temperature.
Metropolis::Metropolis(Model& physicalSystem, double temperature, unsigned int seed)
    : physicalSystem(physicalSystem),
      beta(0.0),
      engine(seed),
      uniform(0.0, 1.0),
      particle(0, physicalSystem.getN() - 1),
      displacement(0.0, 1.0)
{   
    // Temperature must be positive for the Metropolis algorithm.
    if (temperature <= 0.0) {
        throw std::invalid_argument("Temperature must be positive");
    }

     // Calculate inverse temperature assuming k_B = 1.
    beta = 1.0 / temperature;
}

// Attempts one Metropolis move for a randomly selected particle.
// Returns true if the move is accepted and false if it is rejected.
bool Metropolis::move(double delta)
{   
    // Randomly select a particle from the system.
    const std::size_t i = particle(engine);

    // Generate a random displacement in each spatial direction (x, y, z).
    // Each component is drawn from a normal distribution and scaled by delta.
    Eigen::Vector3d dx(
        delta * displacement(engine),
        delta * displacement(engine),
        delta * displacement(engine)
    );

    // Apply the Metropolis-Hastings acceptance criterion:
    // Accept automatically if the energy decreases or stays the same.
    // If the energy increases, accept with probability exp(-beta * dU).
    const double dU = physicalSystem.move(i, dx).first;

    const bool accept =
        (dU <= 0.0) ||
        (uniform(engine) < std::exp(-beta * dU));
    
    // If the move is rejected, reverse the displacement to restore
    // the particle to its original position.
    // Restore the old position if the trial is rejected.
    if (!accept) {
        physicalSystem.move(i, -dx);
    }

    // Increment the total number of attempted moves.
    ++attempted;

    // Increment the accepted-move counter if the move was successful.
    if (accept) {
        ++accepted;
    }

    return accept;
}

// Performs one Monte Carlo sweep, consisting of N attempted particle moves.
// Returns the potential energy, virial, and acceptance rate for the sweep.
Sample Metropolis::sweep(double delta)
{   

    // Reset acceptance counters at the beginning of each sweep.
    accepted = 0;
    attempted = 0;

    // Attempt one move for each particle in the system.
    for (std::size_t i = 0; i < physicalSystem.getN(); ++i) {
        move(delta);
    }

    // Return the system's potential energy, virial, and acceptance rate.
    // The acceptance rate is the fraction of attempted moves that were accepted.
    return {
        physicalSystem.potentialEnergy(),
        physicalSystem.virial(),
        attempted > 0
            ? static_cast<double>(accepted) / attempted
            : 0.0
    };
}