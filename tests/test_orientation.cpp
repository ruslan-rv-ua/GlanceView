#include <array>
#include <cstdint>
#include <vector>

#include "core/orientation.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

// Stored picture, 3x2:  1 2 3
//                       4 5 6
bool uprightIs(unsigned int orientation, const std::array<std::uint32_t, 6>& expected) {
    constexpr std::array<std::uint32_t, 6> stored{1, 2, 3, 4, 5, 6};
    std::array<std::uint32_t, 6> upright{};
    copyUpright(stored.data(), {3, 2}, orientation, upright.data());
    return upright == expected;
}

}  // namespace

TEST_CASE(orientation_size_swaps_for_quarter_turns) {
    for (unsigned int orientation = 1; orientation <= 4; ++orientation) {
        CHECK((orientedSize({3, 2}, orientation) == ImageSize{3, 2}));
    }
    for (unsigned int orientation = 5; orientation <= 8; ++orientation) {
        CHECK((orientedSize({3, 2}, orientation) == ImageSize{2, 3}));
    }
}

TEST_CASE(orientation_maps_pixels_without_turn) {
    CHECK(uprightIs(1, {1, 2, 3, 4, 5, 6}));
    CHECK(uprightIs(2, {3, 2, 1, 6, 5, 4}));
    CHECK(uprightIs(3, {6, 5, 4, 3, 2, 1}));
    CHECK(uprightIs(4, {4, 5, 6, 1, 2, 3}));
}

TEST_CASE(orientation_maps_pixels_with_quarter_turn) {
    CHECK(uprightIs(5, {1, 4, 2, 5, 3, 6}));
    CHECK(uprightIs(6, {4, 1, 5, 2, 6, 3}));
    CHECK(uprightIs(7, {6, 3, 5, 2, 4, 1}));
    CHECK(uprightIs(8, {3, 6, 2, 5, 1, 4}));
}

TEST_CASE(orientation_invalid_value_counts_as_upright) {
    CHECK(uprightIs(0, {1, 2, 3, 4, 5, 6}));
    CHECK(uprightIs(9, {1, 2, 3, 4, 5, 6}));
}

TEST_CASE(orientation_turns_images_larger_than_one_block) {
    constexpr std::uint32_t width = 70;
    constexpr std::uint32_t height = 45;
    std::vector<std::uint32_t> stored(width * height);
    for (std::uint32_t i = 0; i < width * height; ++i) {
        stored[i] = i;
    }
    std::vector<std::uint32_t> upright(width * height);
    copyUpright(stored.data(), {width, height}, 6, upright.data());
    bool correct = true;
    for (std::uint32_t y = 0; y < height; ++y) {
        for (std::uint32_t x = 0; x < width; ++x) {
            correct = correct && upright[x * height + (height - 1 - y)] == y * width + x;
        }
    }
    CHECK(correct);
}
