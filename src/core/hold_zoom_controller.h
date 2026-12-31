#pragma once

#include <windows.h>

#include <optional>

#include "core/command_map.h"

namespace glanceview {

// The loupe as a state machine: events in, view state out (doc-2 §4.3). It knows no windows.
// Every fitScale is the scale of the fit view of the image that is on the screen.
class HoldZoomController {
public:
    struct Loupe {
        double scale;
        POINT cursor;  // in the client area; may be outside of it, because the mouse is captured
    };

    explicit HoldZoomController(double zoomFactor) : zoomFactor_(zoomFactor) {}

    // What to show: the loupe, or the fit view when empty.
    const std::optional<Loupe>& loupe() const { return loupe_; }
    bool isHolding() const { return loupe_.has_value(); }

    // The left button goes down on an image.
    void press(POINT cursor, double fitScale);

    // These return true when the view has changed. Without a hold they do nothing.
    bool move(POINT cursor);
    bool wheel(int steps, double fitScale);

    // The image on the screen was replaced by another one, not by a better version of itself.
    void anotherImage(double fitScale);

    // Release, lost capture or lost focus. One hold may get several of them, in any order.
    // Returns true when the hold ends now.
    bool end();

    // What is left of a command: during a hold most of them are ignored (Command::None), and
    // switching to fullscreen and back ends it.
    Command filter(Command command);
    bool ignoresRightButton() const { return isHolding(); }

private:
    double zoomFactor_;
    std::optional<Loupe> loupe_;
};

}  // namespace glanceview
