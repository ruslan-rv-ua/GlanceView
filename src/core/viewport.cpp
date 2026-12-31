#include "core/viewport.h"

#include <algorithm>
#include <cstdint>

namespace glanceview {
namespace {

bool hasArea(ImageSize size) {
    return size.width != 0 && size.height != 0;
}

}  // namespace

ImageSize fitInto(ImageSize image, ImageSize box) {
    const auto scaleSide = [](std::uint32_t side, std::uint32_t numerator,
                              std::uint32_t denominator) {
        const std::uint64_t rounded =
            (std::uint64_t{side} * numerator + denominator / 2) / denominator;
        return static_cast<std::uint32_t>(std::max<std::uint64_t>(rounded, 1));
    };
    // The side that needs the stronger reduction decides.
    if (std::uint64_t{box.width} * image.height <= std::uint64_t{box.height} * image.width) {
        return {box.width, scaleSide(image.height, box.width, image.width)};
    }
    return {scaleSide(image.width, box.height, image.height), box.height};
}

FitView fitView(ImageSize image, ImageSize window, bool upscaleSmallImages) {
    FitView view;
    if (!hasArea(image) || !hasArea(window)) {
        return view;
    }
    const bool fitsAtFullSize = image.width <= window.width && image.height <= window.height;
    if (fitsAtFullSize && !upscaleSmallImages) {
        view.size = image;
    } else {
        view.size = fitInto(image, window);
        view.scale = std::min(static_cast<double>(window.width) / image.width,
                              static_cast<double>(window.height) / image.height);
    }
    view.left = static_cast<int>((window.width - view.size.width) / 2);
    view.top = static_cast<int>((window.height - view.size.height) / 2);
    return view;
}

}  // namespace glanceview
