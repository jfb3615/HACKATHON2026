// Everything that defines one run, and the text format it is saved in
#ifndef RUNCONFIG_H
#define RUNCONFIG_H
#include <iosfwd>
#include <string>
#include <vector>

struct RunConfig {
    std::string name = "run";
    std::string method = "MD";          // a method known to the SimulationFactory
    double temperature = 0.751;         // T*
    double density = 0.82;              // rho*
    unsigned int cells = 4;             // FCC cells along each side, N = 4 cells^3
    std::string start = "fcc";          // "fcc" or "random"
    unsigned int seed = 1;

    unsigned long warmup = 20000;       // steps (MD) or sweeps (MC) before measuring
    unsigned long production = 100000;  // steps or sweeps that are measured
    unsigned int sampleEvery = 10;      // steps between samples of the observables
    unsigned int rdfEvery = 100;        // steps between configurations added to g(r)
    double rdfMax = 5.0;                // g(r) out to this distance (reduced to L/2)
    double rdfBin = 0.002;              // bin width of g(r)

    // a process: in production the state moves in a line to these (0: stays)
    double endTemperature = 0;
    double endDensity = 0;
    double ramp = 1.0;                  // share of production over which it moves; the rest is spent at the end state
    unsigned int frames = 0;            // moments recorded during production for replay (0: none)
    double pace = 0;                    // steps per second, for watching; 0: as fast as it goes
    bool endless = false;               // no last step

    // Constant pressure: the box follows the pressure of the moment until its mean is the one asked
    // for (a weak coupling: Berendsen et al., J. Chem. Phys. 81, 3684 (1984))
    bool barostat = false;
    double pressure = 0;                // P*, used if barostat is set

    // The atoms to start from: a final.xyz of an earlier run with as many atoms
    std::string startFile;

    std::string thermostat = "rescale"; // MD: "rescale" (ACP 18.3.2; production at constant energy) or "langevin" (MolecularDynamo's heat bath)
    double friction = 1.0;              // MD with the heat bath: friction gamma in 1/t0 (relaxation time 1/gamma)
    double timeStep = 0.004;            // MD: time step in t0
    unsigned int rescaleEvery = 200;    // MD: steps before the first velocity rescaling (see MolecularDynamics.h)
    double displacement = 0.1;          // MC: first guess of the largest displacement

    unsigned int particles() const { return 4 * cells * cells * cells; }
    unsigned long steps() const { return warmup + production; }

    // Is the temperature held all through, and not only set in the warm-up?
    bool canonical() const { return method != "MD" || thermostat == "langevin"; }

    // Does the state change on the way?
    bool process() const { return endTemperature > 0 || endDensity > 0; }
    // The state asked for when the given fraction (0 ... 1) of production is done
    double temperatureAt(double fraction) const {
        return endTemperature > 0 ? temperature + moved(fraction) * (endTemperature - temperature) : temperature;
    }
    double densityAt(double fraction) const { return endDensity > 0 ? density + moved(fraction) * (endDensity - density) : density; }
    double moved(double fraction) const { return fraction >= ramp ? 1.0 : fraction / ramp; }

    // Throws std::invalid_argument naming the first value that makes no sense
    void validate() const;
};

// One of the three state points
RunConfig preset(const std::string& state, const std::string& method);

// All six: three state points, MD and MC
std::vector<RunConfig> hackathonSet();

// A process that takes the system across a phase boundary
RunConfig process(const std::string& name);
std::vector<std::string> processNames();
std::vector<RunConfig> processSet();

// Reading and writing configuration files
std::vector<RunConfig> readConfig(std::istream& in);
std::vector<RunConfig> readConfigFile(const std::string& path);
void writeConfig(std::ostream& out, const std::vector<RunConfig>& runs);
void writeConfigFile(const std::string& path, const std::vector<RunConfig>& runs);

#endif
