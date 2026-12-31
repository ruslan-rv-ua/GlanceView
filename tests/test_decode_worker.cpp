#include <windows.h>
#include <psapi.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "core/decode_worker.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

// Far longer than any step takes: a wait that reaches this limit means that a thread is stuck.
constexpr auto kLongestWait = std::chrono::seconds(20);

constexpr DecodeOptions kOptions{.fitInto = {1920, 1080}, .sideLimit = 16384};

// Passes values from one thread to another.
template <typename Value>
class Channel {
public:
    void send(Value value) {
        const std::lock_guard lock(mutex_);
        values_.push_back(std::move(value));
        changed_.notify_one();
    }

    // Nothing after the longest wait, or when the channel is closed and empty.
    std::optional<Value> receive() {
        std::unique_lock lock(mutex_);
        changed_.wait_for(lock, kLongestWait, [this] { return closed_ || !values_.empty(); });
        if (values_.empty()) {
            return std::nullopt;
        }
        std::optional<Value> value(std::move(values_.front()));
        values_.pop_front();
        return value;
    }

    void close() {
        const std::lock_guard lock(mutex_);
        closed_ = true;
        changed_.notify_one();
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<Value> values_;
    bool closed_ = false;
};

// Calls the function when the last copy of the returned pointer is destroyed.
std::shared_ptr<void> atEnd(std::function<void()> function) {
    return {nullptr, [function = std::move(function)](void*) { function(); }};
}

const wchar_t* name(ErrorKind kind) {
    switch (kind) {
        case ErrorKind::NotFound:
            return L"not found";
        case ErrorKind::AccessDenied:
            return L"access denied";
        case ErrorKind::Unsupported:
            return L"unsupported";
        case ErrorKind::Corrupt:
            return L"corrupt";
        case ErrorKind::OutOfMemory:
            return L"out of memory";
        case ErrorKind::Other:
            break;
    }
    return L"other error";
}

std::wstring describe(const DecodedImage& image) {
    std::wstring text = image.stage == DecodeStage::ScreenSize ? L"screen " : L"full ";
    if (const auto* error = std::get_if<DecodeError>(&image.result)) {
        text += name(error->kind);
    } else {
        const ImageSize size = std::get<ImageData>(image.result).size;
        text += std::to_wstring(size.width) + L"x" + std::to_wstring(size.height);
    }
    return image.complete ? text + L", complete" : text;
}

std::wstring describe(const ScannedFolder& folder) {
    if (const auto* error = std::get_if<DecodeError>(&folder.result)) {
        return std::wstring(L"folder ") + name(error->kind);
    }
    return L"folder of " + std::to_wstring(std::get<FolderList>(folder.result).size());
}

// Something that happened on the worker thread, and the result if it was one.
struct Event {
    std::wstring text;
    std::unique_ptr<DecodedImage> image;
    std::unique_ptr<ScannedFolder> folder;
};

constexpr wchar_t kWorkerDestroyed[] = L"worker destroyed";
constexpr wchar_t kThreadEnded[] = L"thread ended";

using DecodeAnswer = std::function<DecodeResult(const DecodeOptions&)>;
using ListAnswer = std::function<FolderResult()>;

// Shared by the test and the worker thread.
class Script {
public:
    Channel<Event> events;
    Channel<DecodeAnswer> decodeAnswers;
    Channel<ListAnswer> listAnswers;
    std::atomic<bool> insideCall = false;

    void noteThread() {
        const std::lock_guard lock(mutex_);
        threads_.insert(GetCurrentThreadId());
    }
    std::set<DWORD> threads() {
        const std::lock_guard lock(mutex_);
        return threads_;
    }

private:
    std::mutex mutex_;
    std::set<DWORD> threads_;  // on which the backend and the callbacks ran
};

// Stops the worker inside every decode and scan until the test gives the answer.
class FakeBackend : public WorkerBackend {
public:
    explicit FakeBackend(std::shared_ptr<Script> script) : script_(std::move(script)) {
        script_->noteThread();
    }
    ~FakeBackend() override { script_->noteThread(); }
    FakeBackend(const FakeBackend&) = delete;
    FakeBackend& operator=(const FakeBackend&) = delete;

