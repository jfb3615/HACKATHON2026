// Runs MC and the fake through the Simulation interface, the way a run will.
// No window and no threads yet.
#include "simulator/FakeSimulation.h"
#include "simulator/MonteCarloRun.h"
#include "Model/Model.h"
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

// keeps the potential energy of every record it's shown
class EnergyLog : public Observer {
public:
    void observe(const Model&, const Record& r) override { values.push_back(r.potential); }
    std::vector<double> values;
};

// the loop of a run, for any Simulation
static void run(Simulation& sim, Observer& observer, unsigned long warmup, unsigned long production, unsigned long every) {
    for (unsigned long step = 1; step <= warmup + production; ++step) {
        const bool producing = step > warmup;
        sim.advance(producing ? Phase::PRODUCTION : Phase::WARMUP);
        if (producing && step % every == 0) {
            Record r = sim.record();
            r.step = step;
            r.production = true;
            observer.observe(sim.model(), r);
        }
    }
}

int main() {
    int failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++failed;
    };

    {   // the fake
        Model model(size_t(32), 0.5, 1.0, 1);
        FakeSimulation fake(model);
        EnergyLog log;
        run(fake, log, 100, 1000, 10);
        check(fake.calls() == 1100, "fake: one advance() per step");
        check(fake.warmupCalls() == 100, "fake: WARMUP only during warm-up");
        check(log.values.size() == 100, "fake: observed every 10 production steps");

        FakeSimulation failing(model, 50);
        bool caught = false;
        try { run(failing, log, 100, 100, 10); } catch (const std::runtime_error&) { caught = true; }
        check(caught, "fake: a failure reaches the run as an exception");
    }

    {   // MC in a liquid-like state
        Model model(size_t(108), 0.8, 1.0, 7);
        MonteCarloRun mc(model, 1.0, 0.1);
        EnergyLog log;
        run(mc, log, 2000, 2000, 10);
        const Record r = mc.record();
        std::printf("  MC: delta %.3f, acceptance %.2f, U/N %.3f, P %.3f\n", mc.delta(), r.acceptance,
                    r.potential / 108.0, r.pressure);
        check(r.acceptance > 0.3 && r.acceptance < 0.7, "MC: acceptance between 30 and 70 % after warm-up");
        check(log.values.size() == 200, "MC: observed every 10 production sweeps");
        check(r.temperature == 1.0 && r.kinetic == 1.5 * 108, "MC: temperature and kinetic energy of the chain");
    }

    std::printf("testInterfaces: %d failed\n", failed);
    return failed ? 1 : 0;
}
