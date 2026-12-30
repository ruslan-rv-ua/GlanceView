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

TEST_CASE(command_map_requires_exact_modifiers) {
    CHECK(mapKey(VK_RETURN, {}) == Command::None);
    CHECK(mapKey(VK_RETURN, {.alt = true, .ctrl = true}) == Command::None);
    CHECK(mapKey(VK_F11, {.alt = true}) == Command::None);
}

TEST_CASE(command_map_ignores_other_keys) {
    CHECK(mapKey(VK_F10, {}) == Command::None);
    CHECK(mapKey('A', {}) == Command::None);
}
