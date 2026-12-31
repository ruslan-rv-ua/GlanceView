#pragma once

#include "core/image_data.h"

namespace glanceview {

// Geometry of the image in the window (doc-2 §4). Everything is in physical pixels.

// The largest size inside the box with the proportions of the image, also when that enlarges it.
// Rounded to the nearest pixel and at least 1. No size may be 0.
ImageSize fitInto(ImageSize image, ImageSize box);

// The whole image in the middle of the window.
struct FitView {
    double scale = 1.0;  // device pixels for one image pixel; 1.0 = 100%
    // The place in the client area. Whole pixels: at 100% nothing may be blurred.
    int left = 0;
    int top = 0;
    ImageSize size;  // {0, 0} when the window has no area
};

// Takes the original size of the image, not the size of a reduced version.
FitView fitView(ImageSize image, ImageSize window, bool upscaleSmallImages);

}  // namespace glanceview
