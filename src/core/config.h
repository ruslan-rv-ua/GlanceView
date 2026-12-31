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

// Reads UTF-8 text with or without BOM by the rules of decision-2. Comments are whole lines that
// start with ; or #. When a key is repeated, only its last line counts.
ParsedConfig parseConfig(std::string_view text);

// Where glanceview.ini may be, in the order of the lookup. An empty argument means "not known".
std::vector<std::wstring> configCandidates(std::wstring_view exePath,
                                           std::wstring_view appDataFolder);

// Uses the first existing file as a whole. Without any file the defaults are used.
LoadedConfig loadConfig(std::span<const std::wstring> candidates);

// One line of text for the debug output.
std::wstring describeWarning(const std::wstring& path, const ConfigWarning& warning);

// For a window timer: 0 = never. A very short time does not turn into "never".
UINT cursorHideMilliseconds(const Config& config);

}  // namespace glanceview
