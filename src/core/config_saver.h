#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <span>
#include <string_view>

#include "core/config.h"

namespace glanceview {

// Saves settings in the background, so that a key press never waits for the disk (decision-5).
// It has its own thread, because the decode worker may be busy for seconds. The thread exists only
// while there is something to save. Call all functions on the same thread.
class ConfigSaver {
public:
    // Called on the background thread, never twice at the same time.
    using Write = std::function<void(std::span<const ConfigChange>)>;

    explicit ConfigSaver(Write write,
                         std::chrono::milliseconds longestWait = std::chrono::seconds(2));
    // Waits until everything is saved, but not longer than the longest wait.
    ~ConfigSaver();
    ConfigSaver(const ConfigSaver&) = delete;
    ConfigSaver& operator=(const ConfigSaver&) = delete;

    // Returns at once. While a write is running, only the last value of every key is kept.
    void save(std::string_view key, bool value);

private:
    struct State;
    static void run(State& state);

    std::shared_ptr<State> state_;
    std::chrono::milliseconds longestWait_;
};

}  // namespace glanceview
