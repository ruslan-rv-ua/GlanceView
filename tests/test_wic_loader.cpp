#include <windows.h>

#include <cstdint>
#include <cstdlib>
#include <string>
#include <variant>
#include <vector>

#include "core/wic_loader.h"
#include "test_runner.h"

// CTest runs the tests in tests/data, so the fixtures are opened by name.

using namespace glanceview;

namespace {

struct Wic {
    Wic() {
        CHECK(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)));
        CHECK(SUCCEEDED(createWicFactory(factory)));
    }
    ~Wic() {
        factory.Reset();
        CoUninitialize();
    }
    Wic(const Wic&) = delete;
    Wic& operator=(const Wic&) = delete;

    // An empty image after a failure, so that the checks that follow fail but do not crash.
    ImageData load(const std::wstring& path, const DecodeOptions& options = {}) {
        DecodeResult result = decodeImage(factory.Get(), path, options);
        if (const auto* error = std::get_if<DecodeError>(&result)) {
            std::printf("decoding failed: 0x%08lx\n", static_cast<unsigned long>(error->code));
            return {};
        }
        return std::get<ImageData>(std::move(result));
    }

    bool failsWith(const std::wstring& path, ErrorKind kind, const DecodeOptions& options = {}) {
        const DecodeResult result = decodeImage(factory.Get(), path, options);
        const auto* error = std::get_if<DecodeError>(&result);
        if (error == nullptr) {
            std::printf("decoded without an error\n");
            return false;
        }
        if (error->kind != kind || SUCCEEDED(error->code)) {
            std::printf("unexpected error: 0x%08lx\n", static_cast<unsigned long>(error->code));
            return false;
        }
        return true;
    }

    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
};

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

std::vector<unsigned char> readFixture(const wchar_t* name) {
    std::vector<unsigned char> content(64 * 1024);
    const HANDLE file = CreateFileW(name, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(file != INVALID_HANDLE_VALUE);
    DWORD size = 0;
    CHECK(ReadFile(file, content.data(), static_cast<DWORD>(content.size()), &size, nullptr));
    CloseHandle(file);
    content.resize(size);
    return content;
}

// Compares with 0xAARRGGBB; JPEG and scaling change values a little.
bool pixelIs(const ImageData& image, std::uint32_t x, std::uint32_t y, std::uint32_t expected,
             int tolerance = 6) {
    if (!image.pixels || x >= image.size.width || y >= image.size.height) {
        return false;
    }
    const BYTE* pixel = image.pixels.get() + y * image.stride() + x * kBytesPerPixel;
    for (int channel = 0; channel < 4; ++channel) {
        const int wanted = static_cast<int>((expected >> (8 * channel)) & 0xFF);
        if (std::abs(pixel[channel] - wanted) > tolerance) {
            std::printf("pixel %u,%u is %02x%02x%02x%02x\n", x, y, pixel[3], pixel[2], pixel[1],
                        pixel[0]);
            return false;
        }
    }
    return true;
}

// Red and green above blue and white, checked in the middle of each quarter.
bool showsQuarters(const ImageData& image) {
    const std::uint32_t left = image.size.width / 4;
    const std::uint32_t right = image.size.width * 3 / 4;
    const std::uint32_t top = image.size.height / 4;
    const std::uint32_t bottom = image.size.height * 3 / 4;
    return pixelIs(image, left, top, 0xFFFF0000) && pixelIs(image, right, top, 0xFF00FF00) &&
           pixelIs(image, left, bottom, 0xFF0000FF) && pixelIs(image, right, bottom, 0xFFFFFFFF);
}

void checkOrientations(const DecodeOptions& options, ImageSize expected) {
    Wic wic;
    for (int orientation = 1; orientation <= 8; ++orientation) {
        const ImageData image =
            wic.load(L"orientation_" + std::to_wstring(orientation) + L".jpg", options);
        CHECK((image.originalSize == ImageSize{96, 64}));
        CHECK(image.size == expected);
        CHECK(!image.reduced);
        CHECK(showsQuarters(image));
    }
}

}  // namespace

