#include "RunManager.h"
#include <stdexcept>
#include <algorithm>
#include <chrono>
#include <thread>

RunManager::RunManager(SimulationFactory factory, unsigned int maxThreads) : _factory(std::move(factory)) {
    setMaxThreads(maxThreads);
}

void RunManager::setMaxThreads(unsigned int n) {
    if (n == 0) n = std::max(1u, std::thread::hardware_concurrency());
    _maxThreads = n;
}

size_t RunManager::add(const RunConfig& config) {
    RunConfig named = config;
    auto taken = [this](const std::string& name) {
        return std::any_of(_entries.begin(), _entries.end(),
                           [&name](const Entry& e) { return e.run->config().name == name; });
    };
    for (int k = 2; taken(named.name); ++k) named.name = config.name + "-" + std::to_string(k);

    Entry entry;
    entry.run = std::make_unique<Run>(named, _factory);
    _entries.push_back(std::move(entry));
    return _entries.size() - 1;
}

void RunManager::remove(size_t index) {
    _entries.at(index).run->stop();
    _entries.erase(_entries.begin() + index);   // the destructor of Run waits for the thread
}

void RunManager::replace(size_t index, const RunConfig& config) {
    Entry& entry = _entries.at(index);
    if (entry.run->state() != Run::State::READY || entry.queued)
        throw std::logic_error("RunManager: only a run that has not started can be changed");
    RunConfig named = config;
    auto taken = [&](const std::string& name) {
        for (size_t i = 0; i < _entries.size(); ++i)
            if (i != index && _entries[i].run->config().name == name) return true;
        return false;
    };
    for (int k = 2; taken(named.name); ++k) named.name = config.name + "-" + std::to_string(k);
    entry.run = std::make_unique<Run>(named, _factory);   // if the settings are wrong this throws and the old run stays
}

void RunManager::restart(size_t index) {
    Entry& entry = _entries.at(index);
    const RunConfig config = entry.run->config();
    entry.queued = false;
    entry.run->stop();
    entry.run = std::make_unique<Run>(config, _factory);   // the old one waits for its thread
    start(index);
}

void RunManager::clear() {
    stopAll();
    _entries.clear();
}

void RunManager::start(size_t index) {
    Entry& entry = _entries.at(index);
    if (entry.run->state() == Run::State::READY) entry.queued = true;
    update();
}

void RunManager::startAll() {
    for (Entry& entry : _entries)
        if (entry.run->state() == Run::State::READY) entry.queued = true;
    update();
}

void RunManager::pauseAll() {
    for (Entry& entry : _entries) entry.run->pause();
}

void RunManager::resumeAll() {
    for (Entry& entry : _entries) entry.run->resume();
}

void RunManager::stopAll() {
    for (Entry& entry : _entries) {
        entry.queued = false;
        entry.run->stop();
    }
}

unsigned int RunManager::active() const {
    unsigned int count = 0;
    for (const Entry& entry : _entries) {
        Run::State s = entry.run->state();
        if (s == Run::State::RUNNING || s == Run::State::PAUSED) ++count;
    }
    return count;
}

bool RunManager::busy() const {
    if (active() > 0) return true;
    return std::any_of(_entries.begin(), _entries.end(), [](const Entry& e) { return e.queued; });
}

void RunManager::update() {
    unsigned int going = active();
    for (Entry& entry : _entries) {
        if (going >= _maxThreads) break;
        if (!entry.queued) continue;
        entry.queued = false;
        entry.run->start();
        ++going;
    }
}

void RunManager::waitAll(const std::function<void()>& tick, int milliseconds) {
    while (busy()) {
        update();
        if (tick) tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
    }
    for (Entry& entry : _entries) entry.run->wait();
    if (tick) tick();
}
