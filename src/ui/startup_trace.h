#pragma once

#include <windows.h>

#include <string>

namespace glanceview {

// Microseconds since this process was created; -1 if unknown.
LONGLONG microsecondsSinceProcessStart();

// Writes the time marks of doc-1 §2 and the DPI awareness of the window as key=value lines.
// Times are whole microseconds: std::to_chars for floating point would add about 200 KB.
HRESULT writeStartupTrace(const std::wstring& path, HWND window, LONGLONG windowMicroseconds);

}  // namespace glanceview
