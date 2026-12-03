// Makes the Simulation that a configuration asks for
#ifndef SIMULATIONFACTORY_H
#define SIMULATIONFACTORY_H
#include "RunConfig.h"
#include "Simulation.h"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

class System;

class SimulationFactory {
public:
    using Creator = std::function<std::unique_ptr<Simulation>(System&, const RunConfig&)>;

    // An empty factory
    SimulationFactory() = default;

    // A factory that knows molecular dynamics ("MD") and Monte Carlo ("MC")
    static SimulationFactory standard();

    void add(const std::string& method, Creator creator);
    bool knows(const std::string& method) const;
    std::vector<std::string> methods() const;

    // Throws std::invalid_argument if the method is not known
    std::unique_ptr<Simulation> create(System& system, const RunConfig& config) const;

private:
    std::map<std::string, Creator> _creators;
};

#endif
