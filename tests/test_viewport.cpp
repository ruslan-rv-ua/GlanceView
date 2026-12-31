#include <cmath>

#include "core/viewport.h"
#include "core/wic_loader.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

constexpr ImageSize kWindow{1920, 1080};

bool isPlacedAt(const FitView& view, int left, int top, ImageSize size) {
    return view.left == left && view.top == top && view.size == size;
}

bool isClose(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

}  // namespace

TEST_CASE(viewport_large_image_fills_the_window) {
    const FitView view = fitView({8000, 4500}, kWindow, false);
    CHECK(isClose(view.scale, 0.24));
    CHECK(isPlacedAt(view, 0, 0, {1920, 1080}));
}

TEST_CASE(viewport_tall_image_is_centered_horizontally) {
    const FitView view = fitView({1000, 4000}, kWindow, false);
    CHECK(isClose(view.scale, 0.27));
    CHECK(isPlacedAt(view, 825, 0, {270, 1080}));
}

TEST_CASE(viewport_wide_image_is_centered_vertically) {
    const FitView view = fitView({40000, 1000}, kWindow, false);
    CHECK(isClose(view.scale, 0.048));
    CHECK(isPlacedAt(view, 0, 516, {1920, 48}));
}

TEST_CASE(viewport_small_image_keeps_its_size) {
    const FitView view = fitView({800, 600}, kWindow, false);
    CHECK(view.scale == 1.0);
    CHECK(isPlacedAt(view, 560, 240, {800, 600}));
}

TEST_CASE(viewport_small_image_is_enlarged_on_request) {
    const FitView view = fitView({800, 600}, kWindow, true);
    CHECK(isClose(view.scale, 1.8));
    CHECK(isPlacedAt(view, 240, 0, {1440, 1080}));
}

TEST_CASE(viewport_enlarging_does_not_change_large_images) {
    const FitView view = fitView({8000, 4500}, kWindow, true);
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
                const FitView view = fitView({width, height}, window, false);
                CHECK((view.size == targetSize({width, height}, {.fitInto = window})));
                CHECK(view.left >= 0 && view.top >= 0);
                CHECK(view.size.width <= window.width && view.size.height <= window.height);
            }
        }
    }
}
