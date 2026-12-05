#include "Results.h"
#include "Units.h"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <stdexcept>

namespace {

// Straight-line fit y = a + b i
void drift(const std::vector<double>& y, double& change, double& scatter) {
    change = scatter = 0;
    const size_t n = y.size();
    if (n < 3) return;
    double xMean = 0.5 * (n - 1), yMean = Statistics::mean(y), sxy = 0, sxx = 0;
    for (size_t i = 0; i < n; ++i) {
        sxy += (i - xMean) * (y[i] - yMean);
        sxx += (i - xMean) * (i - xMean);
    }
    double slope = sxy / sxx, sum = 0;
    for (size_t i = 0; i < n; ++i) {
        double residual = y[i] - yMean - slope * (i - xMean);
        sum += residual * residual;
    }
    change = slope * (n - 1);
    scatter = std::sqrt(sum / n);
}

std::string number(double value, double error, int decimals) {
    char text[64];
    if (error > 0) std::snprintf(text, sizeof text, "%.*f +- %.*f", decimals, value, decimals, error);
    else std::snprintf(text, sizeof text, "%.*f", decimals, value);
    return text;
}

std::string number(const Estimate& e, int decimals) {
    return number(e.value, e.error, decimals);
}

}   // namespace

Summary summarize(const Run& run) {
    Summary s;
    s.config = run.config();
    s.particles = run.particles();
    s.boxLength = run.boxLength();
    s.cutoff = run.cutoff();
    s.state = toString(run.state());
    s.seconds = run.secondsRunning();
    const double n = s.particles;

    std::vector<double> temperature, kinetic, potential, potentialFull, energy, total, pressure, pressureFull;
    double accepted = 0;
    bool dynamics = true;   // molecular dynamics: no acceptance rate
    for (const Sample& x : run.samples()) {
        if (!x.production) continue;
        temperature.push_back(x.temperature);
        kinetic.push_back(x.kinetic);
        potential.push_back(x.potential / n);
        potentialFull.push_back((x.potential + x.energyCorrection) / n);
        energy.push_back(1.5 * x.temperature + (x.potential + x.energyCorrection) / n);
        total.push_back((x.kinetic + x.potential) / n);
        pressure.push_back(x.pressure);
        pressureFull.push_back(x.pressure + x.pressureCorrection);
        if (x.acceptance >= 0) {
            dynamics = false;
            accepted += x.acceptance;
        }
        s.stepSize = x.stepSize;
    }
    s.samples = potential.size();
    if (s.samples == 0) return s;

    s.temperature = dynamics ? Statistics::average(temperature) : Estimate{s.config.temperature, 0.0};
    s.potentialModel = Statistics::average(potential);
    s.potential = Statistics::average(potentialFull);
    s.energy = Statistics::average(energy);
    s.pressureModel = Statistics::average(pressure);
    s.pressure = Statistics::average(pressureFull);
    s.correlationTime = Statistics::correlationTime(potential) * s.config.sampleEvery;

    if (dynamics && !s.config.canonical()) {
        // constant energy: C_V from the fluctuations of the kinetic energy
        const double f = 3 * n - 3;
        s.heatCapacity = Statistics::blocked(kinetic, [f, n](const std::vector<double>& k) {
            double m = Statistics::mean(k);
            return 0.5 * f / (1.0 - 0.5 * f * Statistics::variance(k) / (m * m)) / n;
        });
        drift(total, s.energyDrift, s.energyFluctuation);
    } else {
        // constant temperature: C_V = 3/2 N + (<Phi^2> - <Phi>^2) / T^2
        const double T = s.config.temperature;
        s.heatCapacity = Statistics::blocked(potential, [T, n](const std::vector<double>& phi) {
            return 1.5 + n * Statistics::variance(phi) / (T * T);
        });
        if (!dynamics) s.acceptance = accepted / s.samples;

        // (dP/dT)_V = rho + (<P Phi> - <P><Phi>) / T^2, with its error from ten blocks
        const double rho = n / (s.boxLength * s.boxLength * s.boxLength);
        auto coefficient = [&](size_t from, size_t to) {
            std::vector<double> p(pressure.begin() + from, pressure.begin() + to), phi(potential.begin() + from, potential.begin() + to);
            return rho + n * Statistics::covariance(p, phi) / (T * T);
        };
        s.thermalPressure.value = coefficient(0, s.samples);
        const size_t blocks = 10, length = s.samples / blocks;
        if (length > 1) {
            std::vector<double> values;
            for (size_t b = 0; b < blocks; ++b) values.push_back(coefficient(b * length, (b + 1) * length));
            s.thermalPressure.error = std::sqrt(Statistics::variance(values) / (blocks - 1));
        }
    }

    RadialDistribution rdf = run.radialDistribution();
    s.rdfConfigurations = rdf.configurations();
    if (rdf.configurations() > 0) {
        s.rdfPotential = rdf.potentialPerAtom();
        s.rdfEnergy = rdf.energyPerAtom(s.temperature.value);
        s.rdfPressure = rdf.pressure(s.temperature.value);
        for (unsigned int bin = 0; bin < rdf.bins(); ++bin) {
            if (rdf.g(bin) > s.rdfPeakHeight) {
                s.rdfPeakHeight = rdf.g(bin);
                s.rdfPeak = rdf.r(bin);
            }
        }
    }
    return s;
}

