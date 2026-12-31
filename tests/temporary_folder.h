#pragma once

#include <windows.h>

#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "test_runner.h"

// A folder in the temporary folder that is deleted with everything in it after the test.
class TemporaryFolder {
public:
    TemporaryFolder() {
        wchar_t parent[MAX_PATH + 1]{};
        CHECK(GetTempPathW(MAX_PATH + 1, parent) != 0);
        // The parent may be given as a short 8.3 path; the names inside are what is tested.
        path_ = std::wstring(parent) + L"GlanceView тест " + std::to_wstring(GetCurrentProcessId());
        CHECK(CreateDirectoryW(path_.c_str(), nullptr));
    }
    ~TemporaryFolder() {
        for (const std::wstring& file : files_) {
            SetFileAttributesW(file.c_str(), FILE_ATTRIBUTE_NORMAL);
        }
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }
    TemporaryFolder(const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;

    const std::wstring& path() const { return path_; }
    std::wstring path(const std::wstring& name) const { return path_ + L"\\" + name; }

    void addFile(const std::wstring& name, DWORD attributes = FILE_ATTRIBUTE_NORMAL) {
        const HANDLE file = CreateFileW(path(name).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                        attributes, nullptr);
        CHECK(file != INVALID_HANDLE_VALUE);
        CloseHandle(file);
        files_.push_back(path(name));
    }
    void addFolder(const std::wstring& name) {
        CHECK(CreateDirectoryW(path(name).c_str(), nullptr));
    }

private:
    std::wstring path_;
    std::vector<std::wstring> files_;
};
