#pragma once

#include <windows.h>

#include <cstdint>
#include <memory>

namespace glanceview {

struct ImageSize {
    std::uint32_t width = 0;
    std::uint32_t height = 0;

    bool operator==(const ImageSize&) const = default;
};

inline constexpr std::uint32_t kBytesPerPixel = 4;

// A decoded image: 32bppPBGRA (premultiplied), upright, rows from top to bottom without padding.
struct ImageData {
    std::unique_ptr<BYTE[]> pixels;
    ImageSize size;          // size of the buffer
    ImageSize originalSize;  // size of the image in the file, after orientation
    GUID containerFormat{};  // GUID_ContainerFormat... of the file
    bool reduced = false;    // the original is above the size limit, so its real pixels are missing

    std::uint32_t stride() const { return size.width * kBytesPerPixel; }
};

}  // namespace glanceview
