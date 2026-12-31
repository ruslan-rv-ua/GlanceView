#include <windows.h>

#include <cstdio>
#include <string>
#include <variant>
#include <vector>

#include "core/folder_list.h"
#include "test_runner.h"

using namespace glanceview;

namespace {

using Names = std::vector<std::wstring>;

// A folder in the temporary folder that is deleted with its files and subfolders after the test.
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
        for (auto file = files_.rbegin(); file != files_.rend(); ++file) {
            SetFileAttributesW(file->c_str(), FILE_ATTRIBUTE_NORMAL);
            if (!DeleteFileW(file->c_str())) {
                RemoveDirectoryW(file->c_str());
            }
        }
        RemoveDirectoryW(path_.c_str());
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
        files_.push_back(path(name));
    }

private:
    std::wstring path_;
    std::vector<std::wstring> files_;
};

FolderList listed(const std::wstring& path) {
    FolderResult result = listTarget(path);
    if (const auto* error = std::get_if<DecodeError>(&result)) {
        std::printf("listing failed: 0x%08lx\n", static_cast<unsigned long>(error->code));
        CHECK(false);
        return {};
    }
    return std::get<FolderList>(std::move(result));
}

bool failsWith(const std::wstring& path, ErrorKind kind) {
    const FolderResult result = listTarget(path);
    const auto* error = std::get_if<DecodeError>(&result);
    if (error == nullptr) {
        std::printf("listed without an error\n");
        return false;
    }
    std::printf("error: 0x%08lx\n", static_cast<unsigned long>(error->code));
    return error->kind == kind && FAILED(error->code);
}

}  // namespace

TEST_CASE(folder_extensions_of_the_list) {
    for (const wchar_t* name :
         {L"a.jpg", L"a.jpeg", L"a.jpe", L"a.jfif", L"a.png", L"a.bmp", L"a.dib", L"a.gif", L"a.tif",
          L"a.tiff", L"a.ico", L"a.webp", L"a.heic", L"a.heif", L"a.avif", L"a.jxl"}) {
        CHECK(hasListedExtension(name));
    }
}

TEST_CASE(folder_extensions_ignore_letter_case) {
    CHECK(hasListedExtension(L"ФОТО.JPG"));
    CHECK(hasListedExtension(L"photo.old.Png"));
}

TEST_CASE(folder_extensions_reject_other_names) {
    for (const wchar_t* name : {L"", L"jpg", L"photo", L"photo.", L"a.txt", L"a.jp", L"a.jpgx",
                                L"a.jpg.bak", L"a.svg", L"a.jpg "}) {
        CHECK(!hasListedExtension(name));
    }
}

TEST_CASE(folder_sorts_like_explorer) {
    const FolderList list(
        L"C:\\f", {L"img10.jpg", L"IMG2.jpg", L"img1.jpg", L"яблуко.jpg", L"абрикос.jpg"});
    CHECK((list.names() ==
           Names{L"img1.jpg", L"IMG2.jpg", L"img10.jpg", L"абрикос.jpg", L"яблуко.jpg"}));
    CHECK(list.index() == 0);
    CHECK(list.currentPath() == L"C:\\f\\img1.jpg");
}

TEST_CASE(folder_finds_opened_file_ignoring_letter_case) {
    const FolderList list(L"C:\\f", {L"b.jpg", L"Фото.JPG", L"a.jpg"}, L"фОТО.jpg");
    CHECK(list.size() == 3);
    CHECK(list.index() == 2);
    CHECK(list.currentPath() == L"C:\\f\\Фото.JPG");
}

TEST_CASE(folder_adds_opened_file_at_its_sorted_place) {
    const FolderList list(L"C:\\f", {L"img10.jpg", L"img1.jpg"}, L"img2.dat");
    CHECK((list.names() == Names{L"img1.jpg", L"img2.dat", L"img10.jpg"}));
    CHECK(list.index() == 1);
}

TEST_CASE(folder_path_in_drive_root_has_one_backslash) {
    CHECK(FolderList(L"C:\\", {L"a.jpg"}).currentPath() == L"C:\\a.jpg");
}

TEST_CASE(folder_navigation_with_loop) {
    FolderList list(L"C:\\f", {L"1.jpg", L"2.jpg", L"3.jpg"}, L"2.jpg");
    CHECK(list.next(true));
    CHECK(list.index() == 2);
    CHECK(list.next(true));
    CHECK(list.index() == 0);
    CHECK(list.previous(true));
    CHECK(list.index() == 2);
    CHECK(list.previous(true));
    CHECK(list.index() == 1);
}

TEST_CASE(folder_navigation_without_loop) {
    FolderList list(L"C:\\f", {L"1.jpg", L"2.jpg"});
    CHECK(!list.previous(false));
    CHECK(list.index() == 0);
    CHECK(list.next(false));
    CHECK(list.index() == 1);
    CHECK(!list.next(false));
    CHECK(list.index() == 1);
    CHECK(list.previous(false));
    CHECK(list.index() == 0);
}