    DecodeResult decode(const std::wstring& path, const DecodeOptions& options) override {
        const bool full = options.fitInto == ImageSize{};
        const auto answer =
            stopIn(L"decode " + path + (full ? L" in full" : L" to fit"), script_->decodeAnswers);
        return answer ? (*answer)(options) : DecodeError{};
    }

    // In these tests the path of a folder ends with a backslash.
    bool isFolder(const std::wstring& path) override {
        script_->noteThread();
        return path.ends_with(L'\\');
    }

    FolderResult listTarget(const std::wstring& path) override {
        const auto answer = stopIn(L"list " + path, script_->listAnswers);
        return answer ? (*answer)() : DecodeError{};
    }

private:
    template <typename Answer>
    std::optional<Answer> stopIn(std::wstring call, Channel<Answer>& answers) {
        script_->noteThread();
        script_->insideCall = true;
        script_->events.send({std::move(call), {}, {}});
        std::optional<Answer> answer = answers.receive();
        script_->insideCall = false;
        return answer;
    }

    std::shared_ptr<Script> script_;
};

// Answers for FakeBackend. The images have no pixels, because the worker does not look at them.
DecodeAnswer image(std::uint32_t width, std::uint32_t height) {
    return [original = ImageSize{width, height}](const DecodeOptions& options) {
        ImageData data;
        data.originalSize = original;
        data.size = targetSize(original, options);
        return DecodeResult(std::move(data));
    };
}

DecodeAnswer imageError(ErrorKind kind) {
    return [kind](const DecodeOptions&) { return DecodeResult(DecodeError{kind, E_FAIL}); };
}

ListAnswer folder(std::vector<std::wstring> names, std::wstring opened = {}) {
    return [names = std::move(names), opened = std::move(opened)] {
        return FolderResult(FolderList(L"C:\\f", names, opened));
    };
}

ListAnswer folderError(ErrorKind kind) {
    return [kind] { return FolderResult(DecodeError{kind, E_FAIL}); };
}

// A worker whose thread the test follows event by event, so that nothing depends on time.
class WorkerTest {
public:
    // With FakeBackend. The first attempts to create it may fail.
    explicit WorkerTest(int failedStarts = 0) {
        start([script = script_, failedStarts]() mutable -> std::unique_ptr<WorkerBackend> {
            if (failedStarts > 0) {
                --failedStarts;
                throw std::bad_alloc();
            }
            return std::make_unique<FakeBackend>(script);
        });
    }
    // With another backend, whose calls are not reported as events.
    explicit WorkerTest(BackendFactory createBackend) { start(std::move(createBackend)); }

    // Every test ends here: no result may come after the destructor of the worker, and the thread
    // must end as soon as the call in which it is stopped returns.
    ~WorkerTest() { waitForEnd(); }
    WorkerTest(const WorkerTest&) = delete;
    WorkerTest& operator=(const WorkerTest&) = delete;

    DecodeWorker& worker() { return *worker_; }

    // Waits for the next event. After "decode" and "list" the worker is stopped inside the call.
    bool next(const std::wstring& expected) {
        std::optional<Event> event = script_->events.receive();
        if (!event) {
            throw std::runtime_error("the worker is stuck");
        }
        last_ = std::move(*event);
        if (last_.text != expected) {
            std::printf("expected \"%ls\", got \"%ls\"\n", expected.c_str(), last_.text.c_str());
            return false;
        }
        return true;
    }

    bool isInsideCall() const { return script_->insideCall; }
    void finishDecode(DecodeAnswer answer) { script_->decodeAnswers.send(std::move(answer)); }
    void finishList(ListAnswer answer) { script_->listAnswers.send(std::move(answer)); }

    // The result that came with the last event.
    std::unique_ptr<DecodedImage> takeImage() { return std::move(last_.image); }
    std::unique_ptr<ScannedFolder> takeFolder() { return std::move(last_.folder); }
    bool lastIsCurrent() const {
        return (last_.image && worker_->isCurrent(*last_.image)) ||
               (last_.folder && worker_->isCurrent(*last_.folder));
    }

    void destroyWorker() {
        if (worker_) {
            worker_.reset();
            script_->events.send({kWorkerDestroyed, {}, {}});
        }
    }

