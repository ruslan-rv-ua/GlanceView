#include "core/launch_args.h"

#include <string_view>

namespace glanceview {

namespace {

// "C:\folder\" arrives as C:\folder" because \" stands for a quote; arguments after it can be
// swallowed too. File names cannot contain quotes, so the path ends at the first one.
std::wstring withoutStrayQuote(std::wstring_view argument) {
    const std::size_t quote = argument.find(L'"');
    std::wstring path(argument.substr(0, quote));
    if (quote != std::wstring_view::npos && path.ends_with(L':')) {
        path += L'\\';  // "C:" alone would mean the current folder of the drive
    }
    return path;
}

}  // namespace

LaunchArgs parseLaunchArgs(int count, const wchar_t* const* arguments) {
    LaunchArgs result;
    for (int i = 0; i < count; ++i) {
        if (std::wstring_view(arguments[i]) == L"--trace-startup") {
            if (i + 1 < count) {
                result.traceFile = arguments[++i];
            }
        } else if (result.target.empty()) {
            result.target = withoutStrayQuote(arguments[i]);
        }
    }
    return result;
}

}  // namespace glanceview
