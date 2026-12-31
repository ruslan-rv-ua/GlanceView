#include <windows.h>

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "core/config_saver.h"
#include "test_runner.h"

using namespace glanceview;
using namespace std::chrono_literals;

namespace {

// Far longer than any step takes: a wait that reaches this limit means that a thread is stuck.
constexpr auto kLongestWait = 20s;

// Stands for the settings file. A closed disk stops every write until it is opened.
class Disk {
public:
    void write(std::span<const ConfigChange> changes) {
        std::unique_lock lock(mutex_);
        ++started_;
        thread_ = GetCurrentThreadId();
        changed_.notify_all();
        changed_.wait_for(lock, kLongestWait, [this] { return isOpen_; });
        std::string text;
        for (const ConfigChange& change : changes) {
            text += change.key + "=" + change.value + " ";
        }
        written_.push_back(text);
    }

    void open() {
        const std::lock_guard lock(mutex_);
        isOpen_ = true;
        changed_.notify_all();
    }
    // Returns false when this many writes have not started.
    bool waitForStart(int count) {
        std::unique_lock lock(mutex_);
        return changed_.wait_for(lock, kLongestWait, [&] { return started_ >= count; });
    }
    std::vector<std::string> written() {
        const std::lock_guard lock(mutex_);
        return written_;
    }
    DWORD thread() {
        const std::lock_guard lock(mutex_);
        return thread_;
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    bool isOpen_ = false;
    int started_ = 0;
    DWORD thread_ = 0;
    std::vector<std::string> written_;
};

// The thread may live longer than the test, so it shares the disk.
ConfigSaver::Write writeTo(const std::shared_ptr<Disk>& disk) {
    return [disk](std::span<const ConfigChange> changes) { disk->write(changes); };
}

using Texts = std::vector<std::string>;

}  // namespace

TEST_CASE(config_saver_writes_on_another_thread_without_waiting) {
    const auto disk = std::make_shared<Disk>();
    {
        ConfigSaver saver(writeTo(disk), kLongestWait);
        saver.save(kShowHudKey, false);
        saver.save(kFullscreenKey, true);
        CHECK(disk->written().empty());  // the disk is still closed, and we are here already
        disk->open();
    }
    CHECK(disk->thread() != 0 && disk->thread() != GetCurrentThreadId());
    std::string all;
    for (const std::string& text : disk->written()) {
        all += text;
    }
    CHECK(all == "ShowHud=0 Fullscreen=1 ");
}

TEST_CASE(config_saver_writes_only_the_last_of_quick_changes) {
    const auto disk = std::make_shared<Disk>();
    {
        ConfigSaver saver(writeTo(disk), kLongestWait);
        saver.save(kShowHudKey, false);
        CHECK(disk->waitForStart(1));
        saver.save(kShowHudKey, true);
        saver.save(kFullscreenKey, false);
        saver.save(kShowHudKey, false);
        saver.save(kShowHudKey, true);
        disk->open();
    }
    CHECK(disk->written() == (Texts{"ShowHud=0 ", "ShowHud=1 Fullscreen=0 "}));
}

TEST_CASE(config_saver_can_write_again_later) {
    const auto disk = std::make_shared<Disk>();
    disk->open();
    {
        ConfigSaver saver(writeTo(disk), kLongestWait);
        for (int count = 1; count <= 3; ++count) {
            saver.save(kShowHudKey, count % 2 == 0);
            CHECK(disk->waitForStart(count));
        }
    }
    CHECK(disk->written() == (Texts{"ShowHud=0 ", "ShowHud=1 ", "ShowHud=0 "}));
}

TEST_CASE(config_saver_ends_at_once_when_nothing_is_being_saved) {
    const auto start = std::chrono::steady_clock::now();
    { const ConfigSaver saver(writeTo(std::make_shared<Disk>()), kLongestWait); }
    CHECK(std::chrono::steady_clock::now() - start < kLongestWait / 2);
}

// A disk that does not answer must not keep the program running.
TEST_CASE(config_saver_gives_up_at_the_end_after_the_longest_wait) {
    const auto disk = std::make_shared<Disk>();
    const auto start = std::chrono::steady_clock::now();
    {
        ConfigSaver saver(writeTo(disk), 50ms);
        saver.save(kShowHudKey, false);
    }
    const auto duration = std::chrono::steady_clock::now() - start;
    CHECK(duration >= 50ms && duration < kLongestWait / 2);
    CHECK(disk->written().empty());
    disk->open();
}

TEST_CASE(config_saver_survives_an_exception_of_a_write) {
    const auto disk = std::make_shared<Disk>();
    disk->open();
    {
        ConfigSaver saver(
            [disk](std::span<const ConfigChange> changes) {
                disk->write(changes);
                throw std::runtime_error("no memory");
            },
            kLongestWait);
        saver.save(kShowHudKey, false);
        CHECK(disk->waitForStart(1));
        saver.save(kFullscreenKey, false);
        CHECK(disk->waitForStart(2));
    }
    CHECK(disk->written().size() == 2);
}