    void waitForEnd() {
        destroyWorker();
        script_->decodeAnswers.close();
        script_->listAnswers.close();
        bool destroyed = false;
        while (!ended_) {
            const std::optional<Event> event = script_->events.receive();
            if (!event) {
                std::printf("the thread did not end\n");
                CHECK(false);
                break;
            }
            CHECK(!destroyed || (!event->image && !event->folder));
            destroyed = destroyed || event->text == kWorkerDestroyed;
            ended_ = event->text == kThreadEnded;
        }
    }

    std::set<DWORD> threads() const { return script_->threads(); }

private:
    void start(BackendFactory createBackend) {
        // The callbacks are destroyed when neither the worker nor its thread needs them any more.
        const std::shared_ptr<void> end = atEnd([script = script_] {
            script->events.send({kThreadEnded, {}, {}});
        });
        const auto report = [script = script_, end](auto& result, auto Event::*member) {
            script->noteThread();
            Event event;
            event.text = describe(*result);
            event.*member = std::move(result);
            script->events.send(std::move(event));
        };
        worker_ = std::make_unique<DecodeWorker>(
            WorkerCallbacks{
                [report](std::unique_ptr<DecodedImage>& result) { report(result, &Event::image); },
                [report](std::unique_ptr<ScannedFolder>& result) {
                    report(result, &Event::folder);
                }},
            std::move(createBackend));
    }

    std::shared_ptr<Script> script_ = std::make_shared<Script>();
    std::unique_ptr<DecodeWorker> worker_;
    Event last_;
    bool ended_ = false;
};

// An image with memory for its pixels, like a decoded one.
DecodeResult imageWithPixels(ImageSize original, const DecodeOptions& options) {
    ImageData data;
    data.originalSize = original;
    data.size = targetSize(original, options);
    data.pixels =
        std::make_unique_for_overwrite<BYTE[]>(std::size_t{data.stride()} * data.size.height);
    return DecodeResult(std::move(data));
}

std::size_t privateBytes() {
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    CHECK(GetProcessMemoryInfo(GetCurrentProcess(),
                               reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                               sizeof(counters)));
    return counters.PrivateUsage;
}

}  // namespace

// The order of results.

TEST_CASE(worker_delivers_screen_size_and_then_full_resolution) {
    WorkerTest test;
    test.worker().show(L"a.jpg", kOptions);
    CHECK(test.next(L"decode a.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.lastIsCurrent());
    CHECK(test.next(L"decode a.jpg in full"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"full 4000x3000, complete"));
    CHECK(test.lastIsCurrent());
}

TEST_CASE(worker_limits_the_full_resolution) {
    WorkerTest test;
    test.worker().show(L"panorama.jpg", kOptions);
    CHECK(test.next(L"decode panorama.jpg to fit"));
    test.finishDecode(image(40000, 1000));
    CHECK(test.next(L"screen 1920x48"));
    CHECK(test.next(L"decode panorama.jpg in full"));
    test.finishDecode(image(40000, 1000));
    CHECK(test.next(L"full 16384x410, complete"));
}

TEST_CASE(worker_decodes_once_when_the_first_result_is_already_full) {
    WorkerTest test;
    test.worker().show(L"small.png", kOptions);
    CHECK(test.next(L"decode small.png to fit"));
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"screen 800x600, complete"));

    // The limit is below the size of the window.
    test.worker().show(L"large.png", {.fitInto = {1920, 1080}, .sideLimit = 1000});
    CHECK(test.next(L"decode large.png to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1000x750, complete"));

    // A minimized window has no size.
    test.worker().show(L"a.png", {.fitInto = {0, 0}, .sideLimit = 16384});
    CHECK(test.next(L"decode a.png in full"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 4000x3000, complete"));

    test.worker().show(L"next.png", kOptions);
    CHECK(test.next(L"decode next.png to fit"));
}

TEST_CASE(worker_does_not_decode_a_broken_image_again) {
    WorkerTest test;
    test.worker().show(L"broken.jpg", kOptions);
    CHECK(test.next(L"decode broken.jpg to fit"));
    test.finishDecode(imageError(ErrorKind::Corrupt));
    CHECK(test.next(L"screen corrupt, complete"));
    CHECK(test.lastIsCurrent());
    test.worker().show(L"next.jpg", kOptions);
    CHECK(test.next(L"decode next.jpg to fit"));
}

// Files and folders.

TEST_CASE(worker_scans_the_folder_after_the_first_image) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\2.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\2.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.lastIsCurrent());
    CHECK(test.next(L"list C:\\f\\2.jpg"));
    test.finishList(folder({L"1.jpg", L"2.jpg", L"3.jpg"}, L"2.jpg"));
    CHECK(test.next(L"folder of 3"));
    CHECK(test.lastIsCurrent());
    CHECK(std::get<FolderList>(test.takeFolder()->result).currentPath() == L"C:\\f\\2.jpg");
    CHECK(test.next(L"decode C:\\f\\2.jpg in full"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"full 4000x3000, complete"));
}

