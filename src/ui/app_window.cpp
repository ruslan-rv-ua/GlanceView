#include "ui/app_window.h"

#include <windowsx.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <variant>

#include "core/window_geometry.h"

namespace glanceview {
namespace {

constexpr wchar_t kClassName[] = L"GlanceViewWindow";
constexpr wchar_t kTitle[] = L"GlanceView";
constexpr WORD kIconResource = 1;  // in glanceview.rc
constexpr UINT_PTR kCursorTimer = 1;
constexpr DWORD kFullscreenStyle = WS_POPUP;
constexpr DWORD kWindowedStyle = WS_OVERLAPPEDWINDOW;

// Results of the worker thread. lParam is a pointer to the result, and the window owns it.
constexpr UINT WM_APP_DECODED = WM_APP + 1;       // DecodedImage
constexpr UINT WM_APP_FOLDER_READY = WM_APP + 2;  // ScannedFolder

// The texture limit of Direct3D 11 hardware, used until Direct2D reports the real one.
constexpr std::uint32_t kExpectedSideLimit = 16384;

// An image that breaks the graphics device every time must not be loaded forever.
constexpr int kMaxLostDevices = 3;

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

// The mouse position in the client area. Negative on the left of a captured window.
POINT cursorFrom(LPARAM lParam) {
    return {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
}

// The version of the program icon for one system size, such as SM_CXICON. Empty if it fails.
UniqueIcon loadProgramIcon(int widthMetric, int heightMetric, UINT dpi) {
    return UniqueIcon(static_cast<HICON>(LoadImageW(
        GetModuleHandleW(nullptr), MAKEINTRESOURCEW(kIconResource), IMAGE_ICON,
        GetSystemMetricsForDpi(widthMetric, dpi), GetSystemMetricsForDpi(heightMetric, dpi),
        LR_DEFAULTCOLOR)));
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
    showHud_ = options.showHud;
    hold_ = HoldZoomController(options.zoomFactor);
    GetCursorPos(&lastCursor_);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    // Shared, so nobody deletes it. updateIcons() gives the window icons that fit its monitor.
    windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(kIconResource));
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
    updateIcons();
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
    target_ = target;
    list_ = listOpenedFile(target);
    folderScanned_ = false;
    shownPosition_.reset();
    if (target.empty()) {
        showNoImages();
        return;
    }
    screen_ = Screen::Loading;
    if (!worker_) {
        worker_ = std::make_unique<DecodeWorker>(WorkerCallbacks{
            [window = window_](std::unique_ptr<DecodedImage>& image) {
                post(window, WM_APP_DECODED, image);
            },
            [window = window_](std::unique_ptr<ScannedFolder>& folder) {
                post(window, WM_APP_FOLDER_READY, folder);
            }});
    }
    worker_->open(target, decodeOptions());
}

HRESULT AppWindow::initializeRenderer() {
    const HRESULT result = renderer_.initialize(window_, options_.backgroundColor);
    if (FAILED(result)) {
        return result;
    }
    // The worker started with the expected limit, because it must not wait for Direct2D.
    if (worker_ && renderer_.maxImageSide() < kExpectedSideLimit) {
        worker_->open(target_, decodeOptions());
    }
    if (screen_ != Screen::Loading) {
        redraw();
    } else if (showHud_) {
        renderer_.prepareHud();  // the worker is still decoding, so this delays nothing
    }
    return S_OK;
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

        case WM_MOUSEWHEEL:  // WM_MOUSEHWHEEL, the horizontal one, is ignored
            onMouseWheel(GET_WHEEL_DELTA_WPARAM(wParam), GET_KEYSTATE_WPARAM(wParam));
            return 0;

        case WM_MOUSEMOVE:
            onMouseMove(cursorFrom(lParam));
            return 0;

        // The class has no CS_DBLCLKS: every press arrives here at once, also a quick second one.
        case WM_LBUTTONDOWN:
            onLeftButtonDown(cursorFrom(lParam));
            return 0;

        case WM_LBUTTONUP:
        case WM_CAPTURECHANGED:
        case WM_KILLFOCUS:
            endHold();
            return 0;

        case WM_CANCELMODE:
            endHold();
            break;

        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
            if (hold_.ignoresRightButton()) {
                return 0;
            }
            break;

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
            onResized();
            return 0;

        case WM_ERASEBKGND:
            // Direct2D draws the whole area; filling it before that would flicker.
            if (renderer_.isReady()) {
                return 1;
            }
            break;

        case WM_PAINT:
            if (renderer_.isReady()) {
                paint();
                return 0;
            }
            break;

        case WM_DPICHANGED:
            updateIcons();
            onDpiChanged(*reinterpret_cast<const RECT*>(lParam));
            redraw();  // the text has another size now, even if the window has not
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
            PostQuitMessage(exitCode_);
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

    const Command command = mapKey(static_cast<unsigned int>(virtualKey), modifiers);
    if (isRepeat && (command == Command::ToggleFullscreen || command == Command::ToggleHud)) {
        return true;
    }
    const bool wasHolding = hold_.isHolding();
    const Command allowed = hold_.filter(command);
    if (wasHolding && !hold_.isHolding()) {
        leaveHold();
    }
    switch (allowed) {
        case Command::Exit:
            DestroyWindow(window_);
            break;
        case Command::ToggleFullscreen:
            toggleFullscreen();
            saver_.save(kFullscreenKey, fullscreen_);
            break;
        case Command::PreviousImage:
        case Command::NextImage:
        case Command::FirstImage:
        case Command::LastImage:
            navigate(allowed);
            break;
        case Command::ToggleHud:
            showHud_ = !showHud_;
            redraw();
            saver_.save(kShowHudKey, showHud_);
            break;
        case Command::None:
            break;
    }
    return command != Command::None;
}

void AppWindow::onMouseWheel(int delta, WORD keys) {
    // Ctrl+wheel is reserved for zoom (doc-1 §6). Touchpads also send it for a pinch.
    if ((keys & MK_CONTROL) != 0) {
        return;
    }
    const int steps = wheel_.add(delta);
    if (hold_.isHolding()) {
        if (hold_.wheel(steps, fitPlace().scale)) {
            redraw();
        }
        return;
    }
    navigate(steps > 0 ? Command::PreviousImage : Command::NextImage, std::abs(steps));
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
    if (!renderer_.isReady()) {
        return;  // a message box reports that Direct2D does not work, and it dispatches messages
    }
    const auto* data = std::get_if<ImageData>(&image->result);
    const bool isFirst = image->stage == DecodeStage::ScreenSize;
    if (!data) {
        // Without the full resolution the first version stays on the screen.
        if (isFirst) {
            rememberShown();
            showCannotOpen(shownPath_);
        }
        return;
    }
    const HRESULT uploaded = renderer_.setImage(*data);
    if (FAILED(uploaded) && !isFirst && !D2dRenderer::isDeviceLost(uploaded)) {
        return;
    }
    screen_ = Screen::Image;
    originalSize_ = data->originalSize;
    imageComplete_ = image->complete;
    imageReduced_ = data->reduced;
    rememberShown();
    image.reset();  // the pixels are on the GPU now
    if (isFirst) {
        hold_.anotherImage(fitPlace().scale);
    }
    if (FAILED(uploaded)) {
        onRendererError(uploaded);
        return;
    }
    redraw();
}

void AppWindow::onFolderReady(std::unique_ptr<ScannedFolder> folder) {
    if (!worker_ || !worker_->isCurrent(*folder)) {
        return;
    }
    if (auto* list = std::get_if<FolderList>(&folder->result)) {
        list_ = std::move(*list);
        folderScanned_ = true;
        if (list_.empty()) {
            showNoImages();
        } else if (screen_ != Screen::Loading) {
            // Nobody could navigate without the list, so the screen shows its current entry.
            shownPosition_ = currentPosition();
            redraw();
        }
    } else if (screen_ == Screen::Loading) {
        // No image follows when an opened folder cannot be read. The folder of an opened file is
        // read after its image, and then the image stays.
        showCannotOpen(target_);
    }
}

void AppWindow::onResized() {
    if (minimized_ || !renderer_.isReady()) {
        return;
    }
    const HRESULT resized = renderer_.resize(clientSize());
    if (FAILED(resized)) {
        onRendererError(resized);
        return;
    }
    redraw();
}

ImageSize AppWindow::clientSize() const {
    RECT client{};
    GetClientRect(window_, &client);
    return {static_cast<std::uint32_t>(client.right), static_cast<std::uint32_t>(client.bottom)};
}

DecodeOptions AppWindow::decodeOptions() const {
    return {.fitInto = clientSize(),
            .sideLimit = renderer_.isReady() ? renderer_.maxImageSide() : kExpectedSideLimit};
}

std::wstring AppWindow::currentPath() const {
    // A drive that does not exist gives no list entry.
    return list_.empty() ? target_ : list_.currentPath();
}

std::optional<FolderPosition> AppWindow::currentPosition() const {
    if (!folderScanned_) {
        return std::nullopt;
    }
    return FolderPosition{.index = list_.index(), .total = list_.size()};
}

void AppWindow::rememberShown() {
    shownPath_ = currentPath();
    shownPosition_ = currentPosition();
}

std::wstring AppWindow::hud(std::optional<double> zoomScale) const {
    if (!showHud_) {
        return {};
    }
    HudContent content{.position = shownPosition_};
    if (screen_ == Screen::Image) {  // the message on the error screen already has the name
        content.name = displayName(shownPath_);
        content.originalSize = originalSize_;
        content.reduced = imageReduced_;
        content.scale = zoomScale;
    }
    return hudText(content);
}

void AppWindow::requestCurrentImage() {
    screen_ = Screen::Loading;
    worker_->show(currentPath(), decodeOptions());
}

void AppWindow::navigate(Command command, int steps) {
    const std::size_t before = list_.index();
    for (int i = 0; i < steps; ++i) {
        switch (command) {
            case Command::PreviousImage:
                list_.previous(options_.loopFolder);
                break;
            case Command::NextImage:
                list_.next(options_.loopFolder);
                break;
            case Command::FirstImage:
                list_.first();
                break;
            case Command::LastImage:
                list_.last();
                break;
            default:
                return;
        }
    }
    // Always equal until the folder has been scanned: the list has one entry at most.
    if (list_.index() != before) {
        worker_->show(currentPath(), decodeOptions());
    }
}

void AppWindow::onLeftButtonDown(POINT cursor) {
    if (screen_ != Screen::Image) {
        return;  // nothing to enlarge
    }
    SetCapture(window_);  // first, because it reports a lost capture if the last release got lost
    wheel_.reset();
    hold_.press(cursor, fitPlace().scale);
    hideCursor();
    redraw();
}

void AppWindow::endHold() {
    if (hold_.end()) {
        leaveHold();
        redraw();
    }
}

// The hold is over: the mouse works as usual again, and the next paint draws the fit view.
void AppWindow::leaveHold() {
    wheel_.reset();
    showCursor();
    restartCursorTimer();
    if (GetCapture() == window_) {
        ReleaseCapture();
    }
    InvalidateRect(window_, nullptr, FALSE);
}

ImagePlace AppWindow::fitPlace() const {
    return fitView(originalSize_, clientSize(), options_.upscaleSmallImages);
}

void AppWindow::showCannotOpen(const std::wstring& path) {
    screen_ = Screen::CannotOpen;
    message_ = L"Cannot open: " + displayName(path);
    renderer_.clearImage();
    if (hold_.end()) {
        leaveHold();
    }
    redraw();
}

void AppWindow::showNoImages() {
    screen_ = Screen::NoImages;
    message_ = L"No images — Esc to exit";
    renderer_.clearImage();
    redraw();
}

// Draws at once instead of waiting until the message queue is empty.
void AppWindow::redraw() {
    if (window_ && renderer_.isReady()) {
        InvalidateRect(window_, nullptr, FALSE);
        UpdateWindow(window_);
    }
}

void AppWindow::paint() {
    ValidateRect(window_, nullptr);
    const ImageSize client = clientSize();
    if (client.width == 0 || client.height == 0) {
        return;
    }
    const HRESULT result = draw(client);
    if (FAILED(result)) {
        onRendererError(result);
        return;
    }
    visibleScreen_ = screen_;
    if (screen_ != Screen::Loading && (screen_ != Screen::Image || imageComplete_)) {
        lostDevices_ = 0;
    }
}

HRESULT AppWindow::draw(ImageSize client) {
    switch (screen_) {
        case Screen::Image: {
            const ImagePlace fit = fitView(originalSize_, client, options_.upscaleSmallImages);
            const auto& loupe = hold_.loupe();
            if (!loupe) {
                return renderer_.drawImage(fit, hud());
            }
            const ImagePlace enlarged =
                loupeView(originalSize_, client, fit, loupe->scale, loupe->cursor);
            return renderer_.drawImage(enlarged, hud(enlarged.scale));
        }
        case Screen::CannotOpen:
            return renderer_.drawMessage(message_, hud());
        case Screen::NoImages:
            return renderer_.drawMessage(message_);
        case Screen::Loading:
            break;
    }
    return renderer_.drawBackground();
}

void AppWindow::onRendererError(HRESULT error) {
    if (D2dRenderer::isDeviceLost(error)) {
        if (++lostDevices_ <= kMaxLostDevices && SUCCEEDED(renderer_.recreate())) {
            if (screen_ == Screen::Image) {
                requestCurrentImage();  // its pixels were only on the lost device
            }
            InvalidateRect(window_, nullptr, FALSE);
            return;
        }
    } else if (screen_ == Screen::Image) {
        showCannotOpen(shownPath_);  // for example, not enough memory on the GPU
        return;
    }
    exitCode_ = EXIT_FAILURE;
    DestroyWindow(window_);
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

void AppWindow::updateIcons() {
    const UINT dpi = GetDpiForWindow(window_);
    UniqueIcon largeIcon = loadProgramIcon(SM_CXICON, SM_CYICON, dpi);
    UniqueIcon smallIcon = loadProgramIcon(SM_CXSMICON, SM_CYSMICON, dpi);
    if (!largeIcon || !smallIcon) {
        return;  // the icon of the window class or the previous ones stay
    }
    SendMessageW(window_, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(largeIcon.get()));
    SendMessageW(window_, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(smallIcon.get()));
    // The window uses the new ones now, so the old ones may go.
    largeIcon_ = std::move(largeIcon);
    smallIcon_ = std::move(smallIcon);
}

void AppWindow::onMouseMove(POINT position) {
    if (hold_.isHolding()) {
        if (hold_.move(position)) {
            redraw();
        }
        return;  // the cursor stays hidden
    }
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
