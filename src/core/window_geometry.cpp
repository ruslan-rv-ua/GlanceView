#include "core/window_geometry.h"

#include <algorithm>

namespace glanceview {

RECT initialWindowRect(const RECT& workArea) {
    const LONG workWidth = workArea.right - workArea.left;
    const LONG workHeight = workArea.bottom - workArea.top;
    const LONG width = workWidth * 8 / 10;
    const LONG height = workHeight * 8 / 10;
    const LONG left = workArea.left + (workWidth - width) / 2;
    const LONG top = workArea.top + (workHeight - height) / 2;
    return {left, top, left + width, top + height};
}

RECT keepReachable(const RECT& window, const RECT& workArea, int titleHeight) {
    const LONG width = window.right - window.left;
    const LONG height = window.bottom - window.top;

    // Enough of the title bar to grab, clear of the system menu and the buttons.
    const LONG neededWidth = std::min<LONG>(width, titleHeight * 6L);
    const LONG visibleWidth =
        std::min(window.right, workArea.right) - std::max(window.left, workArea.left);
    const bool titleVisible = visibleWidth >= neededWidth && window.top >= workArea.top &&
                              window.top + titleHeight <= workArea.bottom;
    if (titleVisible) {
        return window;
    }

    const LONG newWidth = std::min(width, workArea.right - workArea.left);
    const LONG newHeight = std::min(height, workArea.bottom - workArea.top);
    const LONG left = std::clamp(window.left, workArea.left, workArea.right - newWidth);
    const LONG top = std::clamp(window.top, workArea.top, workArea.bottom - newHeight);
    return {left, top, left + newWidth, top + newHeight};
}

}  // namespace glanceview
