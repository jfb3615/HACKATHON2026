// Post-processing: numbers that tell the phases apart, from one configuration.
#ifndef STRUCTURE_H
#define STRUCTURE_H
#include "System.h"
#include <vector>

namespace Structure {

// How crystalline the configuration is
double crystalOrder(const System& system);

// The same question asked without knowing how the crystal lies in the box
double bondOrder(const std::vector<System::Vector>& positions, double boxLength);
inline double bondOrder(const System& system) { return bondOrder(system.positions(), system.boxLength()); }

// Mean number of atoms within the cutoff of the potential around an atom
double neighbours(const System& system);

// g(r) of this one configuration, in bins of the given width from 0 to rMax
std::vector<double> pairCorrelation(const std::vector<System::Vector>& positions, double boxLength, double rMax,
                                    double binWidth);

// For every atom, the number of others closer than `distance`
std::vector<int> coordination(const std::vector<System::Vector>& positions, double boxLength, double distance);

}   // namespace Structure

#endif