TEST_CASE(wic_target_size_keeps_small_images) {
    CHECK((targetSize({800, 600}, {}) == ImageSize{800, 600}));
    CHECK((targetSize({800, 600}, {.fitInto = {1920, 1080}}) == ImageSize{800, 600}));
    CHECK((targetSize({800, 600}, {.sideLimit = 800}) == ImageSize{800, 600}));
}

TEST_CASE(wic_target_size_fits_proportionally) {
    CHECK((targetSize({8000, 4500}, {.fitInto = {1920, 1080}}) == ImageSize{1920, 1080}));
    CHECK((targetSize({1000, 4000}, {.fitInto = {1920, 1080}}) == ImageSize{270, 1080}));
    CHECK((targetSize({4000, 1001}, {.fitInto = {1920, 1080}}) == ImageSize{1920, 480}));
    CHECK((targetSize({40000, 1000}, {.sideLimit = 16384}) == ImageSize{16384, 410}));
    CHECK((targetSize({40000, 1000}, {.fitInto = {20000, 20000}, .sideLimit = 16384}) ==
           ImageSize{16384, 410}));
}

TEST_CASE(wic_target_size_is_at_least_one_pixel) {
    CHECK((targetSize({100000, 1}, {.fitInto = {1920, 1080}}) == ImageSize{1920, 1}));
    CHECK((targetSize({1, 100000}, {.fitInto = {1920, 1080}}) == ImageSize{1, 1080}));
}

TEST_CASE(wic_orientations_at_full_size) {
    checkOrientations({}, {96, 64});
}

TEST_CASE(wic_orientations_scaled_by_the_codec) {
    checkOrientations({.fitInto = {48, 48}}, {48, 32});
}

TEST_CASE(wic_orientations_scaled_by_codec_and_scaler) {
    checkOrientations({.fitInto = {30, 100}}, {30, 20});
}

TEST_CASE(wic_orientations_scaled_by_the_scaler_only) {
    checkOrientations({.fitInto = {90, 60}}, {90, 60});
}

TEST_CASE(wic_reports_the_container_format) {
    Wic wic;
    CHECK(wic.load(L"orientation_1.jpg").containerFormat == GUID_ContainerFormatJpeg);
    CHECK(wic.load(L"alpha.png").containerFormat == GUID_ContainerFormatPng);
}

TEST_CASE(wic_png_alpha_is_premultiplied) {
    Wic wic;
    const ImageData image = wic.load(L"alpha.png");
    CHECK((image.size == ImageSize{12, 4}));
    CHECK(pixelIs(image, 1, 1, 0xFFFF0000, 0));
    CHECK(pixelIs(image, 6, 1, 0x80800000, 1));
    CHECK(pixelIs(image, 10, 1, 0x00000000, 0));
}

TEST_CASE(wic_png_alpha_is_premultiplied_when_reduced) {
    Wic wic;
    const ImageData image = wic.load(L"alpha.png", {.fitInto = {6, 6}});
    CHECK((image.size == ImageSize{6, 2}));
    CHECK((image.originalSize == ImageSize{12, 4}));
    CHECK(pixelIs(image, 0, 0, 0xFFFF0000, 1));
    CHECK(pixelIs(image, 5, 0, 0x00000000, 1));
}

TEST_CASE(wic_gif_partial_frame_is_placed_on_the_screen) {
    Wic wic;
    const ImageData image = wic.load(L"partial_frame.gif");
    CHECK((image.size == ImageSize{32, 16}));
    CHECK((image.originalSize == ImageSize{32, 16}));
    CHECK(pixelIs(image, 10, 4, 0xFF00FF00, 0));
    CHECK(pixelIs(image, 17, 9, 0xFF00FF00, 0));
    CHECK(pixelIs(image, 9, 4, 0, 0));
    CHECK(pixelIs(image, 10, 3, 0, 0));
    CHECK(pixelIs(image, 18, 9, 0, 0));
    CHECK(pixelIs(image, 17, 10, 0, 0));
}

TEST_CASE(wic_gif_partial_frame_when_reduced) {
    Wic wic;
    const ImageData image = wic.load(L"partial_frame.gif", {.fitInto = {16, 16}});
    CHECK((image.size == ImageSize{16, 8}));
    CHECK((image.originalSize == ImageSize{32, 16}));
    CHECK(pixelIs(image, 6, 3, 0xFF00FF00, 1));
    CHECK(pixelIs(image, 1, 1, 0, 0));
}

