#include <windows.h>

#include <cstdlib>
#include <span>
#include <string>

#include "core/config.h"
#include "core/config_saver.h"
#include "core/launch_args.h"
#include "ui/app_window.h"
#include "ui/startup_trace.h"

namespace {

constexpr wchar_t kRendererError[] = L"GlanceView cannot draw with Direct2D on this computer.";

// Empty when the path is not known.
std::wstring executablePath() {
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        const DWORD size = static_cast<DWORD>(path.size());
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), size);
        if (length < size) {
            path.resize(length);
            return path;
        }
        path.resize(path.size() * 2);  // the path was cut off
    }
}

// %APPDATA%, or empty when it is not set. SHGetKnownFolderPath would load shell32.
std::wstring appDataFolder() {
    std::wstring folder(GetEnvironmentVariableW(L"APPDATA", nullptr, 0), L'\0');
    folder.resize(
        GetEnvironmentVariableW(L"APPDATA", folder.data(), static_cast<DWORD>(folder.size())));
    return folder;
}

glanceview::LoadedConfig loadUserConfig(const glanceview::ConfigPlaces& places) {
    using namespace glanceview;
    LoadedConfig loaded = loadConfig(configCandidates(places.exePath, places.appDataFolder));
    for (const ConfigWarning& warning : loaded.warnings) {
        const std::wstring text = describeWarning(loaded.path, warning);
        OutputDebugStringW((L"GlanceView: " + text + L"\n").c_str());
    }
    return loaded;
}

void showError(const wchar_t* text) {
    MessageBoxW(nullptr, text, L"GlanceView", MB_OK | MB_ICONERROR);
}

int finishTrace(const std::wstring& path, const glanceview::AppWindow& window,
                const glanceview::StartupTimes& times) {
    return SUCCEEDED(glanceview::writeStartupTrace(path, window.handle(), times)) ? EXIT_SUCCESS
                                                                                  : EXIT_FAILURE;
}

int run(HINSTANCE instance) {
    using namespace glanceview;

    // Must come first: our own window becomes the foreground one later.
    const HWND previousForeground = GetForegroundWindow();

    // The C runtime has already split the command line. CommandLineToArgvW would load shell32.
    const LaunchArgs arguments = parseLaunchArgs(__argc - 1, __wargv + 1);

    ConfigPlaces places{
        .exePath = executablePath(), .appDataFolder = appDataFolder(), .usedFile = {}};
    const LoadedConfig loaded = loadUserConfig(places);
    places.usedFile = loaded.path;
    const Config& config = loaded.config;
    const WindowOptions options{.fullscreen = config.fullscreen,
                                .backgroundColor = config.backgroundColor,
                                .upscaleSmallImages = config.upscaleSmallImages,
                                .loopFolder = config.loopFolder,
                                .showHud = config.showHud,
                                .zoomFactor = config.zoomFactor,
                                .cursorHideMilliseconds = cursorHideMilliseconds(config)};

    // Created before the window, so at the end the window closes first and only then a running save
    // is awaited. Its thread may live longer than this function and therefore gets a copy.
    ConfigSaver saver([places](std::span<const ConfigChange> changes) {
        if (!saveConfig(places, changes)) {
            OutputDebugStringW(L"GlanceView: the settings could not be saved\n");
        }
    });
    AppWindow window(saver);
    const HRESULT created = window.create(instance, previousForeground, options);
    if (FAILED(created)) {
        showError(L"GlanceView could not create its window.");
        return EXIT_FAILURE;
    }
    window.show();

    const bool isTracing = !arguments.traceFile.empty();
    StartupTimes times{.window = isTracing ? microsecondsSinceProcessStart() : 0};
    if (isTracing && arguments.target.empty()) {
        return finishTrace(arguments.traceFile, window, times);
    }

    window.open(arguments.target);  // first: the worker decodes while Direct2D starts
    if (FAILED(window.initializeRenderer())) {
        showError(kRendererError);
        return EXIT_FAILURE;
    }

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
        if (isTracing && window.visibleScreen() != Screen::Loading) {
            times.image = microsecondsSinceProcessStart();
            return window.visibleScreen() == Screen::Image
                       ? finishTrace(arguments.traceFile, window, times)
                       : EXIT_FAILURE;
        }
    }
    const int exitCode = static_cast<int>(message.wParam);
    if (exitCode != EXIT_SUCCESS) {
        showError(kRendererError);  // the window closes itself only when it cannot draw any more
    }
    return exitCode;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int exitCode = EXIT_FAILURE;
    try {
        exitCode = run(instance);
    } catch (...) {
        showError(L"GlanceView has to close because of an unexpected error.");
    }
    // The worker may still be decoding. A normal exit first frees data of the thread library that a
    // running thread needs, and the process sometimes aborts. It can also hang on a lock that the
    // thread held when it was stopped. The settings are saved by now (ConfigSaver), so the process
    // ends without all that.
    TerminateProcess(GetCurrentProcess(), static_cast<UINT>(exitCode));
    return exitCode;
}
