#pragma once

#include <windows.h>

namespace glanceview {

// Windowed mode at first use: 80% of the work area, centered.
RECT initialWindowRect(const RECT& workArea);

// Returns the window unchanged while its title bar can be reached with the mouse.
// Otherwise moves it into the work area, shrinking it if it does not fit.
RECT keepReachable(const RECT& window, const RECT& workArea, int titleHeight);

}  // namespace glanceview
