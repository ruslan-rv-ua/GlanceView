#include "ui/app_window.h"

#include <cstdint>

#include "core/command_map.h"
#include "core/window_geometry.h"

namespace glanceview {
namespace {

constexpr wchar_t kClassName[] = L"GlanceViewWindow";
constexpr wchar_t kTitle[] = L"GlanceView";
constexpr UINT_PTR kCursorTimer = 1;
constexpr DWORD kFullscreenStyle = WS_POPUP;
constexpr DWORD kWindowedStyle = WS_OVERLAPPEDWINDOW;

// Results of the worker thread. lParam is a pointer to the result, and the window owns it.
constexpr UINT WM_APP_DECODED = WM_APP + 1;       // DecodedImage
constexpr UINT WM_APP_FOLDER_READY = WM_APP + 2;  // ScannedFolder

// The texture limit of Direct3D 11. TASK-3 replaces it with the real limit of the GPU.
constexpr std::uint32_t kSideLimit = 16384;

MONITORINFO monitorInfo(HMONITOR monitor) {
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(monitor, &info);
    return info;
}

HMONITOR chooseMonitor(HWND previousForeground) {
    // The desktop window spans all monitors, so it does not tell where the user is looking.
    if (previousForeground && previousForeground != GetShellWindow()) {
        if (HMONITOR monitor = MonitorFromWindow(previousForeground, MONITOR_DEFAULTTONULL)) {
            return monitor;
        }
    }
    POINT cursor{};
    if (GetCursorPos(&cursor)) {
        if (HMONITOR monitor = MonitorFromPoint(cursor, MONITOR_DEFAULTTONULL)) {
            return monitor;
        }
    }
    return MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
}

bool isKeyDown(int virtualKey) {
    return (GetKeyState(virtualKey) & 0x8000) != 0;
}

// Runs on the worker thread. If posting fails, the result stays with the worker, which frees it.
template <typename Result>
void post(HWND window, UINT message, std::unique_ptr<Result>& result) {
    if (PostMessageW(window, message, 0, reinterpret_cast<LPARAM>(result.get()))) {
        static_cast<void>(result.release());
    }
}

}  // namespace

AppWindow::~AppWindow() {
    if (window_) {
        // The program stops because of an error, and a message box may still dispatch messages.
        SetWindowLongPtrW(window_, GWLP_USERDATA, 0);
        DestroyWindow(window_);
    }
}

HRESULT AppWindow::create(HINSTANCE instance, HWND previousForeground,
                          const WindowOptions& options) {
    options_ = options;
    fullscreen_ = options.fullscreen;
    GetCursorPos(&lastCursor_);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    // Owned by the window class; Windows deletes it together with the class.
    windowClass.hbrBackground = CreateSolidBrush(options.backgroundColor);
    windowClass.lpszClassName = kClassName;
    if (!RegisterClassExW(&windowClass)) {
        return HRESULT_FROM_WIN32(GetLastError());
    }

    const MONITORINFO info = monitorInfo(chooseMonitor(previousForeground));
    const RECT rect = fullscreen_ ? info.rcMonitor : initialWindowRect(info.rcWork);
    if (!CreateWindowExW(0, kClassName, kTitle, fullscreen_ ? kFullscreenStyle : kWindowedStyle,
                         rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
                         nullptr, nullptr, instance, this)) {
        return HRESULT_FROM_WIN32(GetLastError());
    }
    return S_OK;
}

void AppWindow::show() {
    ShowWindow(window_, SW_SHOWNORMAL);
    SetForegroundWindow(window_);
    UpdateWindow(window_);
    GdiFlush();
    restartCursorTimer();
}

void AppWindow::open(const std::wstring& target) {
    if (!worker_) {
        worker_ = std::make_unique<DecodeWorker>(WorkerCallbacks{
            [window = window_](std::unique_ptr<DecodedImage>& image) {
                post(window, WM_APP_DECODED, image);
            },
            [window = window_](std::unique_ptr<ScannedFolder>& folder) {
                post(window, WM_APP_FOLDER_READY, folder);
            }});
    }
    RECT client{};
    GetClientRect(window_, &client);
    const ImageSize size{static_cast<std::uint32_t>(client.right),
                         static_cast<std::uint32_t>(client.bottom)};
    worker_->open(target, {.fitInto = size, .sideLimit = kSideLimit});
}

LRESULT CALLBACK AppWindow::windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        auto* self = static_cast<AppWindow*>(create->lpCreateParams);
        self->window_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }

    auto* self = reinterpret_cast<AppWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (self) {
        try {
            return self->handleMessage(message, wParam, lParam);
        } catch (...) {
            // No exception may leave a window procedure (decision-7).
            OutputDebugStringW(L"GlanceView: exception in the window procedure\n");
        }
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT AppWindow::handleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if (onKeyDown(wParam, lParam)) {
                return 0;
            }
            break;

        case WM_SYSCHAR:
            // Alt+Enter was handled as a key; passing it on would beep.
            if (wParam == VK_RETURN) {
                return 0;
            }
            break;

        case WM_SYSCOMMAND:
            // A lone Alt (also the one left over from Alt+Enter) must not open the menu loop.
            // Alt+Space arrives with a character in lParam and still works.
            if ((wParam & 0xFFF0) == SC_KEYMENU && lParam == 0) {
                return 0;
            }
            break;

        case WM_MOUSEMOVE:
            onMouseMove();
            return 0;

        case WM_SETCURSOR:
            if (cursorHidden_ && LOWORD(lParam) == HTCLIENT) {
                SetCursor(nullptr);
                return TRUE;
            }
            break;

        case WM_TIMER:
            if (wParam == kCursorTimer) {
                hideCursor();
                return 0;
            }
            break;

        case WM_SIZE:
            // The displays may have changed while the window was minimized.
            if (minimized_ && wParam != SIZE_MINIMIZED && fullscreen_) {
                minimized_ = false;
                fitToMonitor(MonitorFromWindow(window_, MONITOR_DEFAULTTONEAREST));
            }
            minimized_ = wParam == SIZE_MINIMIZED;
            return 0;

        case WM_DPICHANGED:
            onDpiChanged(*reinterpret_cast<const RECT*>(lParam));
            return 0;

        case WM_DISPLAYCHANGE:
            onDisplayChanged();
            return 0;

        case WM_APP_DECODED:
            onDecoded(std::unique_ptr<DecodedImage>(reinterpret_cast<DecodedImage*>(lParam)));
            return 0;

        case WM_APP_FOLDER_READY:
            onFolderReady(std::unique_ptr<ScannedFolder>(reinterpret_cast<ScannedFolder*>(lParam)));
            return 0;

        case WM_DESTROY:
            // The handle may soon belong to another window, so nothing may be posted to it.
            worker_.reset();
            PostQuitMessage(0);
            return 0;

        case WM_NCDESTROY: {
            const HWND window = window_;
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            window_ = nullptr;
            return DefWindowProcW(window, message, wParam, lParam);
        }
    }
    return DefWindowProcW(window_, message, wParam, lParam);
}

