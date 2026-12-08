// The list of runs, and the queue that feeds them to the processor cores
#ifndef RUNMANAGER_H
#define RUNMANAGER_H
#include "Run.h"
#include "RunConfig.h"
#include "SimulationFactory.h"
#include <functional>
#include <memory>
#include <vector>

class RunManager {
public:
    // maxThreads = 0 means one per processor core
    explicit RunManager(SimulationFactory factory = SimulationFactory::standard(), unsigned int maxThreads = 0);

    // Adds a run and returns its index
    size_t add(const RunConfig& config);
    void remove(size_t index);        // stops it first
    void replace(size_t index, const RunConfig& config);   // only a run that has not started
    void restart(size_t index);       // stops it, forgets what it measured and queues it again from the start
    void clear();

    size_t size() const { return _entries.size(); }
    Run& run(size_t index) { return *_entries.at(index).run; }
    const Run& run(size_t index) const { return *_entries.at(index).run; }

    void start(size_t index);         // into the queue
    void startAll();
    void pauseAll();
    void resumeAll();
    void stopAll();                   // also empties the queue

    bool queued(size_t index) const { return _entries.at(index).queued; }
    unsigned int active() const;      // runs that hold a thread (running or paused)
    bool busy() const;                // something is queued or active

    unsigned int maxThreads() const { return _maxThreads; }
    void setMaxThreads(unsigned int n);

    // Starts queued runs while threads are free
    void update();

    // update() every few hundred milliseconds until nothing is queued or active
    void waitAll(const std::function<void()>& tick = {}, int milliseconds = 200);

    const SimulationFactory& factory() const { return _factory; }

private:
    struct Entry {
        std::unique_ptr<Run> run;
        bool queued = false;
    };

    SimulationFactory _factory;
    unsigned int _maxThreads;
    std::vector<Entry> _entries;
};

#endif
