#pragma once

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cstdint>
#include <string>
#include <variant>

#include "core/image_data.h"

namespace glanceview {

enum class ErrorKind {
    NotFound,
    AccessDenied,  // includes files locked by another program
    Unsupported,   // not an image, or no codec for it
    Corrupt,
    OutOfMemory,  // includes images too large for one buffer
    Other,
};

struct DecodeError {
    ErrorKind kind = ErrorKind::Other;
    HRESULT code = E_FAIL;
};

struct DecodeOptions {
    // The upright image is reduced to fit into this size and never enlarged. {0, 0}: full size.
    ImageSize fitInto{};
    // The longest side allowed, normally the texture limit of the GPU. 0: no limit.
    std::uint32_t sideLimit = 0;
};

using DecodeResult = std::variant<ImageData, DecodeError>;

// Sizes are rounded to the nearest pixel and are at least 1.
ImageSize targetSize(ImageSize original, const DecodeOptions& options);

ErrorKind classifyError(HRESULT code);

// COM must be initialized on the calling thread.
HRESULT createWicFactory(Microsoft::WRL::ComPtr<IWICImagingFactory>& factory);

// Decodes the first frame (the largest one of an icon) upright and at the requested size.
// Other programs may change, rename or delete the file while it is read.
DecodeResult decodeImage(IWICImagingFactory* factory, const std::wstring& path,
                         const DecodeOptions& options);

}  // namespace glanceview
