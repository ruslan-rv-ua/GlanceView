#pragma once

#include <windows.h>

#include "core/image_data.h"

namespace glanceview {

// Geometry of the image in the window (doc-2 §4). Everything is in physical pixels.

// The largest size inside the box with the proportions of the image, also when that enlarges it.
// Rounded to the nearest pixel and at least 1. No size may be 0.
ImageSize fitInto(ImageSize image, ImageSize box);

// Where the whole image is drawn. An enlarged image is partly outside the window.
struct ImagePlace {
    double scale = 1.0;  // device pixels for one image pixel; 1.0 = 100%
    // Relative to the client area. Whole pixels: at 100% nothing may be blurred.
    int left = 0;
    int top = 0;
    ImageSize size;  // {0, 0} when there is no image or the window has no area
};

// The functions below take the original size of the image, not the size of a reduced version.

// The whole image in the middle of the window.
ImagePlace fitView(ImageSize image, ImageSize window, bool upscaleSmallImages);

// The loupe: the scale at the start of a hold. fitScale is the scale of the fit view.
double loupeStartScale(double fitScale, double zoomFactor);

// The scale after wheel steps, positive to enlarge. The limits apply after every step, so at a
// limit the first step back already has an effect.
double loupeScaleAfterWheel(double scale, int steps, double fitScale);

// The enlarged image for a cursor position in the client area. The image point that is under the
// cursor in the fit view stays there, unless a gap would appear at an edge of the window.
ImagePlace loupeView(ImageSize image, ImageSize window, const ImagePlace& fit, double scale,
                     POINT cursor);

}  // namespace glanceview
