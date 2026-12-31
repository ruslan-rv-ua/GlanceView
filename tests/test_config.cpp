#include <windows.h>

#include <chrono>
#include <clocale>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "core/config.h"
#include "temporary_file.h"
#include "temporary_folder.h"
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

// Reads the changed text again: only the changed key may differ, and nothing else is reported.
bool isReadBack(std::string_view text, bool showHud) {
    const ParsedConfig before = parseConfig(text);
    const ParsedConfig after =
        parseConfig(changeConfigText(text, kShowHudKey, showHud ? "1" : "0"));
    Config expected = before.config;
    expected.showHud = showHud;
    return after.config == expected && after.warnings.size() <= before.warnings.size();
}

void writeText(const std::wstring& path, std::string_view text) {
    std::ofstream file(std::filesystem::path(path), std::ios::binary);
    file << text;
    file.close();
    CHECK(file.good());
}

std::string readText(const std::wstring& path) {
    std::ifstream file(std::filesystem::path(path), std::ios::binary);
    CHECK(file.good());
    return {std::istreambuf_iterator<char>(file), {}};
}

// The folder of the program and the one of %APPDATA%, without any settings file.
class Installation {
public:
    Installation() {
        folder_.addFolder(L"програма");
        folder_.addFolder(L"appdata");
    }

    std::wstring program(const std::wstring& name) const {
        return folder_.path(L"програма\\" + name);
    }
    std::wstring appData(const std::wstring& name = L"GlanceView\\glanceview.ini") const {
        return folder_.path(L"appdata\\" + name);
    }
    void addConfigFolder() { folder_.addFolder(L"програма\\config"); }

    ConfigPlaces places(const std::wstring& usedFile = {}) const {
        return {program(L"GlanceView.exe"), folder_.path(L"appdata"), usedFile};
    }
    std::size_t fileCount() const {
        std::size_t count = 0;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(folder_.path())) {
            count += entry.is_directory() ? 0 : 1;
        }
        return count;
    }

private:
    TemporaryFolder folder_;
};

const std::vector<ConfigChange> kHideHud{{std::string(kShowHudKey), "0"}};
const std::vector<ConfigChange> kStartInWindow{{std::string(kFullscreenKey), "0"}};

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

TEST_CASE(config_change_replaces_only_the_value) {
    CHECK(changeConfigText("[Viewer]\nShowHud=1\nFullscreen=1\n", kShowHudKey, "0") ==
          "[Viewer]\nShowHud=0\nFullscreen=1\n");
    CHECK(changeConfigText("[Viewer]\nShowHud=1\nFullscreen=1\n", kFullscreenKey, "0") ==
          "[Viewer]\nShowHud=1\nFullscreen=0\n");
    CHECK(changeConfigText("[ viewer ]\n\t showhud =  1 \t\n", kShowHudKey, "0") ==
          "[ viewer ]\n\t showhud =  0 \t\n");
}

TEST_CASE(config_change_keeps_bom_line_endings_comments_and_unknown_lines) {
    const std::string before =
        "\xEF\xBB\xBF; мої налаштування\r\n\r\n[Viewer]\r\n# ShowHud=1\r\nZoomFactor = 4.5\n"
        "ShowHud=1\r\nкраса\r\nFuture=x ; y\r\n\r\n[Other]\r\nShowHud=1\r\n  \t";
    std::string expected = before;
    expected[before.find("\nShowHud=1") + 9] = '0';
    CHECK(changeConfigText(before, kShowHudKey, "0") == expected);
}

TEST_CASE(config_change_of_a_repeated_key_touches_the_line_that_counts) {
    CHECK(changeConfigText("[Viewer]\nShowHud=1\nSHOWHUD=1\n", kShowHudKey, "0") ==
          "[Viewer]\nShowHud=1\nSHOWHUD=0\n");
    CHECK(changeConfigText("[Viewer]\nShowHud=1\n[Other]\nShowHud=1\n[Viewer]\nShowHud=1",
                           kShowHudKey, "0") ==
          "[Viewer]\nShowHud=1\n[Other]\nShowHud=1\n[Viewer]\nShowHud=0");
}