TEST_CASE(worker_scans_the_folder_of_a_missing_file) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\none.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\none.jpg to fit"));
    test.finishDecode(imageError(ErrorKind::NotFound));
    CHECK(test.next(L"screen not found, complete"));
    CHECK(test.next(L"list C:\\f\\none.jpg"));
    test.finishList(folder({L"1.jpg"}, L"none.jpg"));
    CHECK(test.next(L"folder of 2"));
    test.worker().show(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
}

TEST_CASE(worker_finishes_the_image_when_its_folder_cannot_be_listed) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.next(L"list C:\\f\\1.jpg"));
    test.finishList(folderError(ErrorKind::AccessDenied));
    CHECK(test.next(L"folder access denied"));
    CHECK(test.lastIsCurrent());
    CHECK(test.next(L"decode C:\\f\\1.jpg in full"));
}

TEST_CASE(worker_lists_an_opened_folder_first) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\", kOptions);
    CHECK(test.next(L"list C:\\f\\"));
    test.finishList(folder({L"2.jpg", L"1.jpg"}));
    CHECK(test.next(L"folder of 2"));
    CHECK(test.lastIsCurrent());
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.lastIsCurrent());
    CHECK(test.next(L"decode C:\\f\\1.jpg in full"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"full 4000x3000, complete"));
}

TEST_CASE(worker_decodes_nothing_in_a_folder_without_images) {
    WorkerTest test;
    test.worker().open(L"C:\\empty\\", kOptions);
    CHECK(test.next(L"list C:\\empty\\"));
    test.finishList(folder({}));
    CHECK(test.next(L"folder of 0"));

    test.worker().open(L"C:\\locked\\", kOptions);
    CHECK(test.next(L"list C:\\locked\\"));
    test.finishList(folderError(ErrorKind::AccessDenied));
    CHECK(test.next(L"folder access denied"));

    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
}

// Generations.

TEST_CASE(worker_new_request_replaces_the_waiting_one) {
    WorkerTest test;
    test.worker().show(L"a.jpg", kOptions);
    CHECK(test.next(L"decode a.jpg to fit"));
    test.worker().show(L"b.jpg", kOptions);
    test.worker().show(L"c.jpg", kOptions);
    test.worker().show(L"d.jpg", kOptions);
    CHECK(test.isInsideCall());  // the requests did not wait for the decode
    test.finishDecode(image(4000, 3000));
    // No result of "a", and "b" and "c" are never decoded.
    CHECK(test.next(L"decode d.jpg to fit"));
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"screen 800x600, complete"));
    CHECK(test.lastIsCurrent());
}

TEST_CASE(worker_discards_an_older_full_resolution) {
    WorkerTest test;
    test.worker().show(L"a.jpg", kOptions);
    CHECK(test.next(L"decode a.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.next(L"decode a.jpg in full"));
    test.worker().show(L"b.jpg", kOptions);
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"decode b.jpg to fit"));
}

TEST_CASE(worker_discards_an_older_error) {
    WorkerTest test;
    test.worker().show(L"a.jpg", kOptions);
    CHECK(test.next(L"decode a.jpg to fit"));
    test.worker().show(L"b.jpg", kOptions);
    test.finishDecode(imageError(ErrorKind::Corrupt));
    CHECK(test.next(L"decode b.jpg to fit"));
}