TEST_CASE(folder_first_and_last) {
    FolderList list(L"C:\\f", {L"1.jpg", L"2.jpg", L"3.jpg"}, L"2.jpg");
    CHECK(list.last());
    CHECK(list.index() == 2);
    CHECK(!list.last());
    CHECK(list.first());
    CHECK(list.index() == 0);
    CHECK(!list.first());
}

TEST_CASE(folder_navigation_in_empty_list) {
    FolderList list;
    for (const bool loop : {false, true}) {
        CHECK(!list.next(loop));
        CHECK(!list.previous(loop));
    }
    CHECK(!list.first());
    CHECK(!list.last());
    CHECK(list.index() == 0);
    CHECK(list.currentPath().empty());
}

TEST_CASE(folder_navigation_with_one_entry) {
    FolderList list(L"C:\\f", {L"1.jpg"});
    for (const bool loop : {false, true}) {
        CHECK(!list.next(loop));
        CHECK(!list.previous(loop));
    }
    CHECK(!list.first());
    CHECK(!list.last());
    CHECK(list.currentPath() == L"C:\\f\\1.jpg");
}

TEST_CASE(folder_list_before_the_scan_has_only_the_opened_file) {
    const FolderList list = listOpenedFile(L"C:\\немає\\фото 1.jpg");
    CHECK((list.names() == Names{L"фото 1.jpg"}));
    CHECK(list.currentPath() == L"C:\\немає\\фото 1.jpg");
    CHECK(listOpenedFile(L"").empty());
}

TEST_CASE(folder_display_name_is_the_last_part_of_the_path) {
    CHECK(displayName(L"C:\\Фото\\літо 1.jpg") == L"літо 1.jpg");
    CHECK(displayName(L"C:/photos/a.jpg") == L"a.jpg");
    CHECK(displayName(L"a.jpg") == L"a.jpg");
}

TEST_CASE(folder_display_name_of_a_folder) {
    CHECK(displayName(L"C:\\Фото") == L"Фото");
    CHECK(displayName(L"C:\\Фото\\") == L"Фото");
}

TEST_CASE(folder_display_name_of_a_drive_root_is_the_path) {
    CHECK(displayName(L"C:\\") == L"C:\\");
}

// Launch edge cases of doc-1 §3.1.

TEST_CASE(launch_without_path_gives_empty_list) {
    CHECK(listed(L"").empty());
}

TEST_CASE(launch_folder_lists_only_visible_images) {
    TemporaryFolder folder;
    folder.addFile(L"фото 10.JPG");
    folder.addFile(L"фото 2.png");
    folder.addFile(L"notes.txt");
    folder.addFile(L"hidden.jpg", FILE_ATTRIBUTE_HIDDEN);
    folder.addFile(L"system.jpg", FILE_ATTRIBUTE_SYSTEM);
    folder.addFolder(L"folder.jpg");
    CHECK(isFolder(folder.path()));
    // Also with the trailing backslash.
    for (const std::wstring& path : {folder.path(), folder.path(L"")}) {
        const FolderList list = listed(path);
        CHECK((list.names() == Names{L"фото 2.png", L"фото 10.JPG"}));
        CHECK(list.currentPath() == folder.path(L"фото 2.png"));
    }
}

TEST_CASE(launch_file_lists_its_folder) {
    TemporaryFolder folder;
    folder.addFile(L"а.jpg");
    folder.addFile(L"Б.jpg");
    folder.addFile(L"в.jpg");
    CHECK(!isFolder(folder.path(L"Б.jpg")));
    const FolderList list = listed(folder.path(L"б.JPG"));
    CHECK(list.size() == 3);
    CHECK(list.index() == 1);
    CHECK(list.currentPath() == folder.path(L"Б.jpg"));
}

TEST_CASE(launch_relative_file_name) {
    // CTest runs the tests in tests/data.
    const FolderList list = listed(L"фото.jpg");
    CHECK(list.size() > 1);
    const std::wstring path = list.currentPath();
    CHECK(path.size() > 3 && path[1] == L':');
    CHECK(path.ends_with(L"\\tests\\data\\фото.jpg"));
}

TEST_CASE(launch_missing_file_keeps_its_place_among_the_images) {
    TemporaryFolder folder;
    folder.addFile(L"1.jpg");
    folder.addFile(L"3.jpg");
    FolderList list = listed(folder.path(L"2.jpg"));
    CHECK((list.names() == Names{L"1.jpg", L"2.jpg", L"3.jpg"}));
    CHECK(list.index() == 1);
    CHECK(list.next(false));
    CHECK(list.currentPath() == folder.path(L"3.jpg"));
}

