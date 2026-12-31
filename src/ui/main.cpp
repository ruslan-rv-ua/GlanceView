#include <windows.h>

#include <cstdlib>
#include <string>

#include "core/config.h"
#include "core/launch_args.h"
#include "ui/app_window.h"
#include "ui/startup_trace.h"

namespace {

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

glanceview::Config loadUserConfig() {
    using namespace glanceview;
    const LoadedConfig loaded = loadConfig(configCandidates(executablePath(), appDataFolder()));
    for (const ConfigWarning& warning : loaded.warnings) {
        const std::wstring text = describeWarning(loaded.path, warning);
        OutputDebugStringW((L"GlanceView: " + text + L"\n").c_str());
    }
    return loaded.config;
}

int run(HINSTANCE instance) {
    using namespace glanceview;

    // Must come first: our own window becomes the foreground one later.
    const HWND previousForeground = GetForegroundWindow();

    // The C runtime has already split the command line. CommandLineToArgvW would load shell32.
    const LaunchArgs arguments = parseLaunchArgs(__argc - 1, __wargv + 1);

    const Config config = loadUserConfig();
    const WindowOptions options{.fullscreen = config.fullscreen,
                                .backgroundColor = config.backgroundColor,
                                .cursorHideMilliseconds = cursorHideMilliseconds(config)};

    AppWindow window;
    const HRESULT created = window.create(instance, previousForeground, options);
    if (FAILED(created)) {
        MessageBoxW(nullptr, L"GlanceView could not create its window.", L"GlanceView",
                    MB_OK | MB_ICONERROR);
        return EXIT_FAILURE;
    }
    window.show();

    if (!arguments.traceFile.empty()) {
        const LONGLONG windowMicroseconds = microsecondsSinceProcessStart();
        const HRESULT written =
            writeStartupTrace(arguments.traceFile, window.handle(), windowMicroseconds);
        return SUCCEEDED(written) ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    if (!arguments.target.empty()) {
        window.open(arguments.target);
    }

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int exitCode = EXIT_FAILURE;
    try {
        exitCode = run(instance);
    } catch (...) {
        MessageBoxW(nullptr, L"GlanceView has to close because of an unexpected error.",
                    L"GlanceView", MB_OK | MB_ICONERROR);
    }
    // The worker may still be decoding. A normal exit first frees data of the thread library that a
    // running thread needs, and the process sometimes aborts. It can also hang on a lock that the
    // thread held when it was stopped. Nothing has to be saved, so the process ends without all that.
    TerminateProcess(GetCurrentProcess(), static_cast<UINT>(exitCode));
    return exitCode;
}
