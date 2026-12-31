#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/viewport.h"
#include "core/wic_loader.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

constexpr ImageSize kWindow{1920, 1080};

bool isPlacedAt(const ImagePlace& view, int left, int top, ImageSize size) {
    return view.left == left && view.top == top && view.size == size;
}

bool isClose(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

constexpr double kZoomFactor = 3.0;

ImagePlace fitted(ImageSize image, ImageSize window = kWindow) {
    return fitView(image, window, false);
}

double startScale(ImageSize image) {
    return loupeStartScale(fitted(image).scale, kZoomFactor);
}

ImagePlace pressAt(ImageSize image, POINT cursor) {
    return loupeView(image, kWindow, fitted(image), startScale(image), cursor);
}

ImagePlace wheelAt(ImageSize image, POINT cursor, int steps) {
    const ImagePlace fit = fitted(image);
    const double scale = loupeScaleAfterWheel(startScale(image), steps, fit.scale);
    return loupeView(image, kWindow, fit, scale, cursor);
}

}  // namespace

TEST_CASE(viewport_large_image_fills_the_window) {
    const ImagePlace view = fitView({8000, 4500}, kWindow, false);
    CHECK(isClose(view.scale, 0.24));
    CHECK(isPlacedAt(view, 0, 0, {1920, 1080}));
}

TEST_CASE(viewport_tall_image_is_centered_horizontally) {
    const ImagePlace view = fitView({1000, 4000}, kWindow, false);
    CHECK(isClose(view.scale, 0.27));
    CHECK(isPlacedAt(view, 825, 0, {270, 1080}));
}

TEST_CASE(viewport_wide_image_is_centered_vertically) {
    const ImagePlace view = fitView({40000, 1000}, kWindow, false);
    CHECK(isClose(view.scale, 0.048));
    CHECK(isPlacedAt(view, 0, 516, {1920, 48}));
}

TEST_CASE(viewport_small_image_keeps_its_size) {
    const ImagePlace view = fitView({800, 600}, kWindow, false);
    CHECK(view.scale == 1.0);
    CHECK(isPlacedAt(view, 560, 240, {800, 600}));
}

TEST_CASE(viewport_small_image_is_enlarged_on_request) {
    const ImagePlace view = fitView({800, 600}, kWindow, true);
    CHECK(isClose(view.scale, 1.8));
    CHECK(isPlacedAt(view, 240, 0, {1440, 1080}));
}

TEST_CASE(viewport_enlarging_does_not_change_large_images) {
    const ImagePlace view = fitView({8000, 4500}, kWindow, true);
    CHECK(isClose(view.scale, 0.24));
    CHECK(isPlacedAt(view, 0, 0, {1920, 1080}));
}

TEST_CASE(viewport_image_as_large_as_the_window) {
    CHECK(fitView(kWindow, kWindow, false).scale == 1.0);
    CHECK(isPlacedAt(fitView(kWindow, kWindow, false), 0, 0, kWindow));
    CHECK(isPlacedAt(fitView(kWindow, kWindow, true), 0, 0, kWindow));
}

// A position between two pixels would blur an image that is shown at 100%.
TEST_CASE(viewport_odd_margin_gives_whole_pixels) {
    CHECK(isPlacedAt(fitView({801, 601}, kWindow, false), 559, 239, {801, 601}));
}

TEST_CASE(viewport_very_narrow_image_stays_visible) {
    CHECK(isPlacedAt(fitView({1, 100000}, kWindow, false), 959, 0, {1, 1080}));
    CHECK(isPlacedAt(fitView({100000, 1}, kWindow, false), 0, 539, {1920, 1}));
}

TEST_CASE(viewport_one_pixel_image) {
    CHECK(isPlacedAt(fitView({1, 1}, kWindow, false), 959, 539, {1, 1}));
    CHECK(isPlacedAt(fitView({1, 1}, kWindow, true), 420, 0, {1080, 1080}));
}

TEST_CASE(viewport_window_without_area_shows_nothing) {
    CHECK(isPlacedAt(fitView({800, 600}, {0, 0}, false), 0, 0, {0, 0}));
    CHECK(isPlacedAt(fitView({800, 600}, {300, 0}, true), 0, 0, {0, 0}));
    CHECK(isPlacedAt(fitView({0, 0}, kWindow, true), 0, 0, {0, 0}));
}

