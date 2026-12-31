#include "core/config.h"

#include <charconv>
#include <cmath>
#include <memory>
#include <utility>

namespace glanceview {
namespace {

constexpr wchar_t kFileName[] = L"glanceview.ini";

// The file is read before the window appears, so a wrong huge file must not delay the start.
constexpr LONGLONG kMaxFileSize = 64 * 1024;

struct HandleCloser {
    void operator()(HANDLE handle) const { CloseHandle(handle); }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

std::string_view trimmed(std::string_view text) {
    constexpr std::string_view kBlank = " \t\r";
    const std::size_t begin = text.find_first_not_of(kBlank);
    if (begin == std::string_view::npos) {
        return {};
    }
    return text.substr(begin, text.find_last_not_of(kBlank) - begin + 1);
}

char toLower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool equalsIgnoringCase(std::string_view left, std::string_view right) {
    if (left.size() != right.size()) {
        return false;
    }
    for (std::size_t i = 0; i < left.size(); ++i) {
        if (toLower(left[i]) != toLower(right[i])) {
            return false;
        }
    }
    return true;
}

// The functions below change the setting only when the whole value is valid.

bool readNumber(std::string_view value, double min, double max, double& setting) {
    double number = 0;
    const char* const end = value.data() + value.size();
    const auto [stop, error] =
        std::from_chars(value.data(), end, number, std::chars_format::fixed);
    // Written this way, the comparison also refuses "nan".
    if (error != std::errc() || stop != end || !(number >= min && number <= max)) {
        return false;
    }
    setting = number;
    return true;
}

bool readFlag(std::string_view value, bool& setting) {
    if (value != "0" && value != "1") {
        return false;
    }
    setting = value == "1";
    return true;
}

bool readColor(std::string_view value, COLORREF& setting) {
    if (value.size() != 7 || value.front() != '#') {
        return false;
    }
    unsigned int rgb = 0;
    const char* const end = value.data() + value.size();
    const auto [stop, error] = std::from_chars(value.data() + 1, end, rgb, 16);
    if (error != std::errc() || stop != end) {
        return false;
    }
    setting = RGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
    return true;
}

struct Key {
    std::string_view name;
    bool (*read)(std::string_view value, Config& config);
    void (*reset)(Config& config);
};

// The keys of [Viewer] with their allowed values (doc-1 §3.6).
constexpr Key kKeys[] = {
    {"ZoomFactor",
     [](std::string_view value, Config& config) {
         return readNumber(value, 1.5, 10.0, config.zoomFactor);
     },
     [](Config& config) { config.zoomFactor = Config{}.zoomFactor; }},
    {"LoopFolder",
     [](std::string_view value, Config& config) { return readFlag(value, config.loopFolder); },
     [](Config& config) { config.loopFolder = Config{}.loopFolder; }},
    {"ShowHud",
     [](std::string_view value, Config& config) { return readFlag(value, config.showHud); },
     [](Config& config) { config.showHud = Config{}.showHud; }},
    {"Fullscreen",
     [](std::string_view value, Config& config) { return readFlag(value, config.fullscreen); },
     [](Config& config) { config.fullscreen = Config{}.fullscreen; }},
    {"BackgroundColor",
     [](std::string_view value, Config& config) {
         return readColor(value, config.backgroundColor);
     },
     [](Config& config) { config.backgroundColor = Config{}.backgroundColor; }},
    {"UpscaleSmallImages",
     [](std::string_view value, Config& config) {
         return readFlag(value, config.upscaleSmallImages);
     },
     [](Config& config) { config.upscaleSmallImages = Config{}.upscaleSmallImages; }},
    {"CursorHideSec",
     [](std::string_view value, Config& config) {
         return readNumber(value, 0.0, 60.0, config.cursorHideSec);
     },
     [](Config& config) { config.cursorHideSec = Config{}.cursorHideSec; }},
};

const Key* findKey(std::string_view name) {
    for (const Key& key : kKeys) {
        if (equalsIgnoringCase(key.name, name)) {
            return &key;
        }
    }
    return nullptr;
}

bool isExistingFile(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

LoadedConfig readConfig(const std::wstring& path) {
    const auto defaults = [&path](ConfigIssue issue) {
        LoadedConfig loaded;
        loaded.warnings.push_back({.issue = issue, .line = 0, .text = {}});
        loaded.path = path;
        return loaded;
    };

    const HANDLE raw = CreateFileW(path.c_str(), GENERIC_READ,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (raw == INVALID_HANDLE_VALUE) {
        return defaults(ConfigIssue::Unreadable);
    }
    const UniqueHandle file(raw);
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.get(), &size)) {
        return defaults(ConfigIssue::Unreadable);
    }
    if (size.QuadPart > kMaxFileSize) {
        return defaults(ConfigIssue::TooLarge);
    }
    std::string text(static_cast<std::size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    if (!ReadFile(file.get(), text.data(), static_cast<DWORD>(text.size()), &read, nullptr)) {
        return defaults(ConfigIssue::Unreadable);
    }
    text.resize(read);

    ParsedConfig parsed = parseConfig(text);
    return {parsed.config, std::move(parsed.warnings), path};
}

std::wstring toWide(std::string_view text) {
    const int size = static_cast<int>(text.size());
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), size, nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), size, wide.data(), length);
    return wide;
}

const wchar_t* issueText(ConfigIssue issue) {
    switch (issue) {
        case ConfigIssue::InvalidValue:
            return L"invalid value, the default is used";
        case ConfigIssue::UnknownKey:
            return L"unknown key, ignored";
        case ConfigIssue::MalformedLine:
            return L"line not understood, ignored";
        case ConfigIssue::Unreadable:
            return L"the file cannot be read, defaults are used";
        case ConfigIssue::TooLarge:
            return L"the file is too large, defaults are used";
    }
    return L"";
}

}  // namespace

