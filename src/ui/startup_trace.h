#pragma once

#include <windows.h>

#include <optional>
#include <string>

namespace glanceview {

// Microseconds since this process was created; -1 if unknown.
LONGLONG microsecondsSinceProcessStart();

// The time marks of doc-1 §2 in microseconds since the process was created.
// Whole numbers: std::to_chars for floating point would add about 200 KB.
struct StartupTimes {
    LONGLONG window = 0;
    std::optional<LONGLONG> image{};  // missing when no image was opened
};

// Writes the time marks and the DPI awareness of the window as key=value lines.
HRESULT writeStartupTrace(const std::wstring& path, HWND window, const StartupTimes& times);

}  // namespace glanceview