TEST_CASE(worker_recognizes_outdated_results_on_their_way) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\", kOptions);
    CHECK(test.next(L"list C:\\f\\"));
    test.finishList(folder({L"1.jpg"}));
    CHECK(test.next(L"folder of 1"));
    const std::unique_ptr<ScannedFolder> list = test.takeFolder();
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"screen 800x600, complete"));
    const std::unique_ptr<DecodedImage> first = test.takeImage();
    CHECK(test.worker().isCurrent(*list));
    CHECK(test.worker().isCurrent(*first));

    // Another image does not make the list outdated.
    test.worker().show(L"C:\\f\\2.jpg", kOptions);
    CHECK(test.worker().isCurrent(*list));
    CHECK(!test.worker().isCurrent(*first));

    test.worker().open(L"C:\\g\\", kOptions);
    CHECK(!test.worker().isCurrent(*list));
}

TEST_CASE(worker_keeps_the_scan_when_another_image_is_requested) {
    WorkerTest test;
    test.worker().show(L"a.jpg", kOptions);
    CHECK(test.next(L"decode a.jpg to fit"));
    // Before the worker has seen the target.
    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    test.worker().show(L"C:\\f\\2.jpg", kOptions);
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"decode C:\\f\\2.jpg to fit"));
    // Before the scan.
    test.worker().show(L"C:\\f\\3.jpg", kOptions);
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"decode C:\\f\\3.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.next(L"list C:\\f\\1.jpg"));
    // During the scan. The new image goes before the full resolution of the older one.
    test.worker().show(L"C:\\f\\4.jpg", kOptions);
    test.finishList(folder({L"1.jpg", L"2.jpg", L"3.jpg", L"4.jpg"}, L"1.jpg"));
    CHECK(test.next(L"folder of 4"));
    CHECK(test.lastIsCurrent());
    CHECK(test.next(L"decode C:\\f\\4.jpg to fit"));
}

TEST_CASE(worker_new_request_replaces_the_first_image_of_a_folder) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\", kOptions);
    CHECK(test.next(L"list C:\\f\\"));
    test.worker().show(L"C:\\f\\2.jpg", kOptions);
    test.finishList(folder({L"1.jpg", L"2.jpg"}));
    CHECK(test.next(L"folder of 2"));
    CHECK(test.next(L"decode C:\\f\\2.jpg to fit"));
}

TEST_CASE(worker_new_target_replaces_the_scan) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
    test.worker().open(L"C:\\g\\1.jpg", kOptions);
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"decode C:\\g\\1.jpg to fit"));
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"screen 800x600, complete"));
    CHECK(test.next(L"list C:\\g\\1.jpg"));
    // The list of a scan that is already running is dropped.
    test.worker().open(L"C:\\h\\", kOptions);
    CHECK(test.isInsideCall());
    test.finishList(folder({L"1.jpg"}));
    CHECK(test.next(L"list C:\\h\\"));
    // So is the first image of an opened folder.
    test.worker().open(L"C:\\i\\1.jpg", kOptions);
    test.finishList(folder({L"1.jpg"}));
    CHECK(test.next(L"decode C:\\i\\1.jpg to fit"));
}

// Exceptions.

TEST_CASE(worker_turns_a_lack_of_memory_into_an_error) {
    const DecodeAnswer noMemory = [](const DecodeOptions&) -> DecodeResult {
        throw std::bad_alloc();
    };
    WorkerTest test;
    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
    test.finishDecode(noMemory);
    CHECK(test.next(L"screen out of memory, complete"));
    CHECK(test.lastIsCurrent());
    CHECK(std::get<DecodeError>(test.takeImage()->result).code == E_OUTOFMEMORY);
    CHECK(test.next(L"list C:\\f\\1.jpg"));
    test.finishList([]() -> FolderResult { throw std::bad_alloc(); });
    CHECK(test.next(L"folder out of memory"));
    CHECK(test.lastIsCurrent());
    CHECK(std::get<DecodeError>(test.takeFolder()->result).code == E_OUTOFMEMORY);

    test.worker().show(L"2.jpg", kOptions);
    CHECK(test.next(L"decode 2.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.next(L"decode 2.jpg in full"));
    test.finishDecode(noMemory);
    CHECK(test.next(L"full out of memory, complete"));

    test.worker().show(L"3.jpg", kOptions);
    CHECK(test.next(L"decode 3.jpg to fit"));
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"screen 800x600, complete"));
}