TEST_CASE(launch_missing_folder_is_not_found) {
    TemporaryFolder folder;
    CHECK(failsWith(folder.path(L"none\\1.jpg"), ErrorKind::NotFound));
    folder.addFile(L"1.jpg");
    CHECK(failsWith(folder.path(L"1.jpg\\2.jpg"), ErrorKind::NotFound));
}

TEST_CASE(launch_missing_folder_with_backslash_lists_its_parent) {
    TemporaryFolder folder;
    folder.addFile(L"1.jpg");
    const FolderList list = listed(folder.path(L"none\\"));
    CHECK((list.names() == Names{L"1.jpg", L"none"}));
    CHECK(list.currentPath() == folder.path(L"none"));
}

TEST_CASE(launch_corrupt_image_is_listed) {
    FolderList list = listed(L"corrupt.jpg");
    CHECK(list.currentPath().ends_with(L"\\corrupt.jpg"));
    CHECK(list.next(true));
}

TEST_CASE(launch_folder_without_images_gives_empty_list) {
    TemporaryFolder folder;
    CHECK(listed(folder.path()).empty());
    folder.addFile(L"notes.txt");
    CHECK(listed(folder.path()).empty());
}

TEST_CASE(launch_unlisted_extension_takes_its_sorted_place) {
    TemporaryFolder folder;
    folder.addFile(L"1.jpg");
    folder.addFile(L"2.dat");
    folder.addFile(L"3.jpg");
    folder.addFile(L"4.dat");
    const FolderList list = listed(folder.path(L"2.dat"));
    CHECK((list.names() == Names{L"1.jpg", L"2.dat", L"3.jpg"}));
    CHECK(list.index() == 1);
}

TEST_CASE(launch_hidden_and_system_files_open_when_passed) {
    TemporaryFolder folder;
    folder.addFile(L"1.jpg");
    folder.addFile(L"Hidden.jpg", FILE_ATTRIBUTE_HIDDEN);
    folder.addFile(L"System.jpg", FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_HIDDEN);
    const FolderList hidden = listed(folder.path(L"hidden.jpg"));
    CHECK((hidden.names() == Names{L"1.jpg", L"Hidden.jpg"}));
    CHECK(hidden.index() == 1);
    CHECK((listed(folder.path(L"system.jpg")).names() == Names{L"1.jpg", L"System.jpg"}));
}

TEST_CASE(launch_short_name_is_not_listed_twice) {
    TemporaryFolder folder;
    folder.addFile(L"a long file name.jpg");
    wchar_t shortPath[MAX_PATH + 1]{};
    CHECK(GetShortPathNameW(folder.path(L"a long file name.jpg").c_str(), shortPath,
                            MAX_PATH + 1) != 0);
    // Same as the long name on volumes without short names.
    CHECK((listed(shortPath).names() == Names{L"a long file name.jpg"}));
}

TEST_CASE(launch_file_deleted_after_the_scan_stays_in_the_list) {
    TemporaryFolder folder;
    folder.addFile(L"1.jpg");
    folder.addFile(L"2.jpg");
    FolderList list = listed(folder.path());
    CHECK(DeleteFileW(folder.path(L"2.jpg").c_str()));
    CHECK(list.next(false));
    CHECK(list.currentPath() == folder.path(L"2.jpg"));
    CHECK(list.previous(false));
}

TEST_CASE(launch_path_longer_than_max_path) {
    // The prefix allows long paths even when they are not enabled in Windows.
    TemporaryFolder folder;
    const std::wstring part(200, L'д');
    const std::wstring prefix = L"\\\\?\\";
    const std::wstring outer = prefix + folder.path(part);
    const std::wstring inner = outer + L"\\" + part;
    const std::wstring file = inner + L"\\фото.jpg";
    CHECK(CreateDirectoryW(outer.c_str(), nullptr));
    CHECK(CreateDirectoryW(inner.c_str(), nullptr));
    const HANDLE handle = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                      FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(handle != INVALID_HANDLE_VALUE);
    CloseHandle(handle);

    CHECK(listed(file).currentPath() == file);
    CHECK(listed(inner).currentPath() == file);

    // Without the prefix it depends on the settings of Windows: the image or a typed error.
    const std::wstring plain = file.substr(prefix.size());
    const FolderResult result = listTarget(plain);
    if (const auto* list = std::get_if<FolderList>(&result)) {
        CHECK(list->currentPath() == plain);
    } else {
        CHECK(std::get<DecodeError>(result).kind == ErrorKind::NotFound);
    }
    CHECK(listOpenedFile(plain).currentPath() == plain);

    CHECK(DeleteFileW(file.c_str()));
    CHECK(RemoveDirectoryW(inner.c_str()));
    CHECK(RemoveDirectoryW(outer.c_str()));
}
