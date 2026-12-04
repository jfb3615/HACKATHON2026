#include "MolecularDynamics.h"
#include <stdexcept>

MolecularDynamics::MolecularDynamics(System& system, double timeStep, double temperature, unsigned int)
    : _system(system), _dt(timeStep), _target(temperature) {}

void MolecularDynamics::step() {
    throw std::runtime_error("MD is not in yet (waiting for MolecularDynamo::step in the MD package)");
}

void MolecularDynamics::advance(Phase) {
    step();
}

void MolecularDynamics::setTemperature(double temperature) {
    _target = temperature;
}

void MolecularDynamics::setBath(double collisions, unsigned int) {
    _bath = collisions;
}

Sample MolecularDynamics::sample() const {
    Sample s;
    s.time = _time;
    s.temperature = _system.temperature();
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
