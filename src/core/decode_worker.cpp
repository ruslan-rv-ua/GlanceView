#include "core/decode_worker.h"

#include <objbase.h>

#include <condition_variable>
#include <mutex>
#include <new>
#include <optional>
#include <thread>
#include <utility>
#include <variant>

namespace glanceview {
namespace {

class DiskBackend : public WorkerBackend {
public:
    DiskBackend() : initialized_(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) {}
    ~DiskBackend() override {
        factory_.Reset();
        if (SUCCEEDED(initialized_)) {
            CoUninitialize();
        }
    }
    DiskBackend(const DiskBackend&) = delete;
    DiskBackend& operator=(const DiskBackend&) = delete;

    DecodeResult decode(const std::wstring& path, const DecodeOptions& options) override {
        HRESULT ready = initialized_;
        if (SUCCEEDED(ready) && !factory_) {
            ready = createWicFactory(factory_);
        }
        if (FAILED(ready)) {
            return DecodeError{classifyError(ready), ready};
        }
        return decodeImage(factory_.Get(), path, options);
    }

    bool isFolder(const std::wstring& path) override { return glanceview::isFolder(path); }

    FolderResult listTarget(const std::wstring& path) override {
        return glanceview::listTarget(path);
    }

private:
    HRESULT initialized_;
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory_;
};

struct ImageJob {
    std::uint64_t generation = 0;
    std::wstring path{};
    DecodeOptions options{};
    DecodeStage stage = DecodeStage::ScreenSize;  // the next one to decode
    bool mayBeFolder = false;                     // comes from open() with a FolderJob
};

struct FolderJob {
    std::uint64_t generation = 0;
    std::wstring target{};
};

// Exceptions of the standard library become error results (decision-7).
template <typename Result, typename Call>
Result guarded(Call call) {
    try {
        return call();
    } catch (const std::bad_alloc&) {
        return DecodeError{ErrorKind::OutOfMemory, E_OUTOFMEMORY};
    } catch (...) {
        return DecodeError{ErrorKind::Other, E_UNEXPECTED};
    }
}

}  // namespace

std::unique_ptr<WorkerBackend> createDiskBackend() {
    return std::make_unique<DiskBackend>();
}

// Shared by the worker object and its thread, because the thread may live longer.
struct DecodeWorker::State {
    WorkerCallbacks callbacks;
    BackendFactory createBackend;

    std::mutex mutex;  // guards everything below
    std::condition_variable wake;
    bool stopped = false;
    std::uint64_t imageGeneration = 0;   // of the newest request
    std::uint64_t folderGeneration = 0;  // of the newest open()
    std::optional<ImageJob> newImage;    // requested, but not taken by the thread yet
    std::optional<FolderJob> newFolder;

    bool isCurrent(const DecodedImage& image) const { return image.generation == imageGeneration; }
    bool isCurrent(const ScannedFolder& folder) const {
        return folder.generation == folderGeneration;
    }
};

// Runs on the worker thread. The members that are not in State belong to this thread alone.
class DecodeWorker::Loop {
public:
    explicit Loop(std::shared_ptr<State> state) : state_(std::move(state)) {}

    void run() {
        while (takeRequests()) {
            try {
                doNext();
            } catch (...) {
                // There was no memory even for the result object, so this job gets no answer.
            }
        }
    }

private:
    // Waits if there is nothing to do. New requests replace what is left of the older ones.
    // Returns false at the end.
    bool takeRequests() {
        std::unique_lock lock(state_->mutex);
        state_->wake.wait(lock, [this] {
            return state_->stopped || state_->newImage || state_->newFolder || image_ || folder_;
        });
        if (state_->newImage) {
            image_ = std::exchange(state_->newImage, std::nullopt);
        }
        if (state_->newFolder) {
            folder_ = std::exchange(state_->newFolder, std::nullopt);
        }
        return !state_->stopped;
    }

    // One step, so that a new request never waits for more than one blocking call.
    // The order: screen size, folder scan, full resolution. The scan goes before the full
    // resolution, because navigation needs the list, while the loupe can wait for more detail.
    void doNext() {
        if (image_ && image_->mayBeFolder) {
            image_->mayBeFolder = false;
            if (isFolder(image_->path)) {
                openFolder();
            }
        } else if (folder_ && !(image_ && image_->stage == DecodeStage::ScreenSize)) {
            scan();
        } else {
            decode();
        }
    }

