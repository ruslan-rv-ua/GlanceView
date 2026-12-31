#include <windows.h>

#include <clocale>
#include <string>
#include <string_view>
#include <vector>

#include "core/config.h"
#include "temporary_file.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

// The lines are read as the content of [Viewer].
ParsedConfig viewer(std::string_view lines) {
    return parseConfig("[Viewer]\n" + std::string(lines));
}

bool hasOneWarning(const ParsedConfig& parsed, ConfigIssue issue, std::size_t line,
                   std::string_view text) {
    return parsed.warnings.size() == 1 && parsed.warnings[0].issue == issue &&
           parsed.warnings[0].line == line && parsed.warnings[0].text == text;
}

// The value is refused: a warning, and nothing differs from the defaults.
bool isRefused(const std::string& key, const std::string& value) {
    const ParsedConfig parsed = viewer(key + "=" + value);
    const bool refused = hasOneWarning(parsed, ConfigIssue::InvalidValue, 2, key) &&
                         parsed.config == Config{};
    if (!refused) {
        std::printf("not refused: %s=%s\n", key.c_str(), value.c_str());
    }
    return refused;
}

std::vector<unsigned char> bytes(std::string_view text) {
    return {text.begin(), text.end()};
}

std::wstring temporaryFolder() {
    wchar_t folder[MAX_PATH + 1]{};
    CHECK(GetTempPathW(MAX_PATH + 1, folder) != 0);
    return folder;
}

const std::wstring kMissingFile = L"no such folder\\glanceview.ini";

}  // namespace

TEST_CASE(config_defaults_match_the_specification) {
    const Config config;
    CHECK(config.zoomFactor == 3.0);
    CHECK(config.loopFolder);
    CHECK(config.showHud);
    CHECK(config.fullscreen);
    CHECK(config.backgroundColor == RGB(0x10, 0x10, 0x10));
    CHECK(!config.upscaleSmallImages);
    CHECK(config.cursorHideSec == 2.5);
}

TEST_CASE(config_reads_all_keys) {
    const ParsedConfig parsed = viewer(
        "ZoomFactor=4.5\n"
        "LoopFolder=0\n"
        "ShowHud=0\n"
        "Fullscreen=0\n"
        "BackgroundColor=#12aBfF\n"
        "UpscaleSmallImages=1\n"
        "CursorHideSec=10\n");
    CHECK(parsed.warnings.empty());
    CHECK(parsed.config.zoomFactor == 4.5);
    CHECK(!parsed.config.loopFolder);
    CHECK(!parsed.config.showHud);
    CHECK(!parsed.config.fullscreen);
    CHECK(parsed.config.backgroundColor == RGB(0x12, 0xAB, 0xFF));
    CHECK(parsed.config.upscaleSmallImages);
    CHECK(parsed.config.cursorHideSec == 10.0);
}

TEST_CASE(config_names_ignore_letter_case) {
    const ParsedConfig parsed = parseConfig("[vIEWER]\nZOOMFACTOR=5\nfullscreen=0\n");
    CHECK(parsed.warnings.empty());
    CHECK(parsed.config.zoomFactor == 5.0);
    CHECK(!parsed.config.fullscreen);
}

TEST_CASE(config_ignores_spaces_and_tabs_around_names_and_values) {
    const ParsedConfig parsed =
        parseConfig("  [ Viewer ]\t\n\t ZoomFactor \t=  5 \t\n Fullscreen = 0");
    CHECK(parsed.warnings.empty());
    CHECK(parsed.config.zoomFactor == 5.0);
    CHECK(!parsed.config.fullscreen);
}

TEST_CASE(config_accepts_the_ends_of_ranges) {
    CHECK(viewer("ZoomFactor=1.5").config.zoomFactor == 1.5);
    CHECK(viewer("ZoomFactor=10.0").config.zoomFactor == 10.0);
    CHECK(viewer("CursorHideSec=0").config.cursorHideSec == 0.0);
    CHECK(viewer("CursorHideSec=60").config.cursorHideSec == 60.0);
    CHECK(viewer("ZoomFactor=1.5\nCursorHideSec=60").warnings.empty());
}

