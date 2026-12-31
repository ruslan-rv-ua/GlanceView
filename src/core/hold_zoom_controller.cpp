#include "core/hold_zoom_controller.h"

#include "core/viewport.h"

namespace glanceview {

void HoldZoomController::press(POINT cursor, double fitScale) {
    loupe_ = Loupe{loupeStartScale(fitScale, zoomFactor_), cursor};
}

bool HoldZoomController::move(POINT cursor) {
    if (!loupe_ || (loupe_->cursor.x == cursor.x && loupe_->cursor.y == cursor.y)) {
        return false;
    }
    loupe_->cursor = cursor;
    return true;
}

bool HoldZoomController::wheel(int steps, double fitScale) {
    if (!loupe_) {
        return false;
    }
    const double before = loupe_->scale;
    loupe_->scale = loupeScaleAfterWheel(before, steps, fitScale);
    return loupe_->scale != before;
}

void HoldZoomController::anotherImage(double fitScale) {
    if (loupe_) {
        loupe_->scale = loupeStartScale(fitScale, zoomFactor_);
    }
}

bool HoldZoomController::end() {
    const bool wasHolding = isHolding();
    loupe_.reset();
    return wasHolding;
}

Command HoldZoomController::filter(Command command) {
    if (!isHolding()) {
        return command;
    }
    switch (command) {
        case Command::Exit:
        case Command::ToggleHud:
            return command;
        case Command::ToggleFullscreen:
            end();
            return command;
        default:
            return Command::None;
    }
}

}  // namespace glanceview
