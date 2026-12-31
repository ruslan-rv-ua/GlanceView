#include "core/wheel_accumulator.h"
#include "test_runner.h"

using namespace glanceview;

TEST_CASE(wheel_one_notch_is_one_step) {
    WheelAccumulator wheel;
    CHECK(wheel.add(120) == 1);
    CHECK(wheel.add(120) == 1);
    CHECK(wheel.add(-120) == -1);
    CHECK(wheel.add(-120) == -1);
}

TEST_CASE(wheel_small_deltas_are_summed) {
    WheelAccumulator wheel;
    CHECK(wheel.add(40) == 0);
    CHECK(wheel.add(40) == 0);
    CHECK(wheel.add(40) == 1);
    CHECK(wheel.add(119) == 0);
    CHECK(wheel.add(1) == 1);
}

TEST_CASE(wheel_small_deltas_are_summed_downwards) {
    WheelAccumulator wheel;
    CHECK(wheel.add(-50) == 0);
    CHECK(wheel.add(-50) == 0);
    CHECK(wheel.add(-50) == -1);
    CHECK(wheel.add(-89) == 0);
    CHECK(wheel.add(-1) == -1);
}

TEST_CASE(wheel_large_delta_gives_several_steps_and_keeps_the_rest) {
    WheelAccumulator wheel;
    CHECK(wheel.add(300) == 2);
    CHECK(wheel.add(60) == 1);
    CHECK(wheel.add(-300) == -2);
    CHECK(wheel.add(-60) == -1);
}

TEST_CASE(wheel_change_of_direction_drops_the_remainder) {
    WheelAccumulator wheel;
    CHECK(wheel.add(100) == 0);
    CHECK(wheel.add(-30) == 0);
    CHECK(wheel.add(-90) == -1);
    CHECK(wheel.add(-100) == 0);
    CHECK(wheel.add(30) == 0);
    CHECK(wheel.add(90) == 1);
}

TEST_CASE(wheel_zero_delta_changes_nothing) {
    WheelAccumulator wheel;
    CHECK(wheel.add(0) == 0);
    CHECK(wheel.add(-100) == 0);
    CHECK(wheel.add(0) == 0);
    CHECK(wheel.add(-20) == -1);
}

// The wheel changes its meaning when a hold starts or ends.
TEST_CASE(wheel_reset_drops_the_remainder) {
    WheelAccumulator wheel;
    CHECK(wheel.add(100) == 0);
    wheel.reset();
    CHECK(wheel.add(100) == 0);
    CHECK(wheel.add(20) == 1);
}