    // The first image is known only after the scan.
    void openFolder() {
        ImageJob first = std::move(*image_);
        image_.reset();
        first.path = scan();
        if (!first.path.empty()) {
            image_ = std::move(first);
        }
    }

    // Returns the path of the current image of the list, or nothing.
    std::wstring scan() {
        const FolderJob job = std::move(*folder_);
        folder_.reset();
        auto folder = std::make_unique<ScannedFolder>();
        folder->generation = job.generation;
        std::wstring current;
        folder->result = guarded<FolderResult>([&] {
            FolderResult result = backend().listTarget(job.target);
            if (const auto* list = std::get_if<FolderList>(&result)) {
                current = list->currentPath();
            }
            return result;
        });
        deliver(std::move(folder), state_->callbacks.onFolderReady);
        return current;
    }

    void decode() {
        ImageJob job = std::move(*image_);
        image_.reset();
        DecodeOptions options = job.options;
        if (job.stage == DecodeStage::FullResolution) {
            options.fitInto = {};
        }

        // Allocated before the decode, so that a lack of memory can still be reported.
        auto image = std::make_unique<DecodedImage>();
        image->generation = job.generation;
        image->stage = job.stage;
        image->result =
            guarded<DecodeResult>([&] { return backend().decode(job.path, options); });
        const auto* data = std::get_if<ImageData>(&image->result);
        const bool complete =
            job.stage == DecodeStage::FullResolution || data == nullptr ||
            data->size == targetSize(data->originalSize, {.sideLimit = options.sideLimit});
        image->complete = complete;
        deliver(std::move(image), state_->callbacks.onDecoded);

        if (!complete) {
            job.stage = DecodeStage::FullResolution;
            image_ = std::move(job);
        }
    }

    // The check and the callback are one step: after a new request or the end of the worker object
    // no older result is delivered. A result that is not taken is freed after the lock.
    template <typename Result>
    void deliver(std::unique_ptr<Result> result,
                 const std::function<void(std::unique_ptr<Result>&)>& callback) {
        const std::lock_guard lock(state_->mutex);
        if (!state_->stopped && state_->isCurrent(*result)) {
            callback(result);
        }
    }

    bool isFolder(const std::wstring& path) {
        try {
            return backend().isFolder(path);
        } catch (...) {
            return false;  // decoding it will report the problem
        }
    }

    WorkerBackend& backend() {
        if (!backend_) {
            backend_ = state_->createBackend();
        }
        return *backend_;
    }

    const std::shared_ptr<State> state_;
    std::unique_ptr<WorkerBackend> backend_;
    std::optional<ImageJob> image_;
    std::optional<FolderJob> folder_;
};

DecodeWorker::DecodeWorker(WorkerCallbacks callbacks, BackendFactory createBackend)
    : state_(std::make_shared<State>()) {
    state_->callbacks = std::move(callbacks);
    state_->createBackend = std::move(createBackend);
    // Detached: a running decode cannot be interrupted, and nobody may wait for it.
    std::thread([state = state_] { Loop(state).run(); }).detach();
}

DecodeWorker::~DecodeWorker() {
    {
        const std::lock_guard lock(state_->mutex);
        state_->stopped = true;
    }
    state_->wake.notify_one();
}

void DecodeWorker::open(std::wstring target, const DecodeOptions& options) {
    ImageJob image{.path = target, .options = options, .mayBeFolder = true};
    FolderJob folder{.target = std::move(target)};
    {
        const std::lock_guard lock(state_->mutex);
        image.generation = ++state_->imageGeneration;
        folder.generation = image.generation;
        state_->folderGeneration = image.generation;
        state_->newImage = std::move(image);
        state_->newFolder = std::move(folder);
    }
    state_->wake.notify_one();
}

void DecodeWorker::show(std::wstring path, const DecodeOptions& options) {
    ImageJob image{.path = std::move(path), .options = options};
    {
        const std::lock_guard lock(state_->mutex);
        image.generation = ++state_->imageGeneration;
        state_->newImage = std::move(image);
    }
    state_->wake.notify_one();
}

// The generations change only on the calling thread, so reading them here needs no lock.
bool DecodeWorker::isCurrent(const DecodedImage& image) const {
    return state_->isCurrent(image);
}

bool DecodeWorker::isCurrent(const ScannedFolder& folder) const {
    return state_->isCurrent(folder);
}

}  // namespace glanceview
