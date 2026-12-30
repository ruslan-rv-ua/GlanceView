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

TEST_CASE(launch_args_without_arguments_has_no_target) {
    CHECK(parseLaunchArgs(0, nullptr).target.empty());
    const wchar_t* const empty[] = {L""};
    CHECK(parseLaunchArgs(1, empty).target.empty());
}

TEST_CASE(launch_args_reads_target_with_spaces_and_cyrillic) {
    const wchar_t* const file[] = {L"C:\\Мої фото\\літо 1.jpg"};
    CHECK(parseLaunchArgs(1, file).target == L"C:\\Мої фото\\літо 1.jpg");
    const wchar_t* const folder[] = {L"C:\\Мої фото\\"};
    CHECK(parseLaunchArgs(1, folder).target == L"C:\\Мої фото\\");
}

TEST_CASE(launch_args_first_path_wins) {
    const wchar_t* const arguments[] = {L"", L"C:\\a.jpg", L"C:\\b.jpg"};
    CHECK(parseLaunchArgs(3, arguments).target == L"C:\\a.jpg");
}

TEST_CASE(launch_args_removes_stray_trailing_quote) {
    const wchar_t* const folder[] = {L"C:\\Мої фото\""};
    CHECK(parseLaunchArgs(1, folder).target == L"C:\\Мої фото");
}

TEST_CASE(launch_args_stray_quote_keeps_drive_root) {
    const wchar_t* const root[] = {L"D:\""};
    CHECK(parseLaunchArgs(1, root).target == L"D:\\");
}

// "C:\a b\" "C:\c.jpg" reaches the program as one argument.
TEST_CASE(launch_args_stray_quote_cuts_off_swallowed_arguments) {
    const wchar_t* const arguments[] = {L"C:\\a b\" C:\\c.jpg"};
    CHECK(parseLaunchArgs(1, arguments).target == L"C:\\a b");
}

TEST_CASE(launch_args_target_and_trace_in_any_order) {
    const wchar_t* const targetFirst[] = {L"C:\\a.jpg", L"--trace-startup", L"trace.txt"};
    const wchar_t* const traceFirst[] = {L"--trace-startup", L"trace.txt", L"C:\\a.jpg"};
    for (const wchar_t* const* arguments : {targetFirst, traceFirst}) {
        const LaunchArgs result = parseLaunchArgs(3, arguments);
        CHECK(result.target == L"C:\\a.jpg");
        CHECK(result.traceFile == L"trace.txt");
    }
}

TEST_CASE(launch_args_trace_without_file_is_not_a_target) {
    const wchar_t* const arguments[] = {L"--trace-startup"};
    CHECK(parseLaunchArgs(1, arguments).target.empty());
}

TEST_CASE(launch_args_keeps_long_path) {
    const std::wstring path = L"C:\\" + std::wstring(400, L'a') + L".jpg";
    const wchar_t* const arguments[] = {path.c_str()};
    CHECK(parseLaunchArgs(1, arguments).target == path);
}
