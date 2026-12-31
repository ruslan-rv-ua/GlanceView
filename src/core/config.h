#pragma once

#include <windows.h>

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace glanceview {

// The settings of glanceview.ini with their defaults (doc-1 §3.6).
struct Config {
    double zoomFactor = 3.0;
    bool loopFolder = true;
    bool showHud = true;
    bool fullscreen = true;
    COLORREF backgroundColor = RGB(0x10, 0x10, 0x10);
    bool upscaleSmallImages = false;
    double cursorHideSec = 2.5;  // 0 = never hide

    bool operator==(const Config&) const = default;
};

enum class ConfigIssue {
    InvalidValue,   // cannot be read or is out of range; the default of this key is used
    UnknownKey,     // not a key of [Viewer], or outside that section; ignored
    MalformedLine,  // neither a section, a key with a value nor a comment; ignored
    Unreadable,     // the file exists but cannot be read; all defaults are used
    TooLarge,       // the file cannot be a real configuration; all defaults are used
};

struct ConfigWarning {
    ConfigIssue issue;
    std::size_t line = 0;  // from 1; 0 = the whole file
    std::string text;      // the key or the line as written in the file, UTF-8
};

struct ParsedConfig {
    Config config;
    std::vector<ConfigWarning> warnings;
};

struct LoadedConfig {
    Config config;
    std::vector<ConfigWarning> warnings;
    std::wstring path;  // the file that was used; empty when there is none
};

// One key of [Viewer] with its new value, as written in the file.
struct ConfigChange {
    std::string key;
    std::string value;
};

// What is needed to find the file that a change belongs to.
struct ConfigPlaces {
    std::wstring exePath;        // empty when it is not known, like the next one
    std::wstring appDataFolder;
    std::wstring usedFile;  // the file that was read at the start; empty when there was none
};

// The keys that the program itself writes.
inline constexpr std::string_view kShowHudKey = "ShowHud";
inline constexpr std::string_view kFullscreenKey = "Fullscreen";

// Reads UTF-8 text with or without BOM by the rules of decision-2. Comments are whole lines that
// start with ; or #. When a key is repeated, only its last line counts.
ParsedConfig parseConfig(std::string_view text);

// Returns the text with another value for one key of [Viewer]; everything else stays byte for byte.
// A missing key or section is added. UTF-16 text comes back unchanged.
std::string changeConfigText(std::string_view text, std::string_view key, std::string_view value);

// Where glanceview.ini may be, in the order of the lookup. An empty argument means "not known".
std::vector<std::wstring> configCandidates(std::wstring_view exePath,
                                           std::wstring_view appDataFolder);

// Uses the first existing file as a whole. Without any file the defaults are used.
LoadedConfig loadConfig(std::span<const std::wstring> candidates);

// Where a new file is created: in the folder config next to the program if that folder exists,
// otherwise in %APPDATA%\\GlanceView. Empty when there is no such place.
std::wstring newConfigPath(std::wstring_view exePath, std::wstring_view appDataFolder);

// Changes the file that was read at the start, or the one that the lookup finds now, or creates a
// new one. The file is read again first, so changes that other windows or the user have made in it
// since the start stay.
// Returns false when the changes could not be saved; the file is as before then.
// Waits for the disk and for other windows: not for the UI thread.
bool saveConfig(const ConfigPlaces& places, std::span<const ConfigChange> changes);

// One line of text for the debug output.
std::wstring describeWarning(const std::wstring& path, const ConfigWarning& warning);

// For a window timer: 0 = never. A very short time does not turn into "never".
UINT cursorHideMilliseconds(const Config& config);

}  // namespace glanceview
