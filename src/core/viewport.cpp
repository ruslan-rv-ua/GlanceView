#include "core/viewport.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace glanceview {
namespace {

constexpr double kWheelStep = 1.25;
constexpr double kMinLoupeZoom = 1.5;  // relative to the fit view
constexpr double kMaxLoupeZoom = 10.0;

bool hasArea(ImageSize size) {
    return size.width != 0 && size.height != 0;
}

std::uint32_t enlarge(std::uint32_t side, double scale) {
    return static_cast<std::uint32_t>(std::max(std::llround(side * scale), 1LL));
}

// One axis of the enlarged image: its start in the window. fitStart and fitSize are the image in
// the fit view.
int loupeStart(std::uint32_t enlarged, std::uint32_t window, int fitStart, std::uint32_t fitSize,
               int cursor) {
    const std::int64_t hidden = std::int64_t{enlarged} - window;
    if (hidden <= 0) {
        return static_cast<int>(-hidden / 2);
    }
    // Outside the image the nearest edge counts, also when the captured mouse is outside the window.
    const int last = fitStart + static_cast<int>(fitSize) - 1;
    const int position = std::max(std::min(cursor, last), fitStart);
    // The cursor stops at the last pixel of the screen, so that pixel has to show the edge.
    const double part =
        position == last ? 1.0 : static_cast<double>(position - fitStart) / fitSize;
    const std::int64_t offset = std::llround(part * enlarged - position);
    return static_cast<int>(-std::clamp(offset, std::int64_t{0}, hidden));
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

ImagePlace fitView(ImageSize image, ImageSize window, bool upscaleSmallImages) {
    ImagePlace view;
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

double loupeStartScale(double fitScale, double zoomFactor) {
    return std::max(fitScale * zoomFactor, 1.0);
}

double loupeScaleAfterWheel(double scale, int steps, double fitScale) {
    const double smallest = kMinLoupeZoom * fitScale;
    const double largest = std::max(kMaxLoupeZoom * fitScale, 1.0);
    for (; steps > 0; --steps) {
        scale = std::min(scale * kWheelStep, largest);
    }
    for (; steps < 0; ++steps) {
        scale = std::max(scale / kWheelStep, smallest);
    }
    return scale;
}

ImagePlace loupeView(ImageSize image, ImageSize window, const ImagePlace& fit, double scale,
                     POINT cursor) {
    ImagePlace view;
    if (!hasArea(image) || !hasArea(window)) {
        return view;
    }
    view.scale = scale;
    view.size = {enlarge(image.width, scale), enlarge(image.height, scale)};
    view.left = loupeStart(view.size.width, window.width, fit.left, fit.size.width, cursor.x);
    view.top = loupeStart(view.size.height, window.height, fit.top, fit.size.height, cursor.y);
    return view;
}

}  // namespace glanceview
