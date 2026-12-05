#include "MonteCarlo.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

MonteCarlo::MonteCarlo(System& system, double temperature, double displacement, unsigned int seed)
    : _system(system), _temperature(temperature), _displacement(displacement), _seed(seed) {
    if (!(temperature > 0)) throw std::invalid_argument("MonteCarlo: the temperature must be positive");
    if (!(displacement > 0)) throw std::invalid_argument("MonteCarlo: the displacement must be positive");
    _displacement = std::min(_displacement, 0.5 * _system.boxLength());
    _system.computeForces();
    connect();
}

// a new sampler for a new Model (after setDensity) or a new temperature
void MonteCarlo::connect() {
    _sampler = std::make_unique<TeamSampler>(_system.model(), _temperature, _seed + 1000003u * _connections++);
    _generation = _system.generation();
}

bool MonteCarlo::move() {
    if (_system.generation() != _generation) connect();
    const bool accepted = _sampler->move(_displacement);
    _system.touch();
    return accepted;
}

void MonteCarlo::advance(Phase phase) {
    if (_system.generation() != _generation) connect();
    _acceptance = _sampler->sweep(_displacement);
    _system.touch();
    ++_sweeps;

    // Model keeps the energy as a running sum; recompute it now and then
    if (_sweeps % REFRESH == 0) _system.computeForces();
    if (!std::isfinite(_system.potentialEnergy())) throw std::runtime_error("MonteCarlo: the potential energy is not finite");

    if (phase == Phase::WARMUP || _driven) {
        _displacement *= _acceptance > TARGET ? 1.02 : 0.98;
        _displacement = std::clamp(_displacement, 1e-3, 0.5 * _system.boxLength());
    }
}

void MonteCarlo::setTemperature(double temperature) {
    if (!(temperature > 0)) throw std::invalid_argument("MonteCarlo: the temperature must be positive");
    if (temperature == _temperature) return;
    _temperature = temperature;
    _driven = true;
    connect();
}

Sample MonteCarlo::sample() const {
    Sample s;
    s.time = double(_sweeps);
    s.temperature = _temperature;
    s.kinetic = 1.5 * _system.size() * _temperature;
    s.potential = _system.potentialEnergy();
    s.virial = _system.virial();
    s.pressure = _system.pressure(_temperature);
    s.energyCorrection = _system.energyCorrection();
    s.pressureCorrection = -2.0 / 3.0 * _system.virialCorrection() / _system.volume();
    s.acceptance = _acceptance;
    s.stepSize = _displacement;
    return s;
}