// The screen-size version then covers its place pixel by pixel, and the full resolution takes
// exactly the same place.
TEST_CASE(viewport_place_has_the_size_of_the_decoded_image) {
    for (std::uint32_t width = 1; width < 9000; width += 271) {
        for (std::uint32_t height = 1; height < 9000; height += 263) {
            for (const ImageSize window : {kWindow, ImageSize{1680, 1050}, ImageSize{333, 777}}) {
                const ImagePlace view = fitView({width, height}, window, false);
                CHECK((view.size == targetSize({width, height}, {.fitInto = window})));
                CHECK(view.left >= 0 && view.top >= 0);
                CHECK(view.size.width <= window.width && view.size.height <= window.height);
            }
        }
    }
}

// The rows of the table in doc-2 §4.2. off = -left and -top.

TEST_CASE(loupe_row_1_large_photo_shows_real_pixels) {
    CHECK(isClose(fitted({8000, 4500}).scale, 0.24));
    CHECK(startScale({8000, 4500}) == 1.0);
    const ImagePlace view = pressAt({8000, 4500}, {960, 540});
    CHECK(view.scale == 1.0);
    CHECK(isPlacedAt(view, -3040, -1710, {8000, 4500}));
}

TEST_CASE(loupe_row_2_large_photo_reaches_both_edges) {
    CHECK(pressAt({8000, 4500}, {0, 540}).left == 0);
    CHECK(pressAt({8000, 4500}, {1920, 540}).left == -6080);
}

TEST_CASE(loupe_row_3_small_photo_is_enlarged_three_times) {
    CHECK(fitted({800, 600}).scale == 1.0);
    CHECK(startScale({800, 600}) == 3.0);
    CHECK(isPlacedAt(pressAt({800, 600}, {960, 540}), -240, -360, {2400, 1800}));
}

TEST_CASE(loupe_row_4_small_photo_reaches_both_edges) {
    CHECK(pressAt({800, 600}, {560, 540}).left == 0);
    CHECK(pressAt({800, 600}, {1360, 540}).left == -480);
}

TEST_CASE(loupe_row_5_press_in_the_margin_acts_on_the_nearest_edge) {
    CHECK(pressAt({800, 600}, {100, 540}).left == 0);
    CHECK(pressAt({800, 600}, {1900, 540}).left == -480);
    CHECK(pressAt({800, 600}, {960, 10}).top == 0);
    CHECK(pressAt({800, 600}, {960, 1070}).top == -720);
}

TEST_CASE(loupe_row_6_axis_that_fits_the_window_stays_centered) {
    CHECK(isClose(fitted({1000, 4000}).scale, 0.27));
    CHECK(startScale({1000, 4000}) == 1.0);
    CHECK(isPlacedAt(pressAt({1000, 4000}, {960, 540}), 460, -1460, {1000, 4000}));
    CHECK(pressAt({1000, 4000}, {0, 540}).left == 460);
    CHECK(pressAt({1000, 4000}, {1919, 540}).left == 460);
}

TEST_CASE(loupe_row_7_wheel_keeps_the_point_under_the_cursor) {
    const ImagePlace view = wheelAt({8000, 4500}, {960, 540}, 1);
    CHECK(view.scale == 1.25);
    CHECK(isPlacedAt(view, -4040, -2273, {10000, 5625}));
    CHECK(isClose((960 - view.left) / view.scale, 4000.0));
}

TEST_CASE(loupe_row_8_wheel_stops_at_the_limits) {
    CHECK(isClose(wheelAt({8000, 4500}, {960, 540}, 20).scale, 2.4));
    CHECK(isClose(wheelAt({8000, 4500}, {960, 540}, -20).scale, 0.36));
}

TEST_CASE(loupe_row_9_panorama_is_not_enlarged_above_real_pixels) {
    CHECK(isClose(fitted({40000, 1000}).scale, 0.048));
    CHECK(startScale({40000, 1000}) == 1.0);
    CHECK(wheelAt({40000, 1000}, {960, 540}, 1).scale == 1.0);
    CHECK(wheelAt({40000, 1000}, {960, 540}, -1).scale == 0.8);
}

// Rows 10 to 12 are in test_hold_zoom_controller.cpp.

// In fullscreen the cursor stops at the last pixel of the screen and never reaches x = 1920.
TEST_CASE(loupe_last_cursor_pixel_shows_the_edge) {
    const ImagePlace corner = pressAt({8000, 4500}, {1919, 1079});
    CHECK(corner.left == -(8000 - 1920));
    CHECK(corner.top == -(4500 - 1080));
    CHECK(pressAt({40000, 1000}, {1919, 540}).left == -(40000 - 1920));
    CHECK(pressAt({800, 600}, {1359, 839}).left == -480);
    CHECK(pressAt({800, 600}, {1359, 839}).top == -720);
}