TEST_CASE(config_change_replaces_an_invalid_value_as_a_whole) {
    CHECK(changeConfigText("[Viewer]\nShowHud=\nFullscreen=0", kShowHudKey, "0") ==
          "[Viewer]\nShowHud=0\nFullscreen=0");
    CHECK(changeConfigText("[Viewer]\r\nShowHud =  \r\n", kShowHudKey, "1") ==
          "[Viewer]\r\nShowHud =1  \r\n");
    CHECK(changeConfigText("[Viewer]\nShowHud=1 ; note\n", kShowHudKey, "0") ==
          "[Viewer]\nShowHud=0\n");
}

TEST_CASE(config_change_adds_a_missing_key_after_the_last_key_of_the_section) {
    CHECK(changeConfigText("[Viewer]\nZoomFactor=4\nFuture=1\n\n; about other\n[Other]\nA=1\n",
                           kShowHudKey, "0") ==
          "[Viewer]\nZoomFactor=4\nFuture=1\nShowHud=0\n\n; about other\n[Other]\nA=1\n");
    CHECK(changeConfigText("[Viewer]\r\n; ShowHud=1\r\n", kShowHudKey, "0") ==
          "[Viewer]\r\nShowHud=0\r\n; ShowHud=1\r\n");
    CHECK(changeConfigText("[Viewer]\nZoomFactor=4", kShowHudKey, "0") ==
          "[Viewer]\nZoomFactor=4\nShowHud=0");
}

TEST_CASE(config_change_adds_a_missing_section_at_the_end) {
    CHECK(changeConfigText("ShowHud=1\n[Other]\nShowHud=1\n", kShowHudKey, "0") ==
          "ShowHud=1\n[Other]\nShowHud=1\n[Viewer]\nShowHud=0\n");
    CHECK(changeConfigText("; note", kShowHudKey, "0") == "; note\r\n[Viewer]\r\nShowHud=0");
    CHECK(changeConfigText("[Viewer\nShowHud=1\n", kShowHudKey, "0") ==
          "[Viewer\nShowHud=1\n[Viewer]\nShowHud=0\n");
}

TEST_CASE(config_change_of_an_empty_file_writes_only_that_key) {
    CHECK(changeConfigText("", kFullscreenKey, "0") == "[Viewer]\r\nFullscreen=0\r\n");
    CHECK(changeConfigText("\xEF\xBB\xBF", kFullscreenKey, "0") ==
          "\xEF\xBB\xBF[Viewer]\r\nFullscreen=0\r\n");
}

TEST_CASE(config_change_to_the_same_value_changes_nothing) {
    const std::string_view text = "[Viewer]\n ShowHud = 0 \n";
    CHECK(changeConfigText(text, kShowHudKey, "0") == text);
}

// An added line in another encoding would spoil the file.
TEST_CASE(config_change_leaves_utf16_alone) {
    using namespace std::string_view_literals;
    for (const std::string_view text :
         {"\xFF\xFE[\0V\0"sv, "\xFE\xFF\0[\0V"sv, "\xFF\xFE"sv, "[\0V\0i\0"sv}) {
        CHECK(changeConfigText(text, kShowHudKey, "0") == text);
    }
}

TEST_CASE(config_change_is_read_back_by_the_parser) {
    for (const char* text :
         {"", "\n", "\xEF\xBB\xBF", "[Viewer]", "[Viewer]\r\n", "[Viewer\n", "ShowHud=0",
          "[Viewer]\nZoomFactor=5\r\nShowHud=7\nFullscreen=0", "[Viewer]\nShowHud",
          "[Other]\nShowHud=1\n[VIEWER]\n[Other]", "[Viewer]\nShowHud==1\n",
          "[Viewer]\nShowHud=0\nShowHud=\n[Viewer]\nCursorHideSec=1\n;", "\r\r\n[Viewer]\r"}) {
        CHECK(isReadBack(text, false));
        CHECK(isReadBack(text, true));
    }
}

