#include <windows.h>

#include <cstdlib>

#include "core/launch_args.h"
#include "ui/app_window.h"
#include "ui/startup_trace.h"

namespace {

int run(HINSTANCE instance) {
    using namespace glanceview;

    // Must come first: our own window becomes the foreground one later.
    const HWND previousForeground = GetForegroundWindow();

    // The C runtime has already split the command line. CommandLineToArgvW would load shell32.
    const LaunchArgs arguments = parseLaunchArgs(__argc - 1, __wargv + 1);

    AppWindow window;
    const HRESULT created = window.create(instance, previousForeground, WindowOptions{});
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

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    try {
        return run(instance);
    } catch (...) {
        MessageBoxW(nullptr, L"GlanceView has to close because of an unexpected error.",
                    L"GlanceView", MB_OK | MB_ICONERROR);
        return EXIT_FAILURE;
    }
}