bool AppWindow::onKeyDown(WPARAM virtualKey, LPARAM flags) {
    if (virtualKey == VK_F10) {
        return true;  // DefWindowProc would open the menu loop
    }

    const KeyModifiers modifiers{isKeyDown(VK_MENU), isKeyDown(VK_CONTROL), isKeyDown(VK_SHIFT)};
    const bool isRepeat = (HIWORD(flags) & KF_REPEAT) != 0;

    switch (mapKey(static_cast<unsigned int>(virtualKey), modifiers)) {
        case Command::Exit:
            DestroyWindow(window_);
            return true;
        case Command::ToggleFullscreen:
            if (!isRepeat) {
                toggleFullscreen();
            }
            return true;
        case Command::None:
            break;
    }
    return false;
}

void AppWindow::toggleFullscreen() {
    if (fullscreen_) {
        const HMONITOR monitor = MonitorFromWindow(window_, MONITOR_DEFAULTTONEAREST);
        fullscreen_ = false;
        SetWindowLongPtrW(window_, GWL_STYLE, kWindowedStyle | WS_VISIBLE);
        if (hasSavedPlacement_) {
            SetWindowPlacement(window_, &savedPlacement_);
            SetWindowPos(window_, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
            moveBackIfUnreachable();
        } else {
            const RECT rect = initialWindowRect(monitorInfo(monitor).rcWork);
            SetWindowPos(window_, nullptr, rect.left, rect.top, rect.right - rect.left,
                         rect.bottom - rect.top, SWP_NOZORDER | SWP_FRAMECHANGED);
        }
        KillTimer(window_, kCursorTimer);
        showCursor();
        return;
    }

    const HMONITOR monitor = MonitorFromWindow(window_, MONITOR_DEFAULTTONEAREST);
    savedPlacement_.length = sizeof(savedPlacement_);
    hasSavedPlacement_ = GetWindowPlacement(window_, &savedPlacement_) != FALSE;
    fullscreen_ = true;
    SetWindowLongPtrW(window_, GWL_STYLE, kFullscreenStyle | WS_VISIBLE);
    fitToMonitor(monitor);
    restartCursorTimer();
}

void AppWindow::fitToMonitor(HMONITOR monitor) {
    const RECT rect = monitorInfo(monitor).rcMonitor;
    SetWindowPos(window_, nullptr, rect.left, rect.top, rect.right - rect.left,
                 rect.bottom - rect.top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

void AppWindow::onDpiChanged(const RECT& suggested) {
    if (fullscreen_) {
        // The suggested rectangle is scaled, but fullscreen must match the monitor exactly.
        fitToMonitor(MonitorFromRect(&suggested, MONITOR_DEFAULTTONEAREST));
        return;
    }
    SetWindowPos(window_, nullptr, suggested.left, suggested.top, suggested.right - suggested.left,
                 suggested.bottom - suggested.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

void AppWindow::onDisplayChanged() {
    if (IsIconic(window_)) {
        return;  // handled when the window is restored
    }
    if (fullscreen_) {
        fitToMonitor(MonitorFromWindow(window_, MONITOR_DEFAULTTONEAREST));
    } else {
        moveBackIfUnreachable();
    }
}

void AppWindow::onDecoded(std::unique_ptr<DecodedImage> image) {
    if (!worker_ || !worker_->isCurrent(*image)) {
        return;
    }
    // TASK-3 draws the image here.
}

void AppWindow::onFolderReady(std::unique_ptr<ScannedFolder> folder) {
    if (!worker_ || !worker_->isCurrent(*folder)) {
        return;
    }
    // TASK-3 keeps the list here.
}

void AppWindow::moveBackIfUnreachable() {
    RECT rect{};
    if (IsIconic(window_) || IsZoomed(window_) || !GetWindowRect(window_, &rect)) {
        return;
    }
    const RECT workArea =
        monitorInfo(MonitorFromRect(&rect, MONITOR_DEFAULTTONEAREST)).rcWork;
    const int titleHeight = GetSystemMetricsForDpi(SM_CYCAPTION, GetDpiForWindow(window_));
    const RECT moved = keepReachable(rect, workArea, titleHeight);
    if (!EqualRect(&moved, &rect)) {
        SetWindowPos(window_, nullptr, moved.left, moved.top, moved.right - moved.left,
                     moved.bottom - moved.top, SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

void AppWindow::onMouseMove() {
    // Windows also sends WM_MOUSEMOVE when only the window changed, not the cursor.
    POINT cursor{};
    if (!GetCursorPos(&cursor) || (cursor.x == lastCursor_.x && cursor.y == lastCursor_.y)) {
        return;
    }
    lastCursor_ = cursor;
    showCursor();
    restartCursorTimer();
}

void AppWindow::restartCursorTimer() {
    if (fullscreen_ && options_.cursorHideMilliseconds > 0) {
        SetTimer(window_, kCursorTimer, options_.cursorHideMilliseconds, nullptr);
    }
}

void AppWindow::hideCursor() {
    KillTimer(window_, kCursorTimer);
    cursorHidden_ = true;
    POINT cursor{};
    if (GetCursorPos(&cursor) && WindowFromPoint(cursor) == window_) {
        SetCursor(nullptr);
    }
}

void AppWindow::showCursor() {
    if (cursorHidden_) {
        cursorHidden_ = false;
        SetCursor(LoadCursorW(nullptr, IDC_ARROW));
    }
}

}  // namespace glanceview
