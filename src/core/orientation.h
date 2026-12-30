#pragma once

#include <cstdint>

#include "core/image_data.h"

namespace glanceview {

// EXIF orientation: 1 is upright, 2 to 8 are mirrored and/or rotated.
constexpr bool swapsAxes(unsigned int orientation) {
    return orientation >= 5 && orientation <= 8;
}

constexpr ImageSize orientedSize(ImageSize stored, unsigned int orientation) {
    return swapsAxes(orientation) ? ImageSize{stored.height, stored.width} : stored;
}

// Copies pixels stored with the given orientation into an upright image. Both buffers have no
// padding and must not overlap; the target has the size orientedSize(stored, orientation).
// An orientation outside 1 to 8 counts as 1.
void copyUpright(const std::uint32_t* source, ImageSize stored, unsigned int orientation,
                 std::uint32_t* target);

}  // namespace glanceview