TEST_CASE(worker_turns_any_exception_into_an_error) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
    test.finishDecode([](const DecodeOptions&) -> DecodeResult {
        throw std::runtime_error("for the test");
    });
    CHECK(test.next(L"screen other error, complete"));
    CHECK(FAILED(std::get<DecodeError>(test.takeImage()->result).code));
    CHECK(test.next(L"list C:\\f\\1.jpg"));
    test.finishList([]() -> FolderResult { throw 1; });
    CHECK(test.next(L"folder other error"));
    CHECK(FAILED(std::get<DecodeError>(test.takeFolder()->result).code));

    test.worker().show(L"2.jpg", kOptions);
    CHECK(test.next(L"decode 2.jpg to fit"));
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"screen 800x600, complete"));
}

TEST_CASE(worker_reports_a_failed_start_and_tries_again) {
    // Three steps need the backend: "is it a folder", the decode and the scan.
    WorkerTest test(3);
    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"screen out of memory, complete"));
    CHECK(test.next(L"folder out of memory"));
    test.worker().show(L"2.jpg", kOptions);
    CHECK(test.next(L"decode 2.jpg to fit"));
}

// Threads and memory.

TEST_CASE(worker_runs_everything_on_one_thread_of_its_own) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\1.jpg", kOptions);
    CHECK(test.next(L"decode C:\\f\\1.jpg to fit"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"screen 1440x1080"));
    CHECK(test.next(L"list C:\\f\\1.jpg"));
    test.finishList(folder({L"1.jpg"}));
    CHECK(test.next(L"folder of 1"));
    CHECK(test.next(L"decode C:\\f\\1.jpg in full"));
    test.finishDecode(image(4000, 3000));
    CHECK(test.next(L"full 4000x3000, complete"));
    test.waitForEnd();
    // Includes the constructor and the destructor of the backend.
    CHECK(test.threads().size() == 1);
    CHECK(!test.threads().contains(GetCurrentThreadId()));
}

TEST_CASE(worker_can_be_destroyed_during_a_decode) {
    WorkerTest test;
    test.worker().show(L"a.jpg", kOptions);
    CHECK(test.next(L"decode a.jpg to fit"));
    test.worker().show(L"b.jpg", kOptions);
    test.destroyWorker();
    CHECK(test.isInsideCall());  // the destructor did not wait for the decode
    test.finishDecode(image(4000, 3000));
}

TEST_CASE(worker_can_be_destroyed_during_a_scan) {
    WorkerTest test;
    test.worker().open(L"C:\\f\\", kOptions);
    CHECK(test.next(L"list C:\\f\\"));
    test.destroyWorker();
    CHECK(test.isInsideCall());
    test.finishList(folder({L"1.jpg"}));
}

TEST_CASE(worker_can_be_destroyed_while_it_waits) {
    { WorkerTest neverUsed; }
    WorkerTest test;
    test.worker().show(L"a.jpg", kOptions);
    CHECK(test.next(L"decode a.jpg to fit"));
    test.finishDecode(image(800, 600));
    CHECK(test.next(L"screen 800x600, complete"));
}

TEST_CASE(worker_frees_results_that_nobody_takes) {
    // The window leaves them to the worker when PostMessage fails.
    class LargeImages : public WorkerBackend {
        DecodeResult decode(const std::wstring&, const DecodeOptions&) override {
            return imageWithPixels({4096, 4096}, {});
        }
        bool isFolder(const std::wstring&) override { return false; }
        FolderResult listTarget(const std::wstring&) override { return FolderList(); }
    };
    constexpr std::size_t kImageBytes = 64 * 1024 * 1024;

    Channel<bool> offered;
    DecodeWorker worker({[&offered](std::unique_ptr<DecodedImage>&) { offered.send(true); },
                         [](std::unique_ptr<ScannedFolder>&) {}},
                        [] { return std::make_unique<LargeImages>(); });
    const std::size_t before = privateBytes();
    bool answered = true;
    for (int i = 0; answered && i < 100; ++i) {
        worker.show(L"a.jpg", kOptions);
        answered = offered.receive().has_value();
    }
    CHECK(answered);
    CHECK(privateBytes() < before + 3 * kImageBytes);
}