void printSummaries(std::ostream& out, const std::vector<Summary>& summaries) {
    char line[400];
    // a process changes its state on the way: its averages are along a path
    bool anyProcess = false;
    auto label = [&anyProcess](const Summary& s) {
        if (!s.config.process()) return s.config.name;
        anyProcess = true;
        return s.config.name + " *";
    };
    out << "Lennard-Jones units (energies per atom in epsilon, pressure in epsilon/sigma^3)\n";
    std::snprintf(line, sizeof line, "%-18s %-3s %5s %7s %7s  %-17s %-19s %-21s %-21s %-15s\n", "run", "", "N", "T* set",
                  "rho*", "<T*>", "U/N", "P", "P (model)", "C_V/N k");
    out << line;
    for (const Summary& s : summaries) {
        std::snprintf(line, sizeof line, "%-18s %-3s %5u %7.4f %7.4f  %-17s %-19s %-21s %-21s %-15s\n", label(s).c_str(),
                      s.config.method.c_str(), s.particles, s.config.temperature, s.config.density,
                      number(s.temperature, 4).c_str(), number(s.energy, 4).c_str(), number(s.pressure, 5).c_str(),
                      number(s.pressureModel, 5).c_str(), number(s.heatCapacity, 2).c_str());
        out << line;
    }

    out << "\nFrom g(r), and how the run went\n";
    std::snprintf(line, sizeof line, "%-18s %10s %10s %9s %7s  %9s %9s %10s %7s %11s %11s %8s\n", "run", "U/N g(r)",
                  "P g(r)", "peak at", "height", "samples", "tau", "accepted", "dP/dT", "E drift", "E scatter", "seconds");
    out << line;
    for (const Summary& s : summaries) {
        char accepted[16] = "-", slope[16] = "-", driftText[24] = "-", scatterText[24] = "-";
        if (s.acceptance >= 0) {
            std::snprintf(accepted, sizeof accepted, "%.3f", s.acceptance);
            std::snprintf(slope, sizeof slope, "%.3g", s.thermalPressure.value);
        } else {
            std::snprintf(driftText, sizeof driftText, "%.1e", s.energyDrift);
            std::snprintf(scatterText, sizeof scatterText, "%.1e", s.energyFluctuation);
        }
        std::snprintf(line, sizeof line, "%-18s %10.4f %10.5f %9.3f %7.2f  %9zu %9.1f %10s %7s %11s %11s %8.1f\n",
                      label(s).c_str(), s.rdfEnergy, s.rdfPressure, s.rdfPeak, s.rdfPeakHeight, s.samples,
                      s.correlationTime, accepted, slope, driftText, scatterText, s.seconds);
        out << line;
    }

    out << "\nArgon (sigma = 3.405 A, epsilon/k = 119.8 K)\n";
    std::snprintf(line, sizeof line, "%-18s %-17s %-21s %-19s %-19s\n", "run", "T (K)", "U/N (kJ/mol)", "P (MPa)",
                  "C_V (J/mol K)");
    out << line;
    for (const Summary& s : summaries) {
        std::snprintf(line, sizeof line, "%-18s %-17s %-21s %-19s %-19s\n", label(s).c_str(),
                      number(Units::kelvin(s.temperature.value), Units::kelvin(s.temperature.error), 2).c_str(),
                      number(Units::kJPerMol(s.energy.value), Units::kJPerMol(s.energy.error), 4).c_str(),
                      number(Units::megapascal(s.pressure.value), Units::megapascal(s.pressure.error), 2).c_str(),
                      number(s.heatCapacity.value * Units::HEAT_CAPACITY_J_PER_MOL_K,
                             s.heatCapacity.error * Units::HEAT_CAPACITY_J_PER_MOL_K, 1)
                          .c_str());
        out << line;
    }
    if (anyProcess) out << "\n* a process: the state changes during the run, so these are averages along its path\n";
}

