#include <windows.h>

#include "core/window_geometry.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

constexpr RECT kWorkArea{0, 0, 1920, 1040};
constexpr int kTitle = 30;

bool same(const RECT& a, const RECT& b) {
    return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

}  // namespace

TEST_CASE(window_geometry_initial_is_80_percent_centered) {
    CHECK(same(initialWindowRect(kWorkArea), {192, 104, 1728, 936}));
}

TEST_CASE(window_geometry_initial_on_monitor_left_of_primary) {
    CHECK(same(initialWindowRect({-1000, 100, 0, 1100}), {-900, 200, -100, 1000}));
}

TEST_CASE(window_geometry_visible_window_stays) {
    const RECT window{100, 100, 900, 700};
    CHECK(same(keepReachable(window, kWorkArea, kTitle), window));
}

TEST_CASE(window_geometry_partly_hidden_window_with_reachable_title_stays) {
    const RECT window{1600, 900, 2400, 1500};
    CHECK(same(keepReachable(window, kWorkArea, kTitle), window));
}

TEST_CASE(window_geometry_off_screen_window_moves_back) {
    CHECK(same(keepReachable({3000, 200, 3800, 800}, kWorkArea, kTitle), {1120, 200, 1920, 800}));
    CHECK(same(keepReachable({-2000, 200, -1200, 800}, kWorkArea, kTitle), {0, 200, 800, 800}));
    CHECK(same(keepReachable({100, 5000, 900, 5600}, kWorkArea, kTitle), {100, 440, 900, 1040}));
}

TEST_CASE(window_geometry_title_above_screen_moves_down) {
    CHECK(same(keepReachable({100, -200, 900, 400}, kWorkArea, kTitle), {100, 0, 900, 600}));
}

TEST_CASE(window_geometry_too_large_window_shrinks_when_moved) {
    CHECK(same(keepReachable({5000, 0, 8000, 2000}, kWorkArea, kTitle), kWorkArea));
}
