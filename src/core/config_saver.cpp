#include "core/config_saver.h"

#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

namespace glanceview {

// Shared by the object and its thread, because the thread may live longer.
struct ConfigSaver::State {
    Write write;

    std::mutex mutex;  // guards everything below
    std::condition_variable finished;
    std::vector<ConfigChange> waiting;  // at most one for every key
    bool isRunning = false;             // there is a thread, and it will look at waiting again
};

ConfigSaver::ConfigSaver(Write write, std::chrono::milliseconds longestWait)
    : state_(std::make_shared<State>()), longestWait_(longestWait) {
    state_->write = std::move(write);
}

ConfigSaver::~ConfigSaver() {
    std::unique_lock lock(state_->mutex);
    state_->finished.wait_for(lock, longestWait_, [this] { return !state_->isRunning; });
}

void ConfigSaver::save(std::string_view key, bool value) {
    ConfigChange change{std::string(key), value ? "1" : "0"};
    const std::lock_guard lock(state_->mutex);
    const auto same = std::ranges::find(state_->waiting, change.key, &ConfigChange::key);
    if (same != state_->waiting.end()) {
        *same = std::move(change);
    } else {
        state_->waiting.push_back(std::move(change));
    }
    if (state_->isRunning) {
        return;
    }
    try {
        // Detached: a disk that does not answer cannot be interrupted.
        std::thread([state = state_] { run(*state); }).detach();
        state_->isRunning = true;
    } catch (const std::system_error&) {
        // No thread could be started. The change stays and is saved together with the next one.
    }
}

// Runs on the background thread.
void ConfigSaver::run(State& state) {
    std::unique_lock lock(state.mutex);
    while (!state.waiting.empty()) {
        const std::vector<ConfigChange> changes = std::exchange(state.waiting, {});
        lock.unlock();
        try {
            state.write(changes);
        } catch (...) {
            // No exception may leave a thread function (decision-7). The change is not saved.
        }
        lock.lock();
    }
    state.isRunning = false;
    state.finished.notify_all();
}

}  // namespace glanceview