void writeSummaries(const std::string& path, const std::vector<Summary>& summaries) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write " + path);
    printSummaries(out, summaries);
}

void writeSummaryTable(const std::string& path, const std::vector<Summary>& summaries) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write " + path);
    out << "name,method,atoms,T_set,rho,process,T,T_err,U,U_err,P,P_err,P_model,P_model_err,Cv,Cv_err,Phi,Phi_err,"
           "U_rdf,P_rdf,tau,acceptance,step_size,E_drift,E_scatter,samples,seconds,dPdT,dPdT_err,"
           "T_kelvin,U_kJ_per_mol,P_MPa,Cv_J_per_mol_K\n";
    char line[900];
    for (const Summary& s : summaries) {
        std::snprintf(line, sizeof line,
                      "%s,%s,%u,%.10g,%.10g,%d,%.10g,%.4g,%.10g,%.4g,%.10g,%.4g,%.10g,%.4g,%.8g,%.4g,%.10g,%.4g,%.10g,%.10g,%.6g,"
                      "%.6g,%.6g,%.5g,%.5g,%zu,%.2f,%.6g,%.4g,%.6f,%.8f,%.5f,%.5f\n",
                      s.config.name.c_str(), s.config.method.c_str(), s.particles, s.config.temperature, s.config.density,
                      s.config.process() ? 1 : 0, s.temperature.value, s.temperature.error, s.energy.value, s.energy.error,
                      s.pressure.value, s.pressure.error, s.pressureModel.value, s.pressureModel.error, s.heatCapacity.value,
                      s.heatCapacity.error, s.potential.value, s.potential.error, s.rdfEnergy, s.rdfPressure, s.correlationTime,
                      s.acceptance, s.stepSize, s.energyDrift, s.energyFluctuation, s.samples, s.seconds, s.thermalPressure.value,
                      s.thermalPressure.error, Units::kelvin(s.temperature.value), Units::kJPerMol(s.energy.value),
                      Units::megapascal(s.pressure.value), s.heatCapacity.value * Units::HEAT_CAPACITY_J_PER_MOL_K);
        out << line;
    }
}

void writeConfiguration(const std::string& path, const Snapshot& snapshot) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write " + path);
    char line[300];
    const double L = snapshot.boxLength;
    std::snprintf(line, sizeof line,
                  "%zu\nLattice=\"%.10f 0 0 0 %.10f 0 0 0 %.10f\" Properties=species:S:1:pos:R:3:vel:R:3 pbc=\"T T T\" step=%lu "
                  "units=Lennard-Jones\n",
                  snapshot.positions.size(), L, L, L, snapshot.step);
    out << line;
    const bool moving = snapshot.velocities.size() == snapshot.positions.size();
    for (size_t i = 0; i < snapshot.positions.size(); ++i) {
        const System::Vector& r = snapshot.positions[i];
        const System::Vector v = moving ? snapshot.velocities[i] : System::Vector(0, 0, 0);
        std::snprintf(line, sizeof line, "Ar %.8f %.8f %.8f %.8f %.8f %.8f\n", r[0], r[1], r[2], v[0], v[1], v[2]);
        out << line;
    }
}

