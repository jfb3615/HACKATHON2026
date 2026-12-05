// What a run has measured, boiled down to averages with errors
#ifndef RESULTS_H
#define RESULTS_H
#include "Run.h"
#include "Statistics.h"
#include <iosfwd>
#include <string>
#include <vector>

struct Summary {
    RunConfig config;
    unsigned int particles = 0;
    double boxLength = 0;
    double cutoff = 0;
    std::string state;                // of the run: finished, stopped, ...
    size_t samples = 0;               // production samples behind the averages
    double seconds = 0;               // time the run took

    Estimate temperature;             // <T*>.  MD: measured.  MC: the set value, no error
    Estimate potentialModel;          // <Phi> / N of the model
    Estimate potential;               // <Phi> / N, full Lennard-Jones estimate
    Estimate energy;                  // U / N = 3/2 T + <Phi> / N, full Lennard-Jones estimate
    Estimate pressureModel;
    Estimate pressure;                // full Lennard-Jones estimate
    Estimate heatCapacity;            // C_V / N in units of k_B, from fluctuations
    Estimate thermalPressure;         // MC: (dP/dT) at constant volume, from fluctuations
    double correlationTime = 0;       // of the potential energy, in steps (MD) or sweeps (MC)

    double acceptance = -1;           // MC: mean accepted fraction in production
    double stepSize = 0;              // MC: displacement used in production.  MD: time step
    double energyDrift = 0;           // MD: change of E / N over the production run (straight-line fit)
    double energyFluctuation = 0;     // MD: rms scatter of E / N about that line

    unsigned long rdfConfigurations = 0;
    double rdfPotential = 0;          // <Phi> / N from g(r)
    double rdfEnergy = 0;             // U / N from g(r)
    double rdfPressure = 0;           // P from g(r)
    double rdfPeak = 0;               // position of the highest peak of g(r)
    double rdfPeakHeight = 0;
};

// Uses the production samples taken so far, so it also works on a run that is still going
Summary summarize(const Run& run);

// A table for people: Lennard-Jones units, then kelvin, kJ/mol and MPa
void printSummaries(std::ostream& out, const std::vector<Summary>& summaries);

// Files for plotting
// Comma-separated, with a line of column names under a few lines starting with #
void writeSamples(const std::string& path, const std::vector<Sample>& samples, unsigned int particles, const std::string& about = "");
void writeRadialDistribution(const std::string& path, const RadialDistribution& rdf);
void writeAutocorrelation(const std::string& path, const std::vector<Sample>& samples, unsigned int maxLag);

// The table of printSummaries() in a file, for reading
void writeSummaries(const std::string& path, const std::vector<Summary>& summaries);

// What every file of a results folder holds, column by column
void writeGuide(const std::string& path);

// The same table as comma-separated values with one header line
void writeSummaryTable(const std::string& path, const std::vector<Summary>& summaries);

// The atoms of one moment in the extended XYZ format, which OVITO, VMD and ASE read
void writeConfiguration(const std::string& path, const Snapshot& snapshot);

// All of it for a set of runs: folder/<run>/series.dat, rdf.dat, autocorrelation.dat
std::vector<Summary> writeResults(const std::string& folder, const std::vector<const Run*>& runs);

#endif
