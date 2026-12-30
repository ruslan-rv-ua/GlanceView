#include "core/launch_args.h"

#include <string_view>

namespace glanceview {

LaunchArgs parseLaunchArgs(int count, const wchar_t* const* arguments) {
    LaunchArgs result;
    for (int i = 0; i < count; ++i) {
        if (std::wstring_view(arguments[i]) == L"--trace-startup" && i + 1 < count) {
            result.traceFile = arguments[++i];
        }
    }
    return result;
}

}  // namespace glanceview
