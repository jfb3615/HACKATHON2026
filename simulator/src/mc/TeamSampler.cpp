#include "TeamSampler.h"
#include "Metropolis.h"

TeamSampler::TeamSampler(Model& model, double temperature) : _metropolis(std::make_unique<Metropolis>(model, temperature)) {}

TeamSampler::~TeamSampler() = default;

double TeamSampler::sweep(double delta) {
    return _metropolis->sweep(delta).acceptance;
}

bool TeamSampler::move(double delta) {
    return _metropolis->move(delta);
}
