#include "core/orientation.h"

#include <algorithm>
#include <cstddef>

namespace glanceview {

void copyUpright(const std::uint32_t* source, ImageSize stored, unsigned int orientation,
                 std::uint32_t* target) {
    const auto width = static_cast<std::ptrdiff_t>(stored.width);
    const auto height = static_cast<std::ptrdiff_t>(stored.height);
    if (width == 0 || height == 0) {
        return;
    }

    // Where the first stored pixel goes, and how far the target moves for one stored pixel to the
    // right (stepX) and one down (stepY).
    std::ptrdiff_t start = 0;
    std::ptrdiff_t stepX = 1;
    std::ptrdiff_t stepY = width;
    switch (orientation) {
        case 2:  // mirrored left to right
            start = width - 1;
            stepX = -1;
            break;
        case 3:  // upside down
            start = width * height - 1;
            stepX = -1;
            stepY = -width;
            break;
        case 4:  // mirrored top to bottom
            start = width * (height - 1);
            stepY = -width;
            break;
        case 5:  // mirrored along the main diagonal
            stepX = height;
            stepY = 1;
            break;
        case 6:  // needs a quarter turn clockwise
            start = height - 1;
            stepX = height;
            stepY = -1;
            break;
        case 7:  // mirrored along the other diagonal
            start = width * height - 1;
            stepX = -height;
            stepY = -1;
            break;
        case 8:  // needs a quarter turn counterclockwise
            start = height * (width - 1);
            stepX = -height;
            stepY = 1;
            break;
        default:
            break;
    }

    // Square blocks keep both images in the processor cache when rows become columns.
    constexpr std::ptrdiff_t kBlock = 32;
    for (std::ptrdiff_t top = 0; top < height; top += kBlock) {
        const std::ptrdiff_t bottom = std::min(top + kBlock, height);
        for (std::ptrdiff_t left = 0; left < width; left += kBlock) {
            const std::ptrdiff_t right = std::min(left + kBlock, width);
            for (std::ptrdiff_t y = top; y < bottom; ++y) {
                for (std::ptrdiff_t x = left; x < right; ++x) {
                    target[start + x * stepX + y * stepY] = source[y * width + x];
                }
            }
        }
    }
}

}  // namespace glanceview
