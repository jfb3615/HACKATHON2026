// No physics, it only counts how often it's called.  Lets me test the
// threads, the queue, pause and stop, the files and the window before MD
// exists, without waiting for real runs.
#ifndef SIMULATOR_FAKESIMULATION_H
#define SIMULATOR_FAKESIMULATION_H

#include "simulator/Simulation.h"
#include <stdexcept>

class FakeSimulation : public Simulation {
public:
    // with failAt > 0, advance() throws on that call, to test failed runs
    explicit FakeSimulation(const Model& model, unsigned long failAt = 0) : _model(model), _failAt(failAt) {}

    std::string method() const override { return "FAKE"; }

    void advance(Phase phase) override {
        ++_calls;
        if (phase == Phase::WARMUP) ++_warmupCalls;
        if (_failAt && _calls == _failAt) throw std::runtime_error("FakeSimulation: failing on purpose");
    }

    Record record() const override {
        Record r;
        r.time = double(_calls);
        r.potential = -double(_calls);   // just so the plots move
        return r;
    }

    const Model& model() const override { return _model; }

    unsigned long calls() const { return _calls; }
    unsigned long warmupCalls() const { return _warmupCalls; }

private:
    const Model& _model;
    unsigned long _failAt;
    unsigned long _calls = 0;
    unsigned long _warmupCalls = 0;
};

#endif