TEST_CASE(config_new_file_goes_to_the_config_folder_if_it_exists) {
    Installation installation;
    installation.addConfigFolder();
    CHECK(newConfigPath(installation.places().exePath, installation.places().appDataFolder) ==
          installation.program(L"config\\glanceview.ini"));
}

TEST_CASE(config_new_file_goes_to_appdata_without_the_config_folder) {
    const Installation installation;
    const ConfigPlaces places = installation.places();
    CHECK(newConfigPath(places.exePath, places.appDataFolder) == installation.appData());
    CHECK(newConfigPath(L"", places.appDataFolder) == installation.appData());

    writeText(installation.program(L"config"), "a file, not a folder");
    CHECK(newConfigPath(places.exePath, places.appDataFolder) == installation.appData());
}

TEST_CASE(config_new_file_without_any_place_is_not_created) {
    const Installation installation;
    CHECK(newConfigPath(installation.places().exePath, L"").empty());
    CHECK(!saveConfig({installation.places().exePath, L"", L""}, kHideHud));
    CHECK(installation.fileCount() == 0);
}

TEST_CASE(config_save_creates_a_file_with_only_the_changed_key) {
    Installation installation;
    CHECK(saveConfig(installation.places(), kHideHud));
    CHECK(readText(installation.appData()) == "[Viewer]\r\nShowHud=0\r\n");
    CHECK(installation.fileCount() == 1);
}

TEST_CASE(config_save_creates_the_file_in_the_config_folder) {
    Installation installation;
    installation.addConfigFolder();
    CHECK(saveConfig(installation.places(), kStartInWindow));
    CHECK(readText(installation.program(L"config\\glanceview.ini")) ==
          "[Viewer]\r\nFullscreen=0\r\n");
    CHECK(installation.fileCount() == 1);
}

TEST_CASE(config_save_changes_the_file_that_was_read_at_the_start) {
    Installation installation;
    installation.addConfigFolder();
    const std::wstring used = installation.program(L"config\\glanceview.ini");
    const std::wstring other = installation.program(L"glanceview.ini");
    writeText(used, "; моє\n[Viewer]\nShowHud=1\n");
    writeText(other, "[Viewer]\nShowHud=1\n");
    CHECK(saveConfig(installation.places(used), kHideHud));
    CHECK(readText(used) == "; моє\n[Viewer]\nShowHud=0\n");
    CHECK(readText(other) == "[Viewer]\nShowHud=1\n");
    CHECK(installation.fileCount() == 2);
}

TEST_CASE(config_save_uses_a_file_that_another_window_has_created) {
    const Installation installation;
    CHECK(saveConfig(installation.places(), kHideHud));
    CHECK(saveConfig(installation.places(), kStartInWindow));
    CHECK(readText(installation.appData()) == "[Viewer]\r\nShowHud=0\r\nFullscreen=0\r\n");
}

TEST_CASE(config_save_repeats_the_lookup_when_the_file_is_gone) {
    const Installation installation;
    const std::wstring other = installation.program(L"glanceview.ini");
    writeText(other, "[Viewer]\nZoomFactor=5\n");
    const std::wstring gone = installation.program(L"config\\glanceview.ini");
    CHECK(saveConfig(installation.places(gone), kHideHud));
    CHECK(readText(other) == "[Viewer]\nZoomFactor=5\nShowHud=0\n");
}

TEST_CASE(config_save_writes_several_changes) {
    const Installation installation;
    const std::vector<ConfigChange> changes{kHideHud[0], kStartInWindow[0]};
    CHECK(saveConfig(installation.places(), changes));
    const std::vector<std::wstring> paths{installation.appData()};
    CHECK(loadConfig(paths).config == (Config{.showHud = false, .fullscreen = false}));
}

