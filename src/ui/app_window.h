#pragma once

#include <windows.h>

#include <cstdlib>
#include <memory>
#include <string>

#include "core/command_map.h"
#include "core/decode_worker.h"
#include "core/hold_zoom_controller.h"
#include "core/viewport.h"
#include "core/wheel_accumulator.h"
#include "ui/d2d_renderer.h"

namespace glanceview {

struct WindowOptions {
    bool fullscreen = true;
    COLORREF backgroundColor = RGB(0x10, 0x10, 0x10);
    bool upscaleSmallImages = false;
    bool loopFolder = true;
    double zoomFactor = 3.0;
    UINT cursorHideMilliseconds = 2500;  // 0 = never hide
};

// What the window shows.
enum class Screen {
    Loading,  // only the background
    Image,
    CannotOpen,
    NoImages,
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
    // Without a target the window says that there are no images.
    void open(const std::wstring& target);

    // Prepares Direct2D. Until then the window shows only the background.
    HRESULT initializeRenderer();

    HWND handle() const { return window_; }

    // What the user sees now. Loading until Direct2D has drawn something else.
    Screen visibleScreen() const { return visibleScreen_; }

private:
    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    bool onKeyDown(WPARAM virtualKey, LPARAM flags);
    void onMouseWheel(int delta, WORD keys);
    void onLeftButtonDown(POINT cursor);
    void onMouseMove(POINT position);
    void onDpiChanged(const RECT& suggested);
    void onDisplayChanged();
    void onDecoded(std::unique_ptr<DecodedImage> image);
    void onFolderReady(std::unique_ptr<ScannedFolder> folder);
    void onResized();

    ImageSize clientSize() const;
    DecodeOptions decodeOptions() const;
    std::wstring currentPath() const;
    void requestCurrentImage();

    // Moves in the folder and loads the image that becomes the current one. Until its result
    // arrives, the screen keeps the previous image or message.
    void navigate(Command command, int steps = 1);

    void endHold();    // returns from the loupe to the fit view, if there is a hold
    void leaveHold();  // after hold_ has ended: capture, cursor, wheel

    ImagePlace fitPlace() const;
    void showCannotOpen(const std::wstring& path);
    void showNoImages();
    void redraw();
    void paint();
    HRESULT draw(ImageSize client);
    void onRendererError(HRESULT error);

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

    std::wstring target_;  // as passed to open()
    FolderList list_;      // only the opened file until the folder has been scanned
    WheelAccumulator wheel_;
    HoldZoomController hold_{options_.zoomFactor};  // a hold starts only on Screen::Image
    Screen screen_ = Screen::Loading;
    Screen visibleScreen_ = Screen::Loading;
    ImageSize originalSize_;      // of the image on Screen::Image; the base of all geometry
    bool imageComplete_ = false;  // no better version of it follows
    std::wstring message_;        // on Screen::CannotOpen and Screen::NoImages
    D2dRenderer renderer_;
    int lostDevices_ = 0;  // in a row, without a finished screen between them
    int exitCode_ = EXIT_SUCCESS;
};

}  // namespace glanceview
