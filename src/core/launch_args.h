#pragma once

#include <string>

namespace glanceview {

struct LaunchArgs {
    std::wstring traceFile;  // --trace-startup <file>; empty when not requested
};

// Takes the arguments without the program name.
LaunchArgs parseLaunchArgs(int count, const wchar_t* const* arguments);

}  // namespace glanceview