// With a captured mouse the cursor may be anywhere, also at negative coordinates.
TEST_CASE(loupe_cursor_outside_the_window) {
    CHECK(isPlacedAt(pressAt({8000, 4500}, {-500, -500}), 0, 0, {8000, 4500}));
    CHECK(isPlacedAt(pressAt({8000, 4500}, {30000, 30000}), -6080, -3420, {8000, 4500}));
}

// Going back must give exactly 100% again, or the picture would stay slightly blurred.
TEST_CASE(loupe_wheel_returns_to_exactly_full_size) {
    CHECK(loupeScaleAfterWheel(loupeScaleAfterWheel(1.0, 3, 0.24), -3, 0.24) == 1.0);
    CHECK(loupeScaleAfterWheel(loupeScaleAfterWheel(1.0, -3, 0.24), 3, 0.24) == 1.0);
}

TEST_CASE(loupe_wheel_reacts_at_once_after_a_limit) {
    const double atLimit = loupeScaleAfterWheel(1.0, 20, 0.24);
    CHECK(isClose(loupeScaleAfterWheel(atLimit, -1, 0.24), 1.92));
    CHECK(loupeScaleAfterWheel(1.5, 0, 0.24) == 1.5);
}

TEST_CASE(loupe_small_image_enlarged_to_the_window) {
    const ImagePlace fit = fitView({800, 600}, kWindow, true);
    const double scale = loupeStartScale(fit.scale, kZoomFactor);
    CHECK(isClose(scale, 5.4));
    CHECK(isPlacedAt(loupeView({800, 600}, kWindow, fit, scale, {960, 540}), -1200, -1080,
                     {4320, 3240}));
}

TEST_CASE(loupe_one_pixel_images) {
    CHECK(isPlacedAt(pressAt({1, 1}, {959, 539}), 958, 538, {3, 3}));
    CHECK(isPlacedAt(pressAt({1, 100000}, {0, 0}), 959, 0, {1, 100000}));
    CHECK(isPlacedAt(pressAt({1, 100000}, {959, 1079}), 959, -(100000 - 1080), {1, 100000}));
    CHECK(isPlacedAt(pressAt({100000, 1}, {1919, 0}), -(100000 - 1920), 539, {100000, 1}));
}

TEST_CASE(loupe_without_an_image_or_a_window_shows_nothing) {
    CHECK(isPlacedAt(loupeView({0, 0}, kWindow, ImagePlace{}, 3.0, {5, 5}), 0, 0, {0, 0}));
    CHECK(isPlacedAt(loupeView({800, 600}, {0, 0}, ImagePlace{}, 3.0, {5, 5}), 0, 0, {0, 0}));
}

// For many sizes and scales: no gap at an edge, no step back while the cursor moves on, both
// edges reachable, and the point under the cursor stays unless an edge prevents it.
TEST_CASE(loupe_sweep_across_many_images) {
    for (const ImageSize image : {ImageSize{8000, 4500}, ImageSize{4000, 3000}, ImageSize{801, 601},
                                  ImageSize{1921, 1081}, ImageSize{3001, 9999}}) {
        const ImagePlace fit = fitted(image);
        for (int steps = -8; steps <= 8; ++steps) {
            const double scale = loupeScaleAfterWheel(startScale(image), steps, fit.scale);
            const int width = static_cast<int>(kWindow.width);
            int previous = 0;
            for (int x = 0; x < width; ++x) {
                const ImagePlace view = loupeView(image, kWindow, fit, scale, {x, 0});
                const int enlarged = static_cast<int>(view.size.width);
                if (enlarged <= width) {
                    CHECK(view.left == (width - enlarged) / 2);
                    continue;
                }
                CHECK(view.left <= 0 && view.left + enlarged >= width);
                CHECK(x == 0 || view.left <= previous);
                previous = view.left;
                const bool isAtBound = view.left == 0 || view.left + enlarged == width;
                if (!isAtBound) {
                    const double before =
                        static_cast<double>(x - fit.left) / fit.size.width * enlarged;
                    CHECK(std::abs(x - view.left - before) <= 0.5 + 1e-6);
                }
            }
            if (scale * image.width > width + 1) {
                const int last = fit.left + static_cast<int>(fit.size.width) - 1;
                const ImagePlace right = loupeView(image, kWindow, fit, scale, {last, 0});
                CHECK(loupeView(image, kWindow, fit, scale, {fit.left, 0}).left == 0);
                CHECK(right.left + static_cast<int>(right.size.width) == width);
            }
        }
    }
}
