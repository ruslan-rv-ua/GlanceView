#pragma once

namespace glanceview {

// Turns wheel deltas into whole steps. Touchpads and high-resolution wheels send many small deltas.
class WheelAccumulator {
public:
    // Returns the completed steps: positive for wheel up, negative for wheel down.
    // What is left counts for the next call, but only in the same direction.
    int add(int delta);

    // Forgets what is left. Call it when the wheel starts to mean something else.
    void reset() { remainder_ = 0; }

private:
    int remainder_ = 0;
};

}  // namespace glanceview
