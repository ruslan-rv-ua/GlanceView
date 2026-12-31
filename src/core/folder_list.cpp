#include "core/folder_list.h"

#include <shlwapi.h>

#include <algorithm>
#include <iterator>
#include <utility>

namespace glanceview {

namespace {

constexpr std::wstring_view kExtensions[] = {
    L".jpg", L".jpeg", L".jpe",  L".jfif", L".png",  L".bmp",  L".dib",  L".gif",
    L".tif", L".tiff", L".ico",  L".webp", L".heic", L".heif", L".avif", L".jxl",
};

// Compares like the file system: ignores letter case, does not depend on the language.
int compareIgnoringCase(std::wstring_view a, std::wstring_view b) {
    return CompareStringOrdinal(a.data(), static_cast<int>(a.size()), b.data(),
                                static_cast<int>(b.size()), TRUE) -
           CSTR_EQUAL;
}

bool comesBefore(const std::wstring& a, const std::wstring& b) {
    const int order = StrCmpLogicalW(a.c_str(), b.c_str());
    // Different names can be equal for StrCmpLogicalW; the order must not depend on the disk.
    return order != 0 ? order < 0 : a < b;
}

class FindHandle {
public:
    explicit FindHandle(HANDLE handle) : handle_(handle) {}
    ~FindHandle() {
        if (valid()) {
            FindClose(handle_);
        }
    }
    FindHandle(const FindHandle&) = delete;
    FindHandle& operator=(const FindHandle&) = delete;

    bool valid() const { return handle_ != INVALID_HANDLE_VALUE; }
    HANDLE get() const { return handle_; }

private:
    HANDLE handle_;
};

DecodeError errorFrom(DWORD code) {
    const HRESULT result = HRESULT_FROM_WIN32(code);
    return {classifyError(result), result};
}

// Absolute path without a trailing backslash, except in a drive root. Does not access the disk.
std::wstring fullPath(const std::wstring& path) {
    std::wstring result;
    DWORD size = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
    while (size > result.size()) {
        result.resize(size);
        size = GetFullPathNameW(path.c_str(), size, result.data(), nullptr);
    }
    if (size == 0) {
        return path;
    }
    result.resize(size);
    while (result.size() > 1 && result.back() == L'\\' && result[result.size() - 2] != L':') {
        result.pop_back();
    }
    return result;
}

struct PathParts {
    std::wstring folder;
    std::wstring name;
};

PathParts split(const std::wstring& path) {
    const std::size_t separator = path.rfind(L'\\');
    if (separator == std::wstring::npos) {
        return {{}, path};
    }
    PathParts parts{path.substr(0, separator), path.substr(separator + 1)};
    if (parts.folder.ends_with(L':')) {
        parts.folder += L'\\';  // "C:" alone would mean the current folder of the drive
    }
    return parts;
}

std::wstring join(const std::wstring& folder, std::wstring_view name) {
    std::wstring path = folder;
    if (!path.empty() && path.back() != L'\\') {
        path += L'\\';
    }
    path += name;
    return path;
}

// The name as stored on the disk: the path may contain a short 8.3 name.
std::wstring storedName(const std::wstring& path, std::wstring name) {
    if (name.find_first_of(L"*?") != std::wstring::npos) {
        return name;  // would find some other file
    }
    WIN32_FIND_DATAW data{};
    const FindHandle find(
        FindFirstFileExW(path.c_str(), FindExInfoBasic, &data, FindExSearchNameMatch, nullptr, 0));
    return find.valid() ? std::wstring(data.cFileName) : name;
}

FolderResult scanFolder(const std::wstring& folder, std::wstring_view opened) {
    std::vector<std::wstring> names;
    WIN32_FIND_DATAW data{};
    const FindHandle find(FindFirstFileExW(join(folder, L"*").c_str(), FindExInfoBasic, &data,
                                           FindExSearchNameMatch, nullptr,
                                           FIND_FIRST_EX_LARGE_FETCH));
    if (!find.valid()) {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND) {  // an empty drive root, which has no "." entry
            return errorFrom(error);
        }
        return FolderList(folder, {}, opened);
    }
    do {
        constexpr DWORD kSkipped =
            FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM;
        if ((data.dwFileAttributes & kSkipped) == 0 && hasListedExtension(data.cFileName)) {
            names.emplace_back(data.cFileName);
        }
    } while (FindNextFileW(find.get(), &data));
    const DWORD error = GetLastError();
    if (error != ERROR_NO_MORE_FILES) {
        return errorFrom(error);
    }
    return FolderList(folder, std::move(names), opened);
}

}  // namespace

FolderList::FolderList(std::wstring folder, std::vector<std::wstring> names,
                       std::wstring_view opened)
    : folder_(std::move(folder)), names_(std::move(names)) {
    const auto isOpened = [opened](const std::wstring& name) {
        return compareIgnoringCase(name, opened) == 0;
    };
    if (!opened.empty() && std::none_of(names_.begin(), names_.end(), isOpened)) {
        names_.emplace_back(opened);
    }
    // Not std::sort: it may leave the array if StrCmpLogicalW orders some names inconsistently.
    std::stable_sort(names_.begin(), names_.end(), comesBefore);
    if (!opened.empty()) {
        const auto current = std::find_if(names_.begin(), names_.end(), isOpened);
        index_ = static_cast<std::size_t>(std::distance(names_.begin(), current));
    }
}

std::wstring FolderList::currentPath() const {
    return empty() ? std::wstring() : join(folder_, names_[index_]);
}

bool FolderList::moveTo(std::size_t index) {
    return std::exchange(index_, index) != index;
}

bool FolderList::first() {
    return moveTo(0);
}

bool FolderList::last() {
    return moveTo(empty() ? 0 : size() - 1);
}

bool FolderList::next(bool loop) {
    if (index_ + 1 < size()) {
        return moveTo(index_ + 1);
    }
    return loop && first();
}

bool FolderList::previous(bool loop) {
    if (index_ > 0) {
        return moveTo(index_ - 1);
    }
    return loop && last();
}

bool hasListedExtension(std::wstring_view name) {
    const std::size_t dot = name.rfind(L'.');
    if (dot == std::wstring_view::npos) {
        return false;
    }
    const std::wstring_view extension = name.substr(dot);
    return std::any_of(std::begin(kExtensions), std::end(kExtensions),
                       [extension](std::wstring_view listed) {
                           return compareIgnoringCase(extension, listed) == 0;
                       });
}

FolderList listOpenedFile(const std::wstring& path) {
    if (path.empty()) {
        return {};
    }
    PathParts parts = split(fullPath(path));
    return FolderList(std::move(parts.folder), {}, parts.name);
}

std::wstring displayName(const std::wstring& path) {
    const std::wstring full = fullPath(path);
    const std::wstring name = split(full).name;
    return name.empty() ? full : name;
}

bool isFolder(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

FolderResult listTarget(const std::wstring& path) {
    if (path.empty()) {
        return FolderList();
    }
    const std::wstring full = fullPath(path);
    if (isFolder(full)) {
        return scanFolder(full, {});
    }
    const PathParts parts = split(full);
    return scanFolder(parts.folder, storedName(full, parts.name));
}

}  // namespace glanceview
