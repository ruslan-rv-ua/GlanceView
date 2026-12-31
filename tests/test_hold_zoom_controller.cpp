#include <windows.h>

#include <cmath>

#include "core/hold_zoom_controller.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

constexpr double kZoomFactor = 3.0;
constexpr double kLargePhoto = 0.24;  // the fit scale of 8000x4500 in 1920x1080

bool isAt(const HoldZoomController& hold, double scale, LONG x, LONG y) {
    const auto& loupe = hold.loupe();
    return loupe && std::abs(loupe->scale - scale) < 1e-9 && loupe->cursor.x == x &&
           loupe->cursor.y == y;
}

HoldZoomController pressed(double fitScale = kLargePhoto) {
    HoldZoomController hold(kZoomFactor);
    hold.press({960, 540}, fitScale);
    return hold;
}

}  // namespace

TEST_CASE(hold_starts_without_the_loupe) {
    const HoldZoomController hold(kZoomFactor);
    CHECK(!hold.isHolding());
    CHECK(!hold.loupe());
}

TEST_CASE(hold_press_enlarges_at_once) {
    CHECK(pressed().isHolding());
    CHECK(isAt(pressed(), 1.0, 960, 540));
    CHECK(isAt(pressed(1.0), 3.0, 960, 540));
}

TEST_CASE(hold_uses_the_configured_zoom_factor) {
    HoldZoomController hold(8.0);
    hold.press({1, 2}, 0.5);
    CHECK(isAt(hold, 4.0, 1, 2));
}

TEST_CASE(hold_follows_the_cursor) {
    HoldZoomController hold = pressed();
    CHECK(hold.move({100, 200}));
    CHECK(isAt(hold, 1.0, 100, 200));
    CHECK(hold.move({-40, 5000}));
    CHECK(isAt(hold, 1.0, -40, 5000));
}

// Windows repeats WM_MOUSEMOVE without a movement; nothing has to be drawn then.
TEST_CASE(hold_same_cursor_position_changes_nothing) {
    HoldZoomController hold = pressed();
    CHECK(!hold.move({960, 540}));
    CHECK(isAt(hold, 1.0, 960, 540));
}

TEST_CASE(hold_wheel_changes_the_scale) {
    HoldZoomController hold = pressed();
    CHECK(hold.wheel(1, kLargePhoto));
    CHECK(isAt(hold, 1.25, 960, 540));
    CHECK(hold.wheel(-2, kLargePhoto));
    CHECK(isAt(hold, 0.8, 960, 540));
    CHECK(!hold.wheel(0, kLargePhoto));
}

TEST_CASE(hold_wheel_at_the_limit_changes_nothing) {
    HoldZoomController hold = pressed();
    CHECK(hold.wheel(20, kLargePhoto));
    CHECK(isAt(hold, 2.4, 960, 540));
    CHECK(!hold.wheel(1, kLargePhoto));
    CHECK(hold.wheel(-20, kLargePhoto));
    CHECK(isAt(hold, 0.36, 960, 540));
    CHECK(!hold.wheel(-1, kLargePhoto));
}

// Without a hold these events belong to somebody else.
TEST_CASE(hold_move_and_wheel_need_a_hold) {
    HoldZoomController hold(kZoomFactor);
    CHECK(!hold.move({1, 1}));
    CHECK(!hold.wheel(1, 1.0));
    hold.anotherImage(1.0);
    CHECK(!hold.isHolding());
}

// doc-2 §4.2, row 10
TEST_CASE(hold_release_returns_to_fit_and_the_next_one_starts_again) {
    HoldZoomController hold = pressed();
    hold.wheel(3, kLargePhoto);
    CHECK(hold.end());
    CHECK(!hold.isHolding());
    CHECK(!hold.loupe());
    hold.press({10, 20}, kLargePhoto);
    CHECK(isAt(hold, 1.0, 10, 20));
}

// doc-2 §4.2, row 11. Releasing the capture sends another end event, and the button is released
// after a lost focus.
TEST_CASE(hold_repeated_end_events_are_harmless) {
    HoldZoomController hold(kZoomFactor);
    CHECK(!hold.end());
    hold.press({1, 1}, 1.0);
    CHECK(hold.end());
    CHECK(!hold.end());
    CHECK(!hold.end());
    CHECK(!hold.isHolding());
}

// After a lost capture the button is still down and the mouse still moves.
TEST_CASE(hold_does_not_come_back_without_a_new_press) {
    HoldZoomController hold = pressed();
    CHECK(hold.end());
    CHECK(!hold.move({5, 5}));
    CHECK(!hold.wheel(1, kLargePhoto));
    CHECK(!hold.isHolding());
}

// If the release got lost, the next press must still work.
TEST_CASE(hold_second_press_starts_again) {
    HoldZoomController hold = pressed();
    hold.wheel(2, kLargePhoto);
    hold.press({7, 8}, kLargePhoto);
    CHECK(isAt(hold, 1.0, 7, 8));
    CHECK(hold.end());
    CHECK(!hold.isHolding());
}

// The next image was requested before the press and arrives during the hold.
TEST_CASE(hold_another_image_starts_at_its_own_scale) {
    HoldZoomController hold = pressed();
    hold.wheel(2, kLargePhoto);
    hold.anotherImage(1.0);
    CHECK(isAt(hold, 3.0, 960, 540));
}

// doc-2 §4.2, row 12
TEST_CASE(hold_ignores_navigation) {
    HoldZoomController hold = pressed();
    for (const Command command : {Command::PreviousImage, Command::NextImage, Command::FirstImage,
                                  Command::LastImage, Command::None}) {
        CHECK(hold.filter(command) == Command::None);
    }
    CHECK(isAt(hold, 1.0, 960, 540));
}

TEST_CASE(hold_exit_works) {
    HoldZoomController hold = pressed();
    CHECK(hold.filter(Command::Exit) == Command::Exit);
}

TEST_CASE(hold_hud_can_be_switched) {
    HoldZoomController hold = pressed();
    CHECK(hold.filter(Command::ToggleHud) == Command::ToggleHud);
    CHECK(isAt(hold, 1.0, 960, 540));
}

TEST_CASE(hold_fullscreen_switch_ends_the_hold) {
    HoldZoomController hold = pressed();
    CHECK(hold.filter(Command::ToggleFullscreen) == Command::ToggleFullscreen);
    CHECK(!hold.isHolding());
}

TEST_CASE(hold_ignores_the_right_button) {
    HoldZoomController hold = pressed();
    CHECK(hold.ignoresRightButton());
    hold.end();
    CHECK(!hold.ignoresRightButton());
}

TEST_CASE(hold_without_a_press_every_command_works) {
    HoldZoomController hold(kZoomFactor);
    for (const Command command :
         {Command::Exit, Command::ToggleFullscreen, Command::PreviousImage, Command::NextImage,
          Command::FirstImage, Command::LastImage, Command::ToggleHud, Command::None}) {
        CHECK(hold.filter(command) == command);
    }
}
