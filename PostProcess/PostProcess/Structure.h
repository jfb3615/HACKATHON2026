// Post-processing: numbers that tell the phases apart, from one configuration.
#ifndef STRUCTURE_H
#define STRUCTURE_H
#include <Eigen/Dense>
#include <vector>

// All functions take the atoms in a periodic cubic box of side boxLength
namespace Structure {

using Positions = std::vector<Eigen::Vector3d>;

// How crystalline the configuration is, for an fcc crystal lined up with the box
double crystalOrder(const Positions& positions, double boxLength);

// The same question asked without knowing how the crystal lies in the box
double bondOrder(const Positions& positions, double boxLength);

// Mean number of other atoms closer than `distance` to an atom
double neighbours(const Positions& positions, double boxLength, double distance);

// g(r) of this one configuration, in bins of the given width from 0 to rMax
std::vector<double> pairCorrelation(const Positions& positions, double boxLength, double rMax, double binWidth);

// For every atom, the number of others closer than `distance`
std::vector<int> coordination(const Positions& positions, double boxLength, double distance);

}   // namespace Structure

#endif