TEST_CASE(config_refuses_invalid_numbers) {
    for (const char* value : {"1.49", "10.01", "-3", "0", "", "abc", "3x", "3 5", "3,5", "1e1",
                              "0x5", "nan", "inf", "1.5.5", "99999999999999999999"}) {
        CHECK(isRefused("ZoomFactor", value));
    }
    for (const char* value : {"-0.1", "60.5", "nan", "infinity", "", "2.5s"}) {
        CHECK(isRefused("CursorHideSec", value));
    }
}

TEST_CASE(config_refuses_invalid_flags) {
    for (const char* key : {"LoopFolder", "ShowHud", "Fullscreen", "UpscaleSmallImages"}) {
        for (const char* value : {"", "2", "-1", "true", "yes", "01", "1.0"}) {
            CHECK(isRefused(key, value));
        }
    }
}

TEST_CASE(config_refuses_invalid_colors) {
    for (const char* value : {"", "#", "101010", "#FFF", "#1010101", "#10101", "#10101G",
                              "#-10101", "#+10101", "# 10101", "#0x1010", "red"}) {
        CHECK(isRefused("BackgroundColor", value));
    }
}

TEST_CASE(config_invalid_value_affects_only_its_key) {
    const ParsedConfig parsed = viewer("ZoomFactor=5\nCursorHideSec=-1\nFullscreen=0");
    CHECK(hasOneWarning(parsed, ConfigIssue::InvalidValue, 3, "CursorHideSec"));
    CHECK(parsed.config.zoomFactor == 5.0);
    CHECK(parsed.config.cursorHideSec == 2.5);
    CHECK(!parsed.config.fullscreen);
}

TEST_CASE(config_last_repeated_key_counts) {
    CHECK(viewer("ZoomFactor=5\nzoomfactor=6").config.zoomFactor == 6.0);
    CHECK(viewer("ZoomFactor=5\nZoomFactor=99").config == Config{});
}

TEST_CASE(config_unknown_keys_are_ignored_with_a_warning) {
    const ParsedConfig parsed = viewer("Zoom=5\nFullscreen=0");
    CHECK(hasOneWarning(parsed, ConfigIssue::UnknownKey, 2, "Zoom"));
    CHECK(!parsed.config.fullscreen);
}

// They belong to v0.2. The tasks that add these keys replace this test.
TEST_CASE(config_keys_of_later_versions_are_unknown) {
    for (const char* key : {"SingleInstance", "PanMode", "TransparentCheckerboard"}) {
        const ParsedConfig parsed = viewer(std::string(key) + "=1");
        CHECK(hasOneWarning(parsed, ConfigIssue::UnknownKey, 2, key));
        CHECK(parsed.config == Config{});
    }
}

TEST_CASE(config_keys_outside_the_viewer_section_are_unknown) {
    const ParsedConfig before = parseConfig("ZoomFactor=5\n[Viewer]\nFullscreen=0");
    CHECK(hasOneWarning(before, ConfigIssue::UnknownKey, 1, "ZoomFactor"));
    CHECK(before.config.zoomFactor == 3.0);
    CHECK(!before.config.fullscreen);

    const ParsedConfig other = parseConfig("[Other]\nZoomFactor=5\n[Viewer]\nFullscreen=0");
    CHECK(hasOneWarning(other, ConfigIssue::UnknownKey, 2, "ZoomFactor"));
    CHECK(other.config.zoomFactor == 3.0);
    CHECK(!other.config.fullscreen);
}

TEST_CASE(config_malformed_lines_are_ignored_with_a_warning) {
    for (const char* line : {"Fullscreen", "=0", "garbage \xD1\x82"}) {
        const ParsedConfig parsed = viewer(std::string(line) + "\nZoomFactor=5");
        CHECK(hasOneWarning(parsed, ConfigIssue::MalformedLine, 2, line));
        CHECK(parsed.config.zoomFactor == 5.0);
    }
    CHECK(hasOneWarning(parseConfig("[Viewer"), ConfigIssue::MalformedLine, 1, "[Viewer"));
}