ParsedConfig parseConfig(std::string_view text) {
    if (text.starts_with("\xEF\xBB\xBF")) {
        text.remove_prefix(3);
    }

    ParsedConfig result;
    bool inViewer = false;
    for (std::size_t number = 1; !text.empty(); ++number) {
        const std::size_t lineEnd = text.find('\n');
        const std::string_view line = trimmed(text.substr(0, lineEnd));
        text.remove_prefix(lineEnd == std::string_view::npos ? text.size() : lineEnd + 1);

        const auto warn = [&result, number](ConfigIssue issue, std::string_view subject) {
            result.warnings.push_back({issue, number, std::string(subject)});
        };

        if (line.empty() || line.front() == ';' || line.front() == '#') {
            continue;
        }
        if (line.front() == '[') {
            inViewer = false;
            if (line.back() == ']') {
                inViewer = equalsIgnoringCase(trimmed(line.substr(1, line.size() - 2)), "Viewer");
            } else {
                warn(ConfigIssue::MalformedLine, line);
            }
            continue;
        }

        const std::size_t equals = line.find('=');
        const std::string_view name = trimmed(line.substr(0, equals));
        if (equals == std::string_view::npos || name.empty()) {
            warn(ConfigIssue::MalformedLine, line);
            continue;
        }
        const Key* const key = inViewer ? findKey(name) : nullptr;
        if (!key) {
            warn(ConfigIssue::UnknownKey, name);
            continue;
        }
        if (!key->read(trimmed(line.substr(equals + 1)), result.config)) {
            key->reset(result.config);  // an earlier line may have set it
            warn(ConfigIssue::InvalidValue, name);
        }
    }
    return result;
}

std::vector<std::wstring> configCandidates(std::wstring_view exePath,
                                           std::wstring_view appDataFolder) {
    std::vector<std::wstring> candidates;
    const std::size_t separator = exePath.find_last_of(L"\\/");
    if (separator != std::wstring_view::npos) {
        const std::wstring exeFolder(exePath.substr(0, separator + 1));
        candidates.push_back(exeFolder + kFileName);
        // Scoop persists this folder: a single persisted file is a hard link, which some editors
        // break when they save.
        candidates.push_back(exeFolder + L"config\\" + kFileName);
    }
    if (!appDataFolder.empty()) {
        std::wstring path(appDataFolder);
        if (path.back() != L'\\' && path.back() != L'/') {
            path += L'\\';
        }
        candidates.push_back(path + L"GlanceView\\" + kFileName);
    }
    return candidates;
}

LoadedConfig loadConfig(std::span<const std::wstring> candidates) {
    for (const std::wstring& path : candidates) {
        if (isExistingFile(path)) {
            return readConfig(path);
        }
    }
    return {};
}

std::wstring describeWarning(const std::wstring& path, const ConfigWarning& warning) {
    std::wstring text = path;
    if (warning.line > 0) {
        text += L'(' + std::to_wstring(warning.line) + L')';
    }
    text += L": ";
    text += issueText(warning.issue);
    if (!warning.text.empty()) {
        text += L": " + toWide(warning.text);
    }
    return text;
}

UINT cursorHideMilliseconds(const Config& config) {
    return static_cast<UINT>(std::ceil(config.cursorHideSec * 1000.0));
}

}  // namespace glanceview