// Many requests without any order between the threads.

namespace {

class QuickBackend : public WorkerBackend {
public:
    DecodeResult decode(const std::wstring&, const DecodeOptions& options) override {
        failSometimes();
        return imageWithPixels({2000, 1000}, options);
    }
    bool isFolder(const std::wstring& path) override { return path.ends_with(L'\\'); }
    FolderResult listTarget(const std::wstring& path) override {
        failSometimes();
        // The number of names tells the observer what was opened.
        return isFolder(path) ? FolderList(L"C:\\f", {L"1.jpg", L"2.jpg"})
                              : FolderList(L"C:\\f", {L"1.jpg"}, L"1.jpg");
    }

private:
    void failSometimes() {
        if (++calls_ % 16 == 0) {
            throw std::bad_alloc();
        }
    }

    unsigned int calls_ = 0;
};

// Checks the results of one worker against the rules that hold for any order of events.
class Observer {
public:
    void onDecoded(std::unique_ptr<DecodedImage>& result) {
        const std::lock_guard lock(mutex_);
        const bool isFirst = !image_ || result->generation > image_->generation;
        const bool isSecond = image_ && result->generation == image_->generation &&
                              image_->stage == DecodeStage::ScreenSize && !image_->complete;
        const bool isValid = result->stage == DecodeStage::ScreenSize ? isFirst : isSecond;
        failed_ = failed_ || destroyed_ || !isValid;
        image_ = std::move(result);
        changed_.notify_one();
    }

    void onFolderReady(std::unique_ptr<ScannedFolder>& result) {
        const std::lock_guard lock(mutex_);
        const auto* list = std::get_if<FolderList>(&result->result);
        const bool isFile = list != nullptr && list->size() == 1;
        const bool hasImage = image_ && image_->generation >= result->generation;
        const bool isValid = !folder_ || result->generation > folder_->generation;
        failed_ = failed_ || destroyed_ || !isValid || (isFile && !hasImage);
        folder_ = std::move(result);
        changed_.notify_one();
    }

    // Waits until the last request has been answered completely. A folder that cannot be read has
    // no first image, so its error is the whole answer.
    bool waitForAnswer(const DecodeWorker& worker, bool withFolder, bool lastIsFolder) {
        std::unique_lock lock(mutex_);
        return changed_.wait_for(lock, kLongestWait, [&] {
            if (lastIsFolder && folder_ && worker.isCurrent(*folder_) &&
                std::holds_alternative<DecodeError>(folder_->result)) {
                return true;
            }
            return image_ && image_->complete && worker.isCurrent(*image_) &&
                   (!withFolder || (folder_ && worker.isCurrent(*folder_)));
        });
    }

