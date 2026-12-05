#include "MolecularDynamics.h"
#include "MD/MolecularDynamo.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

MolecularDynamics::MolecularDynamics(System& system, double timeStep, double temperature, unsigned int rescaleEvery)
    : _system(system), _dt(timeStep), _target(temperature), _wait(rescaleEvery) {
    if (!(timeStep > 0)) throw std::invalid_argument("MolecularDynamics: the time step must be positive");
    if (!(temperature > 0)) throw std::invalid_argument("MolecularDynamics: the temperature must be positive");
    if (rescaleEvery == 0) throw std::invalid_argument("MolecularDynamics: rescaleEvery must be at least 1");
    connect();
}

MolecularDynamics::~MolecularDynamics() = default;

// a new dynamo for a new Model (after setDensity) or a new bath
void MolecularDynamics::connect() {
    _dynamo = std::make_unique<MolecularDynamo>(_system.model(), _target, int(_seed + 1000003u * _connections++));
    if (_bath > 0) {
        _dynamo->setThermostat(MolecularDynamo::Langevin);
        _dynamo->setRelaxationTime(1.0 / _bath);
    } else {
        _dynamo->setThermostat(MolecularDynamo::None);
    }
    _generation = _system.generation();
    _system.touch();
}

void MolecularDynamics::step() {
    if (_system.generation() != _generation) connect();
    if (!_dynamo->step(_dt)) throw std::runtime_error("MolecularDynamics: the MD step failed");
    _system.touch();
    if (!std::isfinite(_system.potentialEnergy())) throw std::runtime_error("MolecularDynamics: the potential energy is not finite");
    _time += _dt;
}

void MolecularDynamics::setBath(double friction, unsigned int seed) {
    if (friction < 0) throw std::invalid_argument("MolecularDynamics: the friction cannot be negative");
    _bath = friction;
    _seed = seed;
    connect();
}

void MolecularDynamics::advance(Phase phase) {
    step();
    if (phase != Phase::WARMUP || _bath > 0) return;   // the bath sets the temperature by itself

    ++_count;
    if (_count > _wait / 4) {   // the first quarter is for settling after the last rescaling
        double k = _system.kineticEnergy();
        _sumK += k;
        _sumK2 += k * k;
        ++_used;
    }
    if (_count < _wait) return;

    // A rescaling of K settles to only (3N/2) / C_V of itself, so it is made larger by
    // C_V / (3N/2), with C_V from <dK^2> / <K>^2 = (2 / f) (1 - f / (2 C_V)), f = 3N - 3.
    const double f = 3.0 * _system.size() - 3.0;
    double mean = _sumK / _used, variance = _sumK2 / _used - mean * mean;
    double average = 2.0 * mean / f;
    double x = std::clamp(0.5 * f * variance / (mean * mean), 0.0, 0.5);
    double factor = 1.0 + (_target / average - 1.0) / (1.0 - x);
    _system.rescale(_system.temperature() * std::max(factor, 0.25));

    _sumK = _sumK2 = 0;
    _used = _count = 0;
    _wait *= 2;
}

void MolecularDynamics::setTemperature(double temperature) {
    if (!(temperature > 0)) throw std::invalid_argument("MolecularDynamics: the temperature must be positive");
    _target = temperature;
    if (_bath > 0) {
        _dynamo->setTargetTemperature(temperature);
        return;
    }
    double now = _system.temperature();
    _system.rescale(now + 0.25 * (temperature - now));
}

Sample MolecularDynamics::sample() const {
    Sample s;
    s.time = _time;
    // the bath does not keep the total momentum, so all 3N degrees of freedom count
    s.temperature = _bath > 0 ? 2.0 * _system.kineticEnergy() / (3.0 * _system.size()) : _system.temperature();
    s.kinetic = _system.kineticEnergy();
    s.potential = _system.potentialEnergy();
    s.virial = _system.virial();
    s.pressure = _system.pressure(s.temperature);
    s.energyCorrection = _system.energyCorrection();
    s.pressureCorrection = -2.0 / 3.0 * _system.virialCorrection() / _system.volume();
    s.acceptance = -1;
    s.stepSize = _dt;
    return s;
}
