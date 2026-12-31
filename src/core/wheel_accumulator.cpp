#include "core/wheel_accumulator.h"

#include <windows.h>

namespace glanceview {

int WheelAccumulator::add(int delta) {
    if ((delta > 0 && remainder_ < 0) || (delta < 0 && remainder_ > 0)) {
        remainder_ = 0;
    }
    remainder_ += delta;
    const int steps = remainder_ / WHEEL_DELTA;
    remainder_ %= WHEEL_DELTA;
    return steps;
}

}  // namespace glanceview
