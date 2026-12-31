#pragma once

#include <windows.h>

#include <string>
#include <vector>

#include "test_runner.h"

// A file in the temporary folder that is deleted at the end of the test.
class TemporaryFile {
public:
    explicit TemporaryFile(const std::vector<unsigned char>& content) {
        wchar_t folder[MAX_PATH + 1]{};
        wchar_t name[MAX_PATH + 1]{};
        CHECK(GetTempPathW(MAX_PATH + 1, folder) != 0);
        CHECK(GetTempFileNameW(folder, L"gv", 0, name) != 0);
        path_ = name;
        const HANDLE file = CreateFileW(name, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
        CHECK(file != INVALID_HANDLE_VALUE);
        DWORD written = 0;
        CHECK(WriteFile(file, content.data(), static_cast<DWORD>(content.size()), &written,
                        nullptr));
        CloseHandle(file);
    }
    ~TemporaryFile() { DeleteFileW(path_.c_str()); }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    const std::wstring& path() const { return path_; }

private:
    std::wstring path_;
};