void writeSamples(const std::string& path, const std::vector<Sample>& samples, unsigned int particles, const std::string& about) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write " + path);
    const double n = particles;
    out << "# " << (about.empty() ? "time series" : about) << "\n"
        << "# Lennard-Jones units, energies per atom. Average only the rows with production = 1. The columns are in README.txt\n"
        << "step,time,production,T,K,Phi_model,E_model,U,P_model,P,acceptance,step_size,density,T_set,Q6,within_rc\n";
    char line[400];
    for (const Sample& s : samples) {
        std::snprintf(line, sizeof line, "%lu,%.6f,%d,%.8f,%.8f,%.8f,%.10f,%.8f,%.8f,%.8f,%.4f,%.6g,%.6f,%.6f,%.5f,%.3f\n", s.step, s.time,
                      s.production ? 1 : 0, s.temperature, s.kinetic / n, s.potential / n, (s.kinetic + s.potential) / n,
                      1.5 * s.temperature + (s.potential + s.energyCorrection) / n, s.pressure,
                      s.pressure + s.pressureCorrection,
                      s.acceptance, s.stepSize, s.density, s.wanted, s.order, s.neighbours);
        out << line;
    }
}

void writeRadialDistribution(const std::string& path, const RadialDistribution& rdf) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write " + path);
    out << "# g(r) from " << rdf.configurations() << " configurations; r in sigma, out to half the box\nr,g\n";
    char line[80];
    for (unsigned int bin = 0; bin < rdf.bins(); ++bin) {
        std::snprintf(line, sizeof line, "%.5f,%.6f\n", rdf.r(bin), rdf.g(bin));
        out << line;
    }
}

void writeAutocorrelation(const std::string& path, const std::vector<Sample>& samples, unsigned int maxLag) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write " + path);
    std::vector<double> potential;
    unsigned long first = 0, second = 0;
    for (const Sample& s : samples) {
        if (!s.production) continue;
        if (potential.size() == 0) first = s.step;
        if (potential.size() == 1) second = s.step;
        potential.push_back(s.potential);
    }
    unsigned long spacing = potential.size() > 1 ? second - first : 1;
    out << "# autocorrelation of the potential energy in production; lag in steps (MD) or sweeps (MC)\nlag,C\n";
    std::vector<double> c = Statistics::autocorrelation(potential, maxLag);
    char line[80];
    for (size_t k = 0; k < c.size(); ++k) {
        std::snprintf(line, sizeof line, "%lu,%.6f\n", k * spacing, c[k]);
        out << line;
    }
}

void writeGuide(const std::string& path) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write " + path);
    out << R"(Results of argon simulations

All numbers are in Lennard-Jones units. For argon, sigma = 3.405 A, epsilon/k_B = 119.8 K,
t0 = sigma sqrt(m/epsilon) = 2.15 ps and epsilon/sigma^3 = 41.9 MPa. Energies are per atom.
The simulated potential is Lennard-Jones cut at 2.5 sigma and shifted to 0 there (the Model package).
Values called "model" are for that potential. The others undo the shift pair by pair and add
the standard tail corrections (g(r) = 1 beyond the cutoff), which estimates the full Lennard-Jones
system; compare those with experiments and tables. The phase diagram drawn in the program is
that of full Lennard-Jones. The cut system has a slightly lower critical point, and close to it
the tail corrections are only approximate.

In this folder
  summary.csv    one line per run: averages over production, each with its error (_err)
  summary.txt    the same table to read, with kelvin, kJ/mol and MPa as well
  runs.cfg       all the runs; "argonbatch runs.cfg" runs them again
  one folder per run:
    run.cfg              this run alone, to repeat it
    series.csv           the observables every few steps
    rdf.csv              the pair correlation function g(r)
    autocorrelation.csv  of the potential energy in production
    final.xyz            the atoms at the end, positions and velocities (extended XYZ: OVITO, VMD, ASE)
    frames.bin           the recorded film of a process; "argondata FOLDER --xyz film.xyz" makes an
                         XYZ film of it, "animate FOLDER/frames.bin film.gif" a GIF

