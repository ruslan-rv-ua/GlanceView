#pragma once

#include <windows.h>

#include <memory>
#include <string>

#include "core/decode_worker.h"

namespace glanceview {

struct WindowOptions {
    bool fullscreen = true;
    COLORREF backgroundColor = RGB(0x10, 0x10, 0x10);
    UINT cursorHideMilliseconds = 2500;  // 0 = never hide
};

class AppWindow {
public:
    AppWindow() = default;
    ~AppWindow();
    AppWindow(const AppWindow&) = delete;
    AppWindow& operator=(const AppWindow&) = delete;

    // previousForeground is the window that was active at launch; it decides the monitor.
    HRESULT create(HINSTANCE instance, HWND previousForeground, const WindowOptions& options);

    // Shows the window filled with the background color; returns when the fill is done.
    void show();

    // Starts loading a file or a folder in the background; returns at once.
    void open(const std::wstring& target);

    HWND handle() const { return window_; }

private:
    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    bool onKeyDown(WPARAM virtualKey, LPARAM flags);
    void onMouseMove();
    void onDpiChanged(const RECT& suggested);
    void onDisplayChanged();
    void onDecoded(std::unique_ptr<DecodedImage> image);
    void onFolderReady(std::unique_ptr<ScannedFolder> folder);

    void toggleFullscreen();
    void fitToMonitor(HMONITOR monitor);
    void moveBackIfUnreachable();

    void restartCursorTimer();
    void hideCursor();
    void showCursor();

    HWND window_ = nullptr;
    WindowOptions options_;
    bool fullscreen_ = true;
    bool minimized_ = false;
    bool cursorHidden_ = false;
    POINT lastCursor_{};
    bool hasSavedPlacement_ = false;
    WINDOWPLACEMENT savedPlacement_{};  // windowed position while fullscreen
    std::unique_ptr<DecodeWorker> worker_;  // from the first open() until the window is destroyed
};

}  // namespace glanceview
