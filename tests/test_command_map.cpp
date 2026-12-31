#include <windows.h>

#include "core/command_map.h"
#include "test_runner.h"

using namespace glanceview;

TEST_CASE(command_map_escape_exits) {
    CHECK(mapKey(VK_ESCAPE, {}) == Command::Exit);
}

TEST_CASE(command_map_f11_and_alt_enter_toggle_fullscreen) {
    CHECK(mapKey(VK_F11, {}) == Command::ToggleFullscreen);
    CHECK(mapKey(VK_RETURN, {.alt = true}) == Command::ToggleFullscreen);
}

TEST_CASE(command_map_previous_image) {
    CHECK(mapKey(VK_LEFT, {}) == Command::PreviousImage);
    CHECK(mapKey(VK_BACK, {}) == Command::PreviousImage);
    CHECK(mapKey(VK_PRIOR, {}) == Command::PreviousImage);
}

TEST_CASE(command_map_next_image) {
    CHECK(mapKey(VK_RIGHT, {}) == Command::NextImage);
    CHECK(mapKey(VK_SPACE, {}) == Command::NextImage);
    CHECK(mapKey(VK_NEXT, {}) == Command::NextImage);
}

TEST_CASE(command_map_first_and_last_image) {
    CHECK(mapKey(VK_HOME, {}) == Command::FirstImage);
    CHECK(mapKey(VK_END, {}) == Command::LastImage);
}

TEST_CASE(command_map_navigation_needs_no_modifiers) {
    const unsigned int keys[] = {VK_LEFT,  VK_BACK, VK_PRIOR, VK_RIGHT,
                                 VK_SPACE, VK_NEXT, VK_HOME,  VK_END};
    for (const unsigned int key : keys) {
        CHECK(mapKey(key, {.alt = true}) == Command::None);
        CHECK(mapKey(key, {.ctrl = true}) == Command::None);
        CHECK(mapKey(key, {.shift = true}) == Command::None);
    }
}

TEST_CASE(command_map_i_toggles_the_hud) {
    CHECK(mapKey('I', {}) == Command::ToggleHud);
    CHECK(mapKey('I', {.alt = true}) == Command::None);
    CHECK(mapKey('I', {.ctrl = true}) == Command::None);
    CHECK(mapKey('I', {.shift = true}) == Command::None);
}

TEST_CASE(command_map_requires_exact_modifiers) {
    CHECK(mapKey(VK_RETURN, {}) == Command::None);
    CHECK(mapKey(VK_RETURN, {.alt = true, .ctrl = true}) == Command::None);
    CHECK(mapKey(VK_F11, {.alt = true}) == Command::None);
}

TEST_CASE(command_map_ignores_other_keys) {
    CHECK(mapKey(VK_F10, {}) == Command::None);
    CHECK(mapKey('A', {}) == Command::None);
}