TEST_CASE(config_reads_text_with_bom) {
    const ParsedConfig parsed = parseConfig("\xEF\xBB\xBF[Viewer]\nFullscreen=0");
    CHECK(parsed.warnings.empty());
    CHECK(!parsed.config.fullscreen);
}

TEST_CASE(config_reads_crlf_and_lf) {
    for (const char* text : {"[Viewer]\r\nZoomFactor=5\r\nBackgroundColor=#010203\r\n",
                             "[Viewer]\nZoomFactor=5\nBackgroundColor=#010203\n",
                             "[Viewer]\r\nZoomFactor=5\nBackgroundColor=#010203"}) {
        const ParsedConfig parsed = parseConfig(text);
        CHECK(parsed.warnings.empty());
        CHECK(parsed.config.zoomFactor == 5.0);
        CHECK(parsed.config.backgroundColor == RGB(1, 2, 3));
    }
}

TEST_CASE(config_skips_comments_and_blank_lines) {
    const ParsedConfig parsed = parseConfig(
        "; коментар\n\n# comment\n[Viewer]\n   \t\n  ; ZoomFactor=5\n#Fullscreen=0\n\r\n"
        "CursorHideSec=1\n");
    CHECK(parsed.warnings.empty());
    CHECK(parsed.config.cursorHideSec == 1.0);
    CHECK(parsed.config.zoomFactor == 3.0);
    CHECK(parsed.config.fullscreen);
}

TEST_CASE(config_empty_text_means_defaults) {
    for (const char* text : {"", "\xEF\xBB\xBF", "\n", "\r\n\r\n", "[Viewer]"}) {
        const ParsedConfig parsed = parseConfig(text);
        CHECK(parsed.warnings.empty());
        CHECK(parsed.config == Config{});
    }
}

TEST_CASE(config_decimal_separator_is_a_dot_in_any_locale) {
    CHECK(std::setlocale(LC_ALL, "uk-UA") != nullptr);
    CHECK(std::string_view(std::localeconv()->decimal_point) == ",");
    CHECK(viewer("ZoomFactor=4.5").config.zoomFactor == 4.5);
    CHECK(isRefused("ZoomFactor", "4,5"));
    std::setlocale(LC_ALL, "C");
}

TEST_CASE(config_candidates_are_exe_folder_then_config_folder_then_appdata) {
    const std::vector<std::wstring> all =
        configCandidates(L"C:\\Мої програми\\GlanceView.exe", L"C:\\Users\\a\\AppData\\Roaming");
    CHECK(all == (std::vector<std::wstring>{
                      L"C:\\Мої програми\\glanceview.ini",
                      L"C:\\Мої програми\\config\\glanceview.ini",
                      L"C:\\Users\\a\\AppData\\Roaming\\GlanceView\\glanceview.ini"}));
    CHECK(configCandidates(L"C:\\GlanceView.exe", L"") ==
          (std::vector<std::wstring>{L"C:\\glanceview.ini", L"C:\\config\\glanceview.ini"}));
    CHECK(configCandidates(L"", L"D:\\") ==
          std::vector<std::wstring>{L"D:\\GlanceView\\glanceview.ini"});
    CHECK(configCandidates(L"", L"").empty());
}

TEST_CASE(config_first_existing_file_is_used_as_a_whole) {
    const TemporaryFile first(bytes("[Viewer]\nZoomFactor=5"));
    const TemporaryFile second(bytes("[Viewer]\nZoomFactor=7\nFullscreen=0"));
    const std::vector<std::wstring> paths{first.path(), second.path()};
    const LoadedConfig loaded = loadConfig(paths);
    CHECK(loaded.path == first.path());
    CHECK(loaded.config.zoomFactor == 5.0);
    CHECK(loaded.config.fullscreen);  // not merged with the second file
}