    void noteDestroyed() {
        const std::lock_guard lock(mutex_);
        destroyed_ = true;
    }
    bool failed() {
        const std::lock_guard lock(mutex_);
        return failed_;
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    std::unique_ptr<DecodedImage> image_;
    std::unique_ptr<ScannedFolder> folder_;
    bool destroyed_ = false;
    bool failed_ = false;
};

}  // namespace

TEST_CASE(worker_destructor_waits_for_a_running_callback) {
    // Otherwise the callback could use a window that has just been destroyed.
    Channel<bool> entered;
    Channel<bool> leave;
    std::atomic<bool> insideCallback = false;
    auto worker = std::make_unique<DecodeWorker>(
        WorkerCallbacks{[&](std::unique_ptr<DecodedImage>&) {
                            insideCallback = true;
                            entered.send(true);
                            leave.receive();
                            insideCallback = false;
                        },
                        [](std::unique_ptr<ScannedFolder>&) {}},
        [] { return std::make_unique<QuickBackend>(); });
    worker->show(L"a.jpg", kOptions);
    CHECK(entered.receive().has_value());

    std::future<bool> tooEarly = std::async(std::launch::async, [&] {
        worker.reset();
        return insideCallback.load();
    });
    // Time for a wrong destructor to return; the right one returns only after the callback.
    tooEarly.wait_for(std::chrono::milliseconds(100));
    leave.close();  // also for the full resolution, which may come before the destructor
    CHECK(!tooEarly.get());
}

TEST_CASE(worker_survives_a_storm_of_requests) {
    constexpr int kWorkers = 300;
    const std::size_t before = privateBytes();
    const auto ended = std::make_shared<Channel<bool>>();
    std::vector<std::shared_ptr<Observer>> observers;
    std::minstd_rand random(1);  // the same requests in every run, but at different moments

    bool answered = true;
    for (int i = 0; answered && i < kWorkers; ++i) {
        const auto observer = std::make_shared<Observer>();
        observers.push_back(observer);
        auto worker = std::make_unique<DecodeWorker>(
            WorkerCallbacks{
                [observer, end = atEnd([ended] { ended->send(true); })](
                    std::unique_ptr<DecodedImage>& result) { observer->onDecoded(result); },
                [observer](std::unique_ptr<ScannedFolder>& result) {
                    observer->onFolderReady(result);
                }},
            [] { return std::make_unique<QuickBackend>(); });

        bool hasOpened = false;
        bool lastIsFolder = false;
        for (unsigned int requests = 1 + random() % 50; requests > 0; --requests) {
            const unsigned int kind = random() % 8;
            if (kind == 0) {
                worker->open(L"C:\\f\\", kOptions);
            } else if (kind <= 2) {
                worker->open(L"C:\\f\\1.jpg", kOptions);
            } else {
                worker->show(L"C:\\f\\2.jpg", kOptions);
            }
            hasOpened = hasOpened || kind <= 2;
            lastIsFolder = kind == 0;
            for (unsigned int pauses = random() % 64; pauses > 0; --pauses) {
                std::this_thread::yield();
            }
        }
        // Every other worker is destroyed in the middle of its work.
        if (i % 2 == 0) {
            answered = observer->waitForAnswer(*worker, hasOpened, lastIsFolder);
        }
        worker.reset();
        observer->noteDestroyed();
    }

    CHECK(answered);

    bool allEnded = true;
    for (std::size_t i = 0; allEnded && i < observers.size(); ++i) {
        allEnded = ended->receive().has_value();
    }
    CHECK(allEnded);
    for (const std::shared_ptr<Observer>& observer : observers) {
        CHECK(!observer->failed());
    }
    observers.clear();
    CHECK(privateBytes() < before + 64 * 1024 * 1024);
}

// The real backend with COM and WIC. CTest runs the tests in the folder of the fixtures.

namespace {

std::wstring fixtures() {
    return describe(ScannedFolder{.generation = 0, .result = listTarget(L".")});
}

}  // namespace

TEST_CASE(worker_opens_a_file_from_the_disk) {
    WorkerTest test(createDiskBackend);
    test.worker().open(L"фото.jpg", {.fitInto = {48, 48}, .sideLimit = 16384});
    CHECK(test.next(L"screen 48x32"));
    CHECK(std::get<ImageData>(test.takeImage()->result).pixels != nullptr);
    CHECK(test.next(fixtures()));
    CHECK(std::get<FolderList>(test.takeFolder()->result).currentPath().ends_with(L"\\фото.jpg"));
    CHECK(test.next(L"full 96x64, complete"));
    CHECK(std::get<ImageData>(test.takeImage()->result).pixels != nullptr);
}

TEST_CASE(worker_opens_a_folder_from_the_disk) {
    WorkerTest test(createDiskBackend);
    test.worker().open(L".", kOptions);
    CHECK(test.next(fixtures()));
    CHECK(std::get<FolderList>(test.takeFolder()->result).currentPath().ends_with(L"\\alpha.png"));
    CHECK(test.next(L"screen 12x4, complete"));
}

TEST_CASE(worker_goes_on_after_errors_from_the_disk) {
    WorkerTest test(createDiskBackend);
    test.worker().show(L"corrupt.jpg", kOptions);
    CHECK(test.next(L"screen corrupt, complete"));
    test.worker().open(L"no_such_folder\\1.jpg", kOptions);
    CHECK(test.next(L"screen not found, complete"));
    CHECK(test.next(L"folder not found"));
    test.worker().show(L"orientation_6.jpg", kOptions);
    CHECK(test.next(L"screen 96x64, complete"));
}
