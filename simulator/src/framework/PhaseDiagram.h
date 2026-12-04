// The phase diagram of the Lennard-Jones system in the plane of density and temperature
#ifndef PHASEDIAGRAM_H
#define PHASEDIAGRAM_H
#include <utility>
#include <vector>

namespace PhaseDiagram {

constexpr double TRIPLE_TEMPERATURE = 0.687;
constexpr double CRITICAL_TEMPERATURE = 1.291;   // NIST, from the same simulations as the table
constexpr double CRITICAL_DENSITY = 0.317;

// Densities of the two fluids that coexist, for T between the triple and the critical point
double gasDensity(double temperature);
double liquidDensity(double temperature);

// Densities of the liquid that starts to freeze and of the crystal that starts to melt
double freezingDensity(double temperature);
double meltingDensity(double temperature);

// Density of the crystal in equilibrium with its (very thin) vapour
double sublimationDensity(double temperature);

enum class Phase { GAS, LIQUID, FLUID, SOLID, GAS_LIQUID, LIQUID_SOLID, GAS_SOLID };

// What equilibrium has at this density and temperature
Phase phaseAt(double density, double temperature);
const char* name(Phase phase);

// The lines as lists of (density, temperature), for drawing
using Line = std::vector<std::pair<double, double>>;
Line gasLine();                          // triple point up to the critical point
Line liquidLine();                       // critical point down to the triple point
Line freezingLine(double highest);
Line meltingLine(double highest);
Line sublimationLine(double lowest);     // triple point down to the given temperature

}   // namespace PhaseDiagram

#endif
