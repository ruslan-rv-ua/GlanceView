#include "core/launch_args.h"
#include "test_runner.h"

using namespace glanceview;

TEST_CASE(launch_args_without_arguments_has_no_trace) {
    CHECK(parseLaunchArgs(0, nullptr).traceFile.empty());
}

TEST_CASE(launch_args_reads_trace_file) {
    const wchar_t* const arguments[] = {L"--trace-startup", L"C:\\\u0422\u0435\u043a\u0430 1\\trace.txt"};
    CHECK(parseLaunchArgs(2, arguments).traceFile == L"C:\\\u0422\u0435\u043a\u0430 1\\trace.txt");
}

TEST_CASE(launch_args_trace_without_file_is_ignored) {
    const wchar_t* const arguments[] = {L"--trace-startup"};
    CHECK(parseLaunchArgs(1, arguments).traceFile.empty());
}
