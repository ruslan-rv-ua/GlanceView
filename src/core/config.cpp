#include "core/config.h"

#include <charconv>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>

namespace glanceview {
namespace {

constexpr wchar_t kFileName[] = L"glanceview.ini";
constexpr std::string_view kSection = "Viewer";
constexpr std::string_view kBom = "\xEF\xBB\xBF";

// The file is read before the window appears, so a wrong huge file must not delay the start.
constexpr LONGLONG kMaxFileSize = 64 * 1024;

// How long a save waits for another window, and how often it tries again while the file is in use.
constexpr DWORD kLockMilliseconds = 1000;
constexpr int kSaveAttempts = 10;
constexpr DWORD kRetryMilliseconds = 50;

struct HandleCloser {
    void operator()(HANDLE handle) const { CloseHandle(handle); }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

std::string_view trimmed(std::string_view text) {
    constexpr std::string_view kBlank = " \t\r";
    const std::size_t begin = text.find_first_not_of(kBlank);
    if (begin == std::string_view::npos) {
        return text.substr(0, 0);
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
    {kShowHudKey,
     [](std::string_view value, Config& config) { return readFlag(value, config.showHud); },
     [](Config& config) { config.showHud = Config{}.showHud; }},
    {kFullscreenKey,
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

enum class LineKind {
    Empty,  // blank or a comment
    Section,
    Key,
    Malformed,
};

// The views point into the text that is read.
struct Line {
    LineKind kind = LineKind::Empty;
    bool inViewer = false;    // a key of [Viewer], or the start of that section
    std::string_view text{};  // without blanks at both ends, like name and value
    std::string_view name{};  // only for a key
    std::string_view value{};
};

// Splits the text into lines. Reading and changing a file both use it, so they always agree on what
// belongs to [Viewer].
class LineReader {
public:
    explicit LineReader(std::string_view text)
        : text_(text), position_(text.starts_with(kBom) ? kBom.size() : 0) {}

    // Where the next line starts.
    std::size_t position() const { return position_; }

    std::optional<Line> next() {
        if (position_ == text_.size()) {
            return std::nullopt;
        }
        const std::size_t lineEnd = text_.find('\n', position_);
        const std::size_t next = lineEnd == std::string_view::npos ? text_.size() : lineEnd + 1;
        Line line{.text = trimmed(text_.substr(position_, lineEnd - position_))};
        position_ = next;
        classify(line);
        return line;
    }

private:
    void classify(Line& line) {
        const std::string_view text = line.text;
        if (text.empty() || text.front() == ';' || text.front() == '#') {
            return;
        }
        if (text.front() == '[') {
            const bool isComplete = text.back() == ']';
            line.kind = isComplete ? LineKind::Section : LineKind::Malformed;
            inViewer_ = isComplete &&
                        equalsIgnoringCase(trimmed(text.substr(1, text.size() - 2)), kSection);
            line.inViewer = inViewer_;
            return;
        }
        line.inViewer = inViewer_;
        const std::size_t equals = text.find('=');
        line.name = trimmed(text.substr(0, equals));
        if (equals == std::string_view::npos || line.name.empty()) {
            line.kind = LineKind::Malformed;
            return;
        }
        line.kind = LineKind::Key;
        line.value = trimmed(text.substr(equals + 1));
    }

    const std::string_view text_;
    std::size_t position_;
    bool inViewer_ = false;
};

// UTF-8 text has no zero bytes.
bool isUtf16(std::string_view text) {
    return text.starts_with("\xFF\xFE") || text.starts_with("\xFE\xFF") ||
           text.find('\0') != std::string_view::npos;
}

// The one that the text already uses. A new file gets that of Windows.
std::string_view lineEnding(std::string_view text) {
    const std::size_t end = text.find('\n');
    const bool onlyLf = end != std::string_view::npos && (end == 0 || text[end - 1] != '\r');
    return onlyLf ? "\n" : "\r\n";
}

bool isExistingFile(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

bool isExistingFolder(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

// Empty when none of them exists.
std::wstring firstExistingFile(std::span<const std::wstring> candidates) {
    for (const std::wstring& path : candidates) {
        if (isExistingFile(path)) {
            return path;
        }
    }
    return {};
}

// Returns the problem, if there is one.
std::optional<ConfigIssue> readFile(const std::wstring& path, DWORD shareMode, std::string& text) {
    const HANDLE raw = CreateFileW(path.c_str(), GENERIC_READ, shareMode, nullptr, OPEN_EXISTING,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
    if (raw == INVALID_HANDLE_VALUE) {
        return ConfigIssue::Unreadable;
    }
    const UniqueHandle file(raw);
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.get(), &size)) {
        return ConfigIssue::Unreadable;
    }
    if (size.QuadPart > kMaxFileSize) {
        return ConfigIssue::TooLarge;
    }
    text.resize(static_cast<std::size_t>(size.QuadPart));
    DWORD read = 0;
    if (!ReadFile(file.get(), text.data(), static_cast<DWORD>(text.size()), &read, nullptr)) {
        return ConfigIssue::Unreadable;
    }
    text.resize(read);
    return std::nullopt;
}

LoadedConfig readConfig(const std::wstring& path) {
    std::string text;
    // An editor may keep the file open.
    constexpr DWORD kShareAll = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    if (const auto issue = readFile(path, kShareAll, text)) {
        LoadedConfig defaults;
        defaults.warnings.push_back({.issue = *issue, .line = 0, .text = {}});
        defaults.path = path;
        return defaults;
    }
    ParsedConfig parsed = parseConfig(text);
    return {parsed.config, std::move(parsed.warnings), path};
}

// With the separator at the end. Empty when the path of the program is not known.
std::wstring_view programFolder(std::wstring_view exePath) {
    const std::size_t separator = exePath.find_last_of(L"\\/");
    return separator == std::wstring_view::npos ? std::wstring_view()
                                                : exePath.substr(0, separator + 1);
}

// Scoop persists this folder: a single persisted file is a hard link, which some editors break
// when they save.
std::wstring configFolder(std::wstring_view exeFolder) {
    return std::wstring(exeFolder) + L"config\\";
}

std::wstring ownFolderIn(std::wstring_view appDataFolder) {
    std::wstring path(appDataFolder);
    if (path.back() != L'\\' && path.back() != L'/') {
        path += L'\\';
    }
    return path + L"GlanceView\\";
}

// Lets only one window at a time read, change and write the file. If another one keeps the lock too
// long, saving goes on without it: then only a change made there at the same moment can be lost.
class SaveLock {
public:
    SaveLock() : mutex_(CreateMutexW(nullptr, FALSE, L"Local\\GlanceView.glanceview.ini")) {
        if (mutex_) {
            const DWORD result = WaitForSingleObject(mutex_.get(), kLockMilliseconds);
            // Abandoned: that program ended while it was saving. The file is complete anyway.
            isOwned_ = result == WAIT_OBJECT_0 || result == WAIT_ABANDONED;
        }
    }
    ~SaveLock() {
        if (isOwned_) {
            ReleaseMutex(mutex_.get());
        }
    }
    SaveLock(const SaveLock&) = delete;
    SaveLock& operator=(const SaveLock&) = delete;

private:
    UniqueHandle mutex_;
    bool isOwned_ = false;
};

// Replacing a symbolic link would cut it off from its file, so the file behind it is changed.
std::wstring withoutLink(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        return path;
    }
    const HANDLE raw = CreateFileW(path.c_str(), 0,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (raw == INVALID_HANDLE_VALUE) {
        return path;
    }
    const UniqueHandle file(raw);
    std::wstring target(GetFinalPathNameByHandleW(file.get(), nullptr, 0, 0), L'\0');
    target.resize(GetFinalPathNameByHandleW(file.get(), target.data(),
                                            static_cast<DWORD>(target.size()), 0));
    return target.empty() ? path : target;
}

bool writeFile(const std::wstring& path, std::string_view text) {
    const HANDLE raw = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
    if (raw == INVALID_HANDLE_VALUE) {
        return false;
    }
    const UniqueHandle file(raw);
    DWORD written = 0;
    return WriteFile(file.get(), text.data(), static_cast<DWORD>(text.size()), &written, nullptr) &&
           written == text.size() && FlushFileBuffers(file.get());
}

// The new text is complete on the disk before it takes the place of the old one in a single step.
// ReplaceFileW is not used: when it fails half-way, the old file may be gone.
bool replaceFile(const std::wstring& path, std::string_view text) {
    const std::wstring temporary = path + L".tmp";
    if (writeFile(temporary, text) &&
        MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        return true;
    }
    DeleteFileW(temporary.c_str());
    return false;
}

bool trySave(const ConfigPlaces& places, std::span<const ConfigChange> changes) {
    std::wstring path = isExistingFile(places.usedFile)
                            ? places.usedFile
                            : firstExistingFile(
                                  configCandidates(places.exePath, places.appDataFolder));
    std::string text;
    if (path.empty()) {
        path = newConfigPath(places.exePath, places.appDataFolder);
        if (path.empty()) {
            return false;
        }
        CreateDirectoryW(path.substr(0, path.find_last_of(L"\\/")).c_str(), nullptr);
    } else {
        path = withoutLink(path);
        // Fails while somebody writes the file, because a half-written text must not be kept.
        if (readFile(path, FILE_SHARE_READ | FILE_SHARE_DELETE, text)) {
            return false;
        }
    }

    std::string changed = text;
    for (const ConfigChange& change : changes) {
        changed = changeConfigText(changed, change.key, change.value);
    }
    if (changed == text) {
        return true;
    }
    return changed.size() <= kMaxFileSize && replaceFile(path, changed);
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
    ParsedConfig result;
    LineReader reader(text);
    for (std::size_t number = 1; const auto line = reader.next(); ++number) {
        const auto warn = [&result, number](ConfigIssue issue, std::string_view subject) {
            result.warnings.push_back({issue, number, std::string(subject)});
        };

        if (line->kind == LineKind::Malformed) {
            warn(ConfigIssue::MalformedLine, line->text);
        }
        if (line->kind != LineKind::Key) {
            continue;
        }
        const Key* const key = line->inViewer ? findKey(line->name) : nullptr;
        if (!key) {
            warn(ConfigIssue::UnknownKey, line->name);
            continue;
        }
        if (!key->read(line->value, result.config)) {
            key->reset(result.config);  // an earlier line may have set it
            warn(ConfigIssue::InvalidValue, line->name);
        }
    }
    return result;
}

std::string changeConfigText(std::string_view text, std::string_view key, std::string_view value) {
    std::string changed(text);
    if (isUtf16(text)) {
        return changed;
    }

    std::optional<std::string_view> oldValue;  // of the last line with the key: it alone counts
    std::optional<std::size_t> afterLastKey;   // or after the header, if [Viewer] has no keys
    LineReader reader(text);
    const std::size_t start = reader.position();
    while (const auto line = reader.next()) {
        if (!line->inViewer || line->kind == LineKind::Malformed) {
            continue;
        }
        afterLastKey = reader.position();
        if (line->kind == LineKind::Key && equalsIgnoringCase(line->name, key)) {
            oldValue = line->value;
        }
    }
    if (oldValue) {
        const auto position = static_cast<std::size_t>(oldValue->data() - text.data());
        return changed.replace(position, oldValue->size(), value);
    }

    const std::string end(lineEnding(text));
    std::string added;
    if (!afterLastKey) {
        added = "[" + std::string(kSection) + "]" + end;
    }
    added += std::string(key) + "=" + std::string(value) + end;
    const std::size_t position = afterLastKey.value_or(text.size());
    if (position > start && text[position - 1] != '\n') {
        // The last line of the file has no line ending; the new last line gets none either.
        added = end + added.substr(0, added.size() - end.size());
    }
    return changed.insert(position, added);
}

std::vector<std::wstring> configCandidates(std::wstring_view exePath,
                                           std::wstring_view appDataFolder) {
    std::vector<std::wstring> candidates;
    if (const std::wstring_view folder = programFolder(exePath); !folder.empty()) {
        candidates.push_back(std::wstring(folder) + kFileName);
        candidates.push_back(configFolder(folder) + kFileName);
    }
    if (!appDataFolder.empty()) {
        candidates.push_back(ownFolderIn(appDataFolder) + kFileName);
    }
    return candidates;
}

LoadedConfig loadConfig(std::span<const std::wstring> candidates) {
    const std::wstring path = firstExistingFile(candidates);
    return path.empty() ? LoadedConfig() : readConfig(path);
}

std::wstring newConfigPath(std::wstring_view exePath, std::wstring_view appDataFolder) {
    if (const std::wstring_view folder = programFolder(exePath); !folder.empty()) {
        const std::wstring config = configFolder(folder);
        if (isExistingFolder(config)) {
            return config + kFileName;
        }
    }
    return appDataFolder.empty() ? std::wstring() : ownFolderIn(appDataFolder) + kFileName;
}

bool saveConfig(const ConfigPlaces& places, std::span<const ConfigChange> changes) {
    const SaveLock lock;
    for (int attempt = 1; !trySave(places, changes); ++attempt) {
        if (attempt == kSaveAttempts) {
            return false;
        }
        Sleep(kRetryMilliseconds);  // another window may read the file at this moment
    }
    return true;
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
