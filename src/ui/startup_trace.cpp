#include "ui/startup_trace.h"

#include <memory>

namespace glanceview {
namespace {

struct HandleCloser {
    void operator()(HANDLE handle) const { CloseHandle(handle); }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

ULONGLONG toTicks(const FILETIME& time) {
    return (static_cast<ULONGLONG>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

const char* dpiAwarenessName(HWND window) {
    const DPI_AWARENESS_CONTEXT context = GetWindowDpiAwarenessContext(window);
    if (AreDpiAwarenessContextsEqual(context, DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) {
        return "PerMonitorV2";
    }
    switch (GetAwarenessFromDpiAwarenessContext(context)) {
        case DPI_AWARENESS_PER_MONITOR_AWARE:
            return "PerMonitor";
        case DPI_AWARENESS_SYSTEM_AWARE:
            return "System";
        default:
            return "Unaware";
    }
}

}  // namespace

LONGLONG microsecondsSinceProcessStart() {
    FILETIME created{}, exited{}, kernel{}, user{}, now{};
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        return -1;
    }
    GetSystemTimePreciseAsFileTime(&now);
    return static_cast<LONGLONG>(toTicks(now) - toTicks(created)) / 10;
}

HRESULT writeStartupTrace(const std::wstring& path, HWND window, const StartupTimes& times) {
    std::string text = "T_window_us=" + std::to_string(times.window);
    if (times.image) {
        text += "\nT_image_us=" + std::to_string(*times.image);
    }
    text += "\ndpi_awareness=";
    text += dpiAwarenessName(window);
    text += "\n";

    const HANDLE raw = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
    if (raw == INVALID_HANDLE_VALUE) {
        return HRESULT_FROM_WIN32(GetLastError());
    }
    const UniqueHandle file(raw);
    DWORD written = 0;
    if (!WriteFile(file.get(), text.data(), static_cast<DWORD>(text.size()), &written, nullptr)) {
        return HRESULT_FROM_WIN32(GetLastError());
    }
    return S_OK;
}

}  // namespace glanceview
