#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include "core/folder_list.h"
#include "core/wic_loader.h"

namespace glanceview {

enum class DecodeStage {
    ScreenSize,      // comes first
    FullResolution,  // the original size, or the side limit if the image is larger
};

struct DecodedImage {
    std::uint64_t generation = 0;
    DecodeStage stage = DecodeStage::ScreenSize;
    bool complete = false;  // no better version follows; always true for an error
    DecodeResult result;
};

struct ScannedFolder {
    std::uint64_t generation = 0;
    FolderResult result;
};

// Everything that may block. The worker thread creates, uses and destroys it; tests replace it.
class WorkerBackend {
public:
    virtual ~WorkerBackend() = default;
    virtual DecodeResult decode(const std::wstring& path, const DecodeOptions& options) = 0;
    virtual bool isFolder(const std::wstring& path) = 0;
    virtual FolderResult listTarget(const std::wstring& path) = 0;
};

using BackendFactory = std::function<std::unique_ptr<WorkerBackend>()>;

// Reads the disk and decodes with WIC. Initializes COM on the calling thread.
std::unique_ptr<WorkerBackend> createDiskBackend();

// Called on the worker thread. To take a result, move it out; otherwise the worker frees it.
// They must return at once and must not call the worker.
struct WorkerCallbacks {
    std::function<void(std::unique_ptr<DecodedImage>&)> onDecoded;
    std::function<void(std::unique_ptr<ScannedFolder>&)> onFolderReady;
};

// Decodes images and scans folders on one background thread (decision-5).
// Call all functions on the same thread. None of them waits for a running decode or scan.
class DecodeWorker {
public:
    explicit DecodeWorker(WorkerCallbacks callbacks,
                          BackendFactory createBackend = createDiskBackend);
    // Abandons a running decode. No callback runs after this.
    ~DecodeWorker();
    DecodeWorker(const DecodeWorker&) = delete;
    DecodeWorker& operator=(const DecodeWorker&) = delete;

    // Opens a file or a folder instead of everything requested before.
    // A file: the image at screen size, the list of its folder, the full resolution.
    // A folder: its list, then the first image at screen size and in full resolution.
    // The options hold the size of the window and the texture limit of the GPU.
    void open(std::wstring target, const DecodeOptions& options);

    // Shows another image instead of the last one. A folder scan is not affected.
    void show(std::wstring path, const DecodeOptions& options);

    // False when a newer request was made while the result was on its way: drop such a result.
    bool isCurrent(const DecodedImage& image) const;
    bool isCurrent(const ScannedFolder& folder) const;

private:
    struct State;
    class Loop;

    std::shared_ptr<State> state_;
};

}  // namespace glanceview