TEST_CASE(wic_gif_frame_outside_the_screen_is_cut_off) {
    std::vector<unsigned char> gif = readFixture(L"partial_frame.gif");
    gif[6] = 12;  // screen width: only two columns of the frame remain
    const TemporaryFile file(gif);
    Wic wic;
    const ImageData image = wic.load(file.path());
    CHECK((image.size == ImageSize{12, 16}));
    CHECK(pixelIs(image, 11, 4, 0xFF00FF00, 0));
    CHECK(pixelIs(image, 0, 5, 0, 0));
}

TEST_CASE(wic_icon_uses_the_largest_picture) {
    Wic wic;
    const ImageData image = wic.load(L"two_sizes.ico");
    CHECK((image.size == ImageSize{32, 32}));
    CHECK(pixelIs(image, 16, 16, 0xFF0000FF, 0));
}

TEST_CASE(wic_opens_cyrillic_file_name) {
    Wic wic;
    CHECK(showsQuarters(wic.load(L"фото.jpg")));
}

TEST_CASE(wic_image_above_the_limit_is_reduced_and_marked) {
    Wic wic;
    const ImageData image = wic.load(L"orientation_6.jpg", {.sideLimit = 60});
    CHECK((image.size == ImageSize{60, 40}));
    CHECK((image.originalSize == ImageSize{96, 64}));
    CHECK(image.reduced);
    CHECK(showsQuarters(image));

    CHECK(!wic.load(L"orientation_6.jpg", {.sideLimit = 96}).reduced);
    // Also marked when the requested size alone would be enough.
    CHECK(wic.load(L"orientation_6.jpg", {.fitInto = {30, 30}, .sideLimit = 60}).reduced);
}

TEST_CASE(wic_missing_file_is_not_found) {
    Wic wic;
    CHECK(wic.failsWith(L"no_such_file.jpg", ErrorKind::NotFound));
    CHECK(wic.failsWith(L"no_such_folder\\photo.jpg", ErrorKind::NotFound));
}

TEST_CASE(wic_locked_file_is_access_denied) {
    const TemporaryFile file(readFixture(L"orientation_1.jpg"));
    Wic wic;
    const HANDLE lock = CreateFileW(file.path().c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    CHECK(wic.failsWith(file.path(), ErrorKind::AccessDenied));
    CloseHandle(lock);
    CHECK(showsQuarters(wic.load(file.path())));
}

TEST_CASE(wic_corrupt_jpeg_is_corrupt) {
    Wic wic;
    CHECK(wic.failsWith(L"corrupt.jpg", ErrorKind::Corrupt));
    CHECK(wic.failsWith(L"corrupt.jpg", ErrorKind::Corrupt, {.fitInto = {30, 30}}));
}

TEST_CASE(wic_other_content_is_unsupported) {
    const TemporaryFile text({'h', 'e', 'l', 'l', 'o', ',', ' ', 'w', 'o', 'r', 'l', 'd'});
    const TemporaryFile empty({});
    Wic wic;
    CHECK(wic.failsWith(text.path(), ErrorKind::Unsupported));
    CHECK(wic.failsWith(empty.path(), ErrorKind::Unsupported));
}

TEST_CASE(wic_too_large_image_is_out_of_memory) {
    std::vector<unsigned char> gif = readFixture(L"partial_frame.gif");
    gif[6] = gif[7] = gif[8] = gif[9] = 0xFF;  // screen of 65535x65535
    const TemporaryFile file(gif);
    Wic wic;
    CHECK(wic.failsWith(file.path(), ErrorKind::OutOfMemory));
    CHECK(wic.failsWith(file.path(), ErrorKind::OutOfMemory, {.fitInto = {100, 100}}));
}

TEST_CASE(wic_error_kinds) {
    CHECK(classifyError(E_ACCESSDENIED) == ErrorKind::AccessDenied);
    CHECK(classifyError(WINCODEC_ERR_BADSTREAMDATA) == ErrorKind::Corrupt);
    CHECK(classifyError(E_OUTOFMEMORY) == ErrorKind::OutOfMemory);
    CHECK(classifyError(E_FAIL) == ErrorKind::Other);
}
