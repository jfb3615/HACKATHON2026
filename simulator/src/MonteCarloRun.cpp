#include "simulator/MonteCarloRun.h"
#include "Model/Model.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

MonteCarloRun::MonteCarloRun(Model& model, double temperature, double delta)
    : _model(model), _sampler(model, temperature), _temperature(temperature), _delta(delta) {
    if (!(delta > 0)) throw std::invalid_argument("MonteCarloRun: the trial step must be positive");
}

void MonteCarloRun::advance(Phase phase) {
    const Sample s = _sampler.sweep(_delta);
    _acceptance = s.acceptance;
    ++_sweeps;
    if (!std::isfinite(s.U)) throw std::runtime_error("MonteCarloRun: the potential energy is not finite");

    if (phase == Phase::WARMUP) {
        _delta *= _acceptance > 0.5 ? 1.02 : 0.98;
        _delta = std::clamp(_delta, 1e-3, 0.5 * _model.getL());
    }
}

Record MonteCarloRun::record() const {
    const double n = double(_model.getN());
    const double volume = std::pow(_model.getL(), 3);
    Record r;
    r.time = double(_sweeps);
    r.temperature = _temperature;
    r.kinetic = 1.5 * n * _temperature;
    r.potential = _model.potentialEnergy();
    r.virial = _model.virial();
    r.pressure = n * _temperature / volume + r.virial / (3.0 * volume);
    r.acceptance = _acceptance;
    r.stepSize = _delta;
    return r;
}
