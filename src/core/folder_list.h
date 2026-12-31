#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "core/wic_loader.h"

namespace glanceview {

// The images of one folder in the order of Explorer, and the one being viewed.
class FolderList {
public:
    FolderList() = default;

    // Sorts the names. The opened file becomes the current one; it is added if it is missing.
    // Without an opened file the first entry is the current one.
    FolderList(std::wstring folder, std::vector<std::wstring> names, std::wstring_view opened = {});

    bool empty() const { return names_.empty(); }
    std::size_t size() const { return names_.size(); }
    std::size_t index() const { return index_; }  // 0 when the list is empty
    const std::vector<std::wstring>& names() const { return names_; }
    std::wstring currentPath() const;  // empty when the list is empty

    // Each returns true when another entry became the current one.
    bool first();
    bool last();
    bool next(bool loop);
    bool previous(bool loop);

private:
    bool moveTo(std::size_t index);

    std::wstring folder_;
    std::vector<std::wstring> names_;
    std::size_t index_ = 0;
};

using FolderResult = std::variant<FolderList, DecodeError>;

// Compares the extension with the list of doc-1 §3.1, ignoring letter case.
bool hasListedExtension(std::wstring_view name);

// Only the opened file: the list to use until the folder has been scanned. Does not access the disk.
FolderList listOpenedFile(const std::wstring& path);

// The name of a file or a folder for a message; the whole path of a drive root.
// Does not access the disk.
std::wstring displayName(const std::wstring& path);

// The functions below access the disk and may block: call them on the worker thread only.

// False for files and for paths that cannot be read.
bool isFolder(const std::wstring& path);

// Lists the folder, or the folder that contains the file. A file is always in its list, even when
// it is hidden, has another extension or does not exist. An empty path gives an empty list.
// After an error the list of listOpenedFile stays valid.
FolderResult listTarget(const std::wstring& path);

}  // namespace glanceview