TEST_CASE(config_missing_file_gives_way_to_the_next) {
    const TemporaryFile second(bytes("[Viewer]\nZoomFactor=7"));
    const std::vector<std::wstring> paths{kMissingFile, second.path()};
    const LoadedConfig loaded = loadConfig(paths);
    CHECK(loaded.path == second.path());
    CHECK(loaded.config.zoomFactor == 7.0);
    CHECK(loaded.warnings.empty());
}

TEST_CASE(config_folder_with_that_name_is_not_a_file) {
    const TemporaryFile second(bytes("[Viewer]\nZoomFactor=7"));
    const std::vector<std::wstring> paths{temporaryFolder(), second.path()};
    CHECK(loadConfig(paths).path == second.path());
}

TEST_CASE(config_without_files_means_defaults) {
    const std::vector<std::wstring> paths{kMissingFile, L""};
    const LoadedConfig loaded = loadConfig(paths);
    CHECK(loaded.path.empty());
    CHECK(loaded.config == Config{});
    CHECK(loaded.warnings.empty());
    CHECK(loadConfig({}).config == Config{});
}

// The first existing file counts, whatever is in it.
TEST_CASE(config_empty_file_hides_the_next_one) {
    const TemporaryFile first({});
    const TemporaryFile second(bytes("[Viewer]\nZoomFactor=7"));
    const std::vector<std::wstring> paths{first.path(), second.path()};
    const LoadedConfig loaded = loadConfig(paths);
    CHECK(loaded.path == first.path());
    CHECK(loaded.config == Config{});
    CHECK(loaded.warnings.empty());
}

TEST_CASE(config_locked_file_means_defaults_with_a_warning) {
    const TemporaryFile first(bytes("[Viewer]\nZoomFactor=5"));
    const TemporaryFile second(bytes("[Viewer]\nZoomFactor=7"));
    const HANDLE lock = CreateFileW(first.path().c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    const std::vector<std::wstring> paths{first.path(), second.path()};
    const LoadedConfig loaded = loadConfig(paths);
    CloseHandle(lock);
    CHECK(loaded.path == first.path());
    CHECK(loaded.config == Config{});
    CHECK(loaded.warnings.size() == 1 && loaded.warnings[0].issue == ConfigIssue::Unreadable);
}

TEST_CASE(config_file_open_in_an_editor_is_read) {
    const TemporaryFile file(bytes("[Viewer]\nZoomFactor=5"));
    const HANDLE editor =
        CreateFileW(file.path().c_str(), GENERIC_READ | GENERIC_WRITE,
                    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(editor != INVALID_HANDLE_VALUE);
    const std::vector<std::wstring> paths{file.path()};
    CHECK(loadConfig(paths).config.zoomFactor == 5.0);
    CloseHandle(editor);
}

TEST_CASE(config_huge_file_is_not_read) {
    const TemporaryFile file(bytes("[Viewer]\nZoomFactor=5\n;" + std::string(70000, 'a')));
    const std::vector<std::wstring> paths{file.path()};
    const LoadedConfig loaded = loadConfig(paths);
    CHECK(loaded.config == Config{});
    CHECK(loaded.warnings.size() == 1 && loaded.warnings[0].issue == ConfigIssue::TooLarge);
}

TEST_CASE(config_warning_text_names_file_line_and_key) {
    const std::wstring line =
        describeWarning(L"C:\\Тека\\glanceview.ini",
                        {.issue = ConfigIssue::UnknownKey, .line = 12, .text = "Ключ"});
    CHECK(line == L"C:\\Тека\\glanceview.ini(12): unknown key, ignored: Ключ");
    const std::wstring file =
        describeWarning(L"a.ini", {.issue = ConfigIssue::Unreadable, .line = 0, .text = {}});
    CHECK(file == L"a.ini: the file cannot be read, defaults are used");
}

TEST_CASE(config_cursor_time_in_milliseconds) {
    CHECK(cursorHideMilliseconds(Config{}) == 2500);
    CHECK(cursorHideMilliseconds(Config{.cursorHideSec = 0}) == 0);
    CHECK(cursorHideMilliseconds(Config{.cursorHideSec = 0.0001}) == 1);
    CHECK(cursorHideMilliseconds(Config{.cursorHideSec = 60}) == 60000);
}