series.csv
  step         MD steps or MC sweeps
  time         MD: time in t0.  MC: the number of sweeps
  production   0 in the warm-up, 1 in production; average only the rows with 1
  T            temperature. MD: from the kinetic energy.  MC: the temperature set
  K            kinetic energy
  Phi_model    potential energy of the model (cut and shifted at 2.5 sigma, no tail)
  E_model      K + Phi_model; in MD without a heat bath it stays nearly constant
  U            internal energy of full Lennard-Jones: 3/2 T + Phi_model + shift + tail
  P_model      pressure of the model
  P            pressure of full Lennard-Jones (with the tail)
  acceptance   MC: accepted fraction of moves; -1 for MD
  step_size    MD: the time step.  MC: the largest displacement
  density      rho* = N sigma^3 / V at that moment (changes at constant pressure)
  T_set        the temperature asked for at that moment (changes in a process)
  Q6           Steinhardt bond order over bonds shorter than 1.4 sigma, divided by that of a
               perfect fcc crystal: 1 for fcc, near 0 for a fluid
  within_rc    mean number of atoms within the 2.5 sigma cutoff of an atom (not the coordination)

rdf.csv: r (sigma) and g(r). autocorrelation.csv: lag (steps or sweeps) and C, normalised to C(0) = 1.

summary.csv
  name, method, atoms        the run
  T_set, rho                 the state asked for; process = 1 if it moved during production
  T                          mean temperature (MC: the one set, error 0)
  U, P, Phi                  full Lennard-Jones: internal energy, pressure, potential energy
  P_model                    pressure of the model
  Cv                         heat capacity C_V/(N k_B), from fluctuations
  U_rdf, P_rdf               U and P from g(r), a check on the direct averages
  tau                        correlation time of the potential energy, in steps or sweeps
  acceptance, step_size      as in series.csv
  E_drift, E_scatter         MD at constant energy: change and scatter of E_model over production
  samples, seconds           production samples behind the averages, and the time the run took
  dPdT                       MC: (dP/dT) at constant volume, from fluctuations
  T_kelvin, U_kJ_per_mol, P_MPa, Cv_J_per_mol_K   the same in units for argon
The errors come from block averages, so they allow for correlated samples.
Runs with process = 1 average over a path, not one state.

Reading the files
  Python:  import pandas as pd
           s = pd.read_csv("liquid-md/series.csv", comment="#")
           s[s.production == 1]["T"].mean()
  gnuplot: set datafile separator ","
           plot "liquid-md/series.csv" using "time":"T" with lines
  Excel, Numbers, LibreOffice: open the .csv files directly.
)";
}

std::vector<Summary> writeResults(const std::string& folder, const std::vector<const Run*>& runs) {
    namespace fs = std::filesystem;
    fs::create_directories(folder);
    std::vector<Summary> summaries;
    std::vector<RunConfig> configs;
    for (const Run* run : runs) {
        configs.push_back(run->config());
        if (run->state() == Run::State::FAILED) continue;
        std::vector<Sample> samples = run->samples();
        if (samples.empty()) continue;
        fs::path where = fs::path(folder) / run->config().name;
        fs::create_directories(where);
        const RunConfig& c = run->config();
        char about[200];
        std::snprintf(about, sizeof about, "run %s: %s, N = %u, T* = %g, rho* = %g%s", c.name.c_str(), c.method.c_str(), run->particles(),
                      c.temperature, c.density, c.process() ? ", a process (the state moves in production)" : "");
        writeSamples((where / "series.csv").string(), samples, run->particles(), about);
        writeRadialDistribution((where / "rdf.csv").string(), run->radialDistribution());
        writeAutocorrelation((where / "autocorrelation.csv").string(), samples, 2000);
        writeConfigFile((where / "run.cfg").string(), {c});
        writeConfiguration((where / "final.xyz").string(), run->snapshot());
        if (run->frameCount() > 0) writeFrames((where / "frames.bin").string(), run->frames());
        summaries.push_back(summarize(*run));
    }
    writeConfigFile((fs::path(folder) / "runs.cfg").string(), configs);
    writeSummaries((fs::path(folder) / "summary.txt").string(), summaries);
    writeSummaryTable((fs::path(folder) / "summary.csv").string(), summaries);
    writeGuide((fs::path(folder) / "README.txt").string());
    return summaries;
}
