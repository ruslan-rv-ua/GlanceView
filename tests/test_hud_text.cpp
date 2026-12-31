#include <string>

#include "core/hud_text.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

HudContent photo() {
    return {.name = L"photo.jpg",
            .position = FolderPosition{.index = 0, .total = 24},
            .originalSize = ImageSize{1920, 1080}};
}

std::wstring scaleText(double scale) {
    return hudText({.scale = scale});
}

}  // namespace

TEST_CASE(hud_shows_name_position_and_original_size) {
    CHECK(hudText(photo()) == L"photo.jpg\n1 / 24  ·  1920×1080");
}

TEST_CASE(hud_counts_from_one) {
    CHECK(hudText({.position = FolderPosition{.index = 23, .total = 24}}) == L"24 / 24");
    CHECK(hudText({.position = FolderPosition{.index = 0, .total = 1}}) == L"1 / 1");
}

// The folder is scanned after the first image is on the screen.
TEST_CASE(hud_leaves_out_an_unknown_position) {
    HudContent content = photo();
    content.position.reset();
    CHECK(hudText(content) == L"photo.jpg\n1920×1080");
}

TEST_CASE(hud_marks_a_reduced_image) {
    HudContent content = photo();
    content.reduced = true;
    CHECK(hudText(content) == L"photo.jpg\n1 / 24  ·  1920×1080 ↓");
}

TEST_CASE(hud_shows_the_scale_while_zooming) {
    HudContent content = photo();
    content.scale = 1.25;
    CHECK(hudText(content) == L"photo.jpg\n1 / 24  ·  1920×1080  ·  125%");
    content.reduced = true;
    CHECK(hudText(content) == L"photo.jpg\n1 / 24  ·  1920×1080 ↓  ·  125%");
}

TEST_CASE(hud_rounds_the_scale_to_whole_percent) {
    CHECK(scaleText(1.0) == L"100%");
    CHECK(scaleText(0.8 * 1.25) == L"100%");
    CHECK(scaleText(0.336) == L"34%");
    CHECK(scaleText(1.5625) == L"156%");
    CHECK(scaleText(48.828125) == L"4883%");
}

TEST_CASE(hud_never_shows_zero_percent) {
    CHECK(scaleText(0.001) == L"1%");
}

// The error screen has the name in its message.
TEST_CASE(hud_shows_only_the_position_without_an_image) {
    CHECK(hudText({.position = FolderPosition{.index = 2, .total = 24}}) == L"3 / 24");
}

TEST_CASE(hud_is_empty_when_nothing_is_known) {
    CHECK(hudText({}).empty());
}

TEST_CASE(hud_shows_only_the_name) {
    CHECK(hudText({.name = L"Захід сонця.jpg"}) == L"Захід сонця.jpg");
}
