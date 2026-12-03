// Post-processing: the pair correlation function g(r)
#ifndef RADIALDISTRIBUTION_H
#define RADIALDISTRIBUTION_H
#include "Simulation.h"
#include <vector>

class RadialDistribution : public Observer {
public:
    // Distances up to rMax, which must not be more than half the box length
    explicit RadialDistribution(double rMax, double binWidth = 0.002);

    void observe(const System& system, const Sample& sample) override;
    void add(const System& system);

    unsigned int bins() const { return static_cast<unsigned int>(_counts.size()); }
    double binWidth() const { return _width; }
    double rMax() const { return _width * _counts.size(); }
    double r(unsigned int bin) const { return (bin + 0.5) * _width; }
    double g(unsigned int bin) const;
    unsigned long configurations() const { return _configurations; }

    // The same data in bins that are `factor` times wider, for smoother plots
    RadialDistribution merged(unsigned int factor) const;

    // Number of neighbours within r of an atom, 4 pi rho times the integral of g r^2
    double neighbours(double r) const;

    // For the full Lennard-Jones potential, with g = 1 beyond rMax
    double potentialPerAtom() const;
    double energyPerAtom(double temperature) const { return 1.5 * temperature + potentialPerAtom(); }
    double pressure(double temperature) const;

private:
    double _width;
    std::vector<double> _counts;        // pairs per bin, summed over configurations
    unsigned long _configurations = 0;
    unsigned int _n = 0;                // atoms
    double _volume = 0;
};

#endif
