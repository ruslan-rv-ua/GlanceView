#pragma once

#include <windows.h>

#include <cstdlib>
#include <memory>
#include <optional>
#include <string>

#include "core/command_map.h"
#include "core/config_saver.h"
#include "core/decode_worker.h"
#include "core/hold_zoom_controller.h"
#include "core/hud_text.h"
#include "core/viewport.h"
#include "core/wheel_accumulator.h"
#include "ui/d2d_renderer.h"

namespace glanceview {

struct WindowOptions {
    bool fullscreen = true;
    COLORREF backgroundColor = RGB(0x10, 0x10, 0x10);
    bool upscaleSmallImages = false;
    bool loopFolder = true;
    bool showHud = true;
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

struct IconDeleter {
    using pointer = HICON;
    void operator()(HICON icon) const { DestroyIcon(icon); }
};
using UniqueIcon = std::unique_ptr<HICON, IconDeleter>;

class AppWindow {
public:
    // The saver keeps the choices made with keys for the next start. It must outlive the window.
    explicit AppWindow(ConfigSaver& saver) : saver_(saver) {}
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

    // The current image, or the message that it cannot be opened, is the content of the screen now.
    void rememberShown();
    std::optional<FolderPosition> currentPosition() const;  // empty until the folder is scanned
    std::wstring hud(std::optional<double> zoomScale = {}) const;  // empty when it is switched off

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
    void updateIcons();  // loads the icons in the sizes for the DPI of the window

    void restartCursorTimer();
    void hideCursor();
    void showCursor();

    ConfigSaver& saver_;
    HWND window_ = nullptr;
    UniqueIcon largeIcon_;  // Alt+Tab and the taskbar
    UniqueIcon smallIcon_;  // title bar
    WindowOptions options_;
    bool fullscreen_ = true;
    bool minimized_ = false;
    bool showHud_ = true;
    bool cursorHidden_ = false;
    POINT lastCursor_{};
    bool hasSavedPlacement_ = false;
    WINDOWPLACEMENT savedPlacement_{};  // windowed position while fullscreen
    std::unique_ptr<DecodeWorker> worker_;  // from the first open() until the window is destroyed

    std::wstring target_;  // as passed to open()
    FolderList list_;      // only the opened file until the folder has been scanned
    bool folderScanned_ = false;
    WheelAccumulator wheel_;
    HoldZoomController hold_{options_.zoomFactor};  // a hold starts only on Screen::Image
    Screen screen_ = Screen::Loading;
    Screen visibleScreen_ = Screen::Loading;
    ImageSize originalSize_;      // of the image on Screen::Image; the base of all geometry
    bool imageComplete_ = false;  // no better version of it follows
    bool imageReduced_ = false;   // above the texture limit of the GPU
    // What is on the screen. While the next image is loading, list_ already stands on that one.
    std::wstring shownPath_;
    std::optional<FolderPosition> shownPosition_;
    std::wstring message_;        // on Screen::CannotOpen and Screen::NoImages
    D2dRenderer renderer_;
    int lostDevices_ = 0;  // in a row, without a finished screen between them
    int exitCode_ = EXIT_SUCCESS;
};

}  // namespace glanceview