// The lock belongs to a thread, so two threads behave here like two programs.
TEST_CASE(config_save_in_two_windows_loses_no_change) {
    const Installation installation;
    const std::wstring path = installation.program(L"glanceview.ini");
    const std::vector<std::wstring> paths{path};
    writeText(path, "; note\r\n[Viewer]\r\n");
    for (int round = 0; round < 25; ++round) {
        const bool on = round % 2 == 0;
        const auto window = [&](std::string_view key) {
            const std::vector<ConfigChange> change{{std::string(key), on ? "1" : "0"}};
            CHECK(saveConfig(installation.places(path), change));
        };
        std::thread other(window, kFullscreenKey);
        window(kShowHudKey);
        other.join();
        CHECK(loadConfig(paths).config == (Config{.showHud = on, .fullscreen = on}));
    }
    CHECK(readText(path).starts_with("; note\r\n[Viewer]\r\n"));
    CHECK(installation.fileCount() == 1);
}

TEST_CASE(config_save_leaves_a_read_only_file_alone) {
    const Installation installation;
    const std::wstring path = installation.program(L"glanceview.ini");
    writeText(path, "[Viewer]\nShowHud=1\n");
    CHECK(SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_READONLY));
    CHECK(!saveConfig(installation.places(path), kHideHud));
    CHECK(readText(path) == "[Viewer]\nShowHud=1\n");
    CHECK(installation.fileCount() == 1);

    // Nothing has to be written for the value that is already there.
    CHECK(saveConfig(installation.places(path), {{{std::string(kShowHudKey), "1"}}}));
    CHECK(SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL));
}

TEST_CASE(config_save_leaves_a_file_in_use_alone) {
    const Installation installation;
    const std::wstring path = installation.program(L"glanceview.ini");
    writeText(path, "[Viewer]\nShowHud=1\n");
    const HANDLE user = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(user != INVALID_HANDLE_VALUE);
    CHECK(!saveConfig(installation.places(path), kHideHud));
    CloseHandle(user);
    CHECK(readText(path) == "[Viewer]\nShowHud=1\n");
    CHECK(installation.fileCount() == 1);
}

// For example, another window reads it at this moment.
TEST_CASE(config_save_waits_a_little_for_a_file_in_use) {
    const Installation installation;
    const std::wstring path = installation.program(L"glanceview.ini");
    writeText(path, "[Viewer]\nShowHud=1\n");
    const HANDLE user = CreateFileW(path.c_str(), GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(user != INVALID_HANDLE_VALUE);
    std::thread reader([user] {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        CloseHandle(user);
    });
    CHECK(saveConfig(installation.places(path), kHideHud));
    reader.join();
    CHECK(readText(path) == "[Viewer]\nShowHud=0\n");
}

// The program would not read such a file at the next start.
TEST_CASE(config_save_leaves_a_huge_file_alone) {
    const Installation installation;
    const std::wstring path = installation.program(L"glanceview.ini");
    for (const std::size_t size : {std::size_t{64 * 1024 - 3}, std::size_t{70000}}) {
        const std::string text = "[Viewer]\n;" + std::string(size - 10, 'a');
        writeText(path, text);
        CHECK(!saveConfig(installation.places(path), kHideHud));
        CHECK(readText(path) == text);
    }
    CHECK(installation.fileCount() == 1);
}

TEST_CASE(config_save_follows_a_symbolic_link) {
    const Installation installation;
    const std::wstring file = installation.appData(L"real.ini");
    const std::wstring link = installation.program(L"glanceview.ini");
    writeText(file, "[Viewer]\nShowHud=1\n");
    if (!CreateSymbolicLinkW(link.c_str(), file.c_str(),
                             SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE)) {
        std::printf("skipped: this account may not create symbolic links\n");
        return;
    }
    CHECK(saveConfig(installation.places(link), kHideHud));
    CHECK(readText(file) == "[Viewer]\nShowHud=0\n");
    CHECK((GetFileAttributesW(link.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) != 0);
}
