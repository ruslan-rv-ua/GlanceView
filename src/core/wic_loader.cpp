#include "core/wic_loader.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <new>
#include <optional>
#include <utility>

#include "core/orientation.h"
#include "core/viewport.h"

// Part of wincodec.h in the Windows SDK, but missing in the MinGW headers.
MIDL_INTERFACE("3B16811B-6A43-4ec9-B713-3D5A0C13B940")
IWICBitmapSourceTransform : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CopyPixels(const WICRect* rectangle, UINT width, UINT height,
                                                 WICPixelFormatGUID* format,
                                                 WICBitmapTransformOptions transform, UINT stride,
                                                 UINT bufferSize, BYTE* buffer) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetClosestSize(UINT* width, UINT* height) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetClosestPixelFormat(WICPixelFormatGUID* format) = 0;
    virtual HRESULT STDMETHODCALLTYPE DoesSupportTransform(WICBitmapTransformOptions transform,
                                                           BOOL* supported) = 0;
};
__CRT_UUID_DECL(IWICBitmapSourceTransform, 0x3b16811b, 0x6a43, 0x4ec9, 0xb7, 0x13, 0x3d, 0x5a, 0x0c,
                0x13, 0xb9, 0x40)

namespace glanceview {
namespace {

using Microsoft::WRL::ComPtr;

// Not in the MinGW headers either.
constexpr GUID kContainerFormatJxl{
    0xfec14e3f, 0x427a, 0x4736, {0xaa, 0xe6, 0x27, 0xed, 0x84, 0xf6, 0x93, 0x22}};

class FileHandle {
public:
    explicit FileHandle(HANDLE handle) : handle_(handle) {}
    ~FileHandle() {
        if (valid()) {
            CloseHandle(handle_);
        }
    }
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    bool valid() const { return handle_ != INVALID_HANDLE_VALUE; }
    HANDLE get() const { return handle_; }

private:
    HANDLE handle_;
};

std::optional<std::uint32_t> readNumber(IWICMetadataQueryReader* reader, const wchar_t* name) {
    PROPVARIANT value;
    PropVariantInit(&value);
    std::optional<std::uint32_t> number;
    if (SUCCEEDED(reader->GetMetadataByName(name, &value))) {
        switch (value.vt) {
            case VT_UI1:
                number = value.bVal;
                break;
            case VT_UI2:
                number = value.uiVal;
                break;
            case VT_UI4:
                number = value.ulVal;
                break;
            default:
                break;
        }
    }
    PropVariantClear(&value);
    return number;
}

unsigned int readOrientation(IWICBitmapFrameDecode* frame, const GUID& container) {
    // These codecs turn the picture themselves; the EXIF value would turn it a second time.
    if (container == GUID_ContainerFormatHeif || container == kContainerFormatJxl) {
        return 1;
    }
    ComPtr<IWICMetadataQueryReader> reader;
    if (FAILED(frame->GetMetadataQueryReader(&reader))) {
        return 1;
    }
    const std::uint32_t value = readNumber(reader.Get(), L"System.Photo.Orientation").value_or(1);
    return value >= 1 && value <= 8 ? value : 1;
}

// Bytes of a 32-bit image, or nothing if WIC cannot address such a buffer.
std::optional<UINT> bufferSize(ImageSize size) {
    const std::uint64_t pixels = std::uint64_t{size.width} * size.height;
    if (pixels > std::numeric_limits<UINT>::max() / kBytesPerPixel) {
        return std::nullopt;
    }
    return static_cast<UINT>(pixels * kBytesPerPixel);
}

HRESULT chooseFrame(IWICBitmapDecoder* decoder, const GUID& container,
                    ComPtr<IWICBitmapFrameDecode>& chosen) {
    if (container != GUID_ContainerFormatIco) {
        return decoder->GetFrame(0, &chosen);
    }
    UINT count = 0;
    HRESULT result = decoder->GetFrameCount(&count);
    std::uint64_t largestArea = 0;
    for (UINT i = 0; SUCCEEDED(result) && i < count; ++i) {
        ComPtr<IWICBitmapFrameDecode> frame;
        UINT width = 0;
        UINT height = 0;
        result = decoder->GetFrame(i, &frame);
        if (SUCCEEDED(result)) {
            result = frame->GetSize(&width, &height);
        }
        const std::uint64_t area = std::uint64_t{width} * height;
        if (SUCCEEDED(result) && area > largestArea) {
            largestArea = area;
            chosen = frame;
        }
    }
    return SUCCEEDED(result) && !chosen ? WINCODEC_ERR_FRAMEMISSING : result;
}

bool isIndexed(const GUID& format) {
    return format == GUID_WICPixelFormat1bppIndexed || format == GUID_WICPixelFormat2bppIndexed ||
           format == GUID_WICPixelFormat4bppIndexed || format == GUID_WICPixelFormat8bppIndexed;
}

// The JPEG codec divides both sides by a whole number and rounds up, so its picture covers a little
// more than the image. Returns how far that moves the far edge, in pixels of the target.
double edgeShift(std::uint32_t full, std::uint32_t scaled, std::uint32_t target) {
    const double divisor = std::round(static_cast<double>(full) / scaled);
    return std::abs(divisor * scaled - full) / full * target;
}

// More would be visible as a jump when the full resolution replaces the reduced picture.
constexpr double kMaxEdgeShift = 0.25;

// Lets the codec itself decode a smaller picture, not smaller than the target. This is much faster
// for JPEG. Returns null when the codec cannot do it; the caller then uses the full frame, which
// also reports the error of a damaged file.
ComPtr<IWICBitmapSource> decodeScaled(IWICImagingFactory* factory, IWICBitmapFrameDecode* frame,
                                      ImageSize full, ImageSize target) {
    ComPtr<IWICBitmapSourceTransform> transform;
    if (FAILED(frame->QueryInterface(IID_PPV_ARGS(&transform)))) {
        return nullptr;
    }

    // The closest size may be below the requested one or not exact enough, so ask for more.
    ImageSize scaled;
    for (std::uint64_t factor = 1;; factor *= 2) {
        const std::uint64_t width = target.width * factor;
        const std::uint64_t height = target.height * factor;
        if (width >= full.width || height >= full.height) {
            return nullptr;
        }
        UINT closestWidth = static_cast<UINT>(width);
        UINT closestHeight = static_cast<UINT>(height);
        if (FAILED(transform->GetClosestSize(&closestWidth, &closestHeight))) {
            return nullptr;
        }
        if (closestWidth >= target.width && closestHeight >= target.height &&
            edgeShift(full.width, closestWidth, target.width) <= kMaxEdgeShift &&
            edgeShift(full.height, closestHeight, target.height) <= kMaxEdgeShift) {
            scaled = {closestWidth, closestHeight};
            break;
        }
    }
    if (scaled.width >= full.width || scaled.height >= full.height) {
        return nullptr;
    }

    WICPixelFormatGUID format{};
    if (FAILED(frame->GetPixelFormat(&format)) ||
        FAILED(transform->GetClosestPixelFormat(&format)) || isIndexed(format)) {
        return nullptr;
    }

    ComPtr<IWICBitmap> bitmap;
    if (FAILED(factory->CreateBitmap(scaled.width, scaled.height, format, WICBitmapCacheOnDemand,
                                     &bitmap))) {
        return nullptr;
    }
    {
        ComPtr<IWICBitmapLock> lock;
        UINT stride = 0;
        UINT size = 0;
        BYTE* data = nullptr;
        if (FAILED(bitmap->Lock(nullptr, WICBitmapLockWrite, &lock)) ||
            FAILED(lock->GetStride(&stride)) || FAILED(lock->GetDataPointer(&size, &data)) ||
            FAILED(transform->CopyPixels(nullptr, scaled.width, scaled.height, &format,
                                         WICBitmapTransformRotate0, stride, size, data))) {
            return nullptr;
        }
    }
    return bitmap;
}

HRESULT toPremultiplied(IWICImagingFactory* factory, ComPtr<IWICBitmapSource>& source) {
    ComPtr<IWICFormatConverter> converter;
    HRESULT result = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(result)) {
        result = converter->Initialize(source.Get(), GUID_WICPixelFormat32bppPBGRA,
                                       WICBitmapDitherTypeNone, nullptr, 0.0,
                                       WICBitmapPaletteTypeCustom);
    }
    if (SUCCEEDED(result)) {
        source = converter;
    }
    return result;
}

// A GIF frame may cover only a part of the picture. The rest is transparent.
struct GifCanvas {
    ImageSize size;
    UINT left = 0;
    UINT top = 0;
};

std::optional<GifCanvas> readGifCanvas(IWICBitmapDecoder* decoder, IWICBitmapFrameDecode* frame,
                                       ImageSize frameSize) {
    ComPtr<IWICMetadataQueryReader> screen;
    ComPtr<IWICMetadataQueryReader> position;
    if (FAILED(decoder->GetMetadataQueryReader(&screen)) ||
        FAILED(frame->GetMetadataQueryReader(&position))) {
        return std::nullopt;
    }
    const GifCanvas canvas{{readNumber(screen.Get(), L"/logscrdesc/Width").value_or(0),
                            readNumber(screen.Get(), L"/logscrdesc/Height").value_or(0)},
                           readNumber(position.Get(), L"/imgdesc/Left").value_or(0),
                           readNumber(position.Get(), L"/imgdesc/Top").value_or(0)};
    if (canvas.size.width == 0 || canvas.size.height == 0 ||
        (canvas.size == frameSize && canvas.left == 0 && canvas.top == 0)) {
        return std::nullopt;
    }
    return canvas;
}

// The source must be 32bppPBGRA. Parts of the frame outside the canvas are cut off.
HRESULT placeOnCanvas(IWICImagingFactory* factory, const GifCanvas& canvas, ImageSize frameSize,
                      ComPtr<IWICBitmapSource>& source) {
    if (!bufferSize(canvas.size)) {
        return E_OUTOFMEMORY;
    }
    ComPtr<IWICBitmap> bitmap;
    HRESULT result =
        factory->CreateBitmap(canvas.size.width, canvas.size.height, GUID_WICPixelFormat32bppPBGRA,
                              WICBitmapCacheOnDemand, &bitmap);
    if (FAILED(result)) {
        return result;
    }
    {
        ComPtr<IWICBitmapLock> lock;
        UINT stride = 0;
        UINT size = 0;
        BYTE* data = nullptr;
        result = bitmap->Lock(nullptr, WICBitmapLockWrite, &lock);
        if (SUCCEEDED(result)) {
            result = lock->GetStride(&stride);
        }
        if (SUCCEEDED(result)) {
            result = lock->GetDataPointer(&size, &data);
        }
        if (FAILED(result)) {
            return result;
        }
        std::memset(data, 0, size);
        if (canvas.left < canvas.size.width && canvas.top < canvas.size.height) {
            const UINT width = std::min(frameSize.width, canvas.size.width - canvas.left);
            const UINT height = std::min(frameSize.height, canvas.size.height - canvas.top);
            const WICRect part{0, 0, static_cast<INT>(width), static_cast<INT>(height)};
            const UINT offset = canvas.top * stride + canvas.left * kBytesPerPixel;
            result = source->CopyPixels(&part, stride, size - offset, data + offset);
            if (FAILED(result)) {
                return result;
            }
        }
    }
    source = bitmap;
    return S_OK;
}

HRESULT decode(IWICImagingFactory* factory, const std::wstring& path, const DecodeOptions& options,
               ImageData& image) {
    const FileHandle file(CreateFileW(path.c_str(), GENERIC_READ,
                                      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                      nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!file.valid()) {
        return HRESULT_FROM_WIN32(GetLastError());
    }

    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT result =
        factory->CreateDecoderFromFileHandle(reinterpret_cast<ULONG_PTR>(file.get()), nullptr,
                                             WICDecodeMetadataCacheOnDemand, &decoder);
    if (FAILED(result)) {
        return result;
    }
    result = decoder->GetContainerFormat(&image.containerFormat);
    if (FAILED(result)) {
        return result;
    }
    ComPtr<IWICBitmapFrameDecode> frame;
    result = chooseFrame(decoder.Get(), image.containerFormat, frame);
    if (FAILED(result)) {
        return result;
    }
    ImageSize frameSize;
    UINT width = 0;
    UINT height = 0;
    result = frame->GetSize(&width, &height);
    if (FAILED(result)) {
        return result;
    }
    if (width == 0 || height == 0) {
        return WINCODEC_ERR_BADIMAGE;
    }
    frameSize = {width, height};

    std::optional<GifCanvas> canvas;
    if (image.containerFormat == GUID_ContainerFormatGif) {
        canvas = readGifCanvas(decoder.Get(), frame.Get(), frameSize);
    }

    // "Stored" sizes are before orientation, all others after it.
    const unsigned int orientation = readOrientation(frame.Get(), image.containerFormat);
    const ImageSize storedFull = canvas ? canvas->size : frameSize;
    image.originalSize = orientedSize(storedFull, orientation);
    image.size = targetSize(image.originalSize, options);
    image.reduced = options.sideLimit != 0 && std::max(image.originalSize.width,
                                                       image.originalSize.height) > options.sideLimit;
    const ImageSize storedTarget = orientedSize(image.size, orientation);  // swaps back

    const std::optional<UINT> bytes = bufferSize(image.size);
    if (!bytes) {
        return E_OUTOFMEMORY;
    }

    ComPtr<IWICBitmapSource> source;
    ImageSize sourceSize = storedFull;
    if (!canvas && storedTarget != storedFull) {
        source = decodeScaled(factory, frame.Get(), storedFull, storedTarget);
    }
    if (source) {
        result = source->GetSize(&width, &height);
        if (FAILED(result)) {
            return result;
        }
        sourceSize = {width, height};
    } else {
        source = frame;
    }

    result = toPremultiplied(factory, source);
    if (SUCCEEDED(result) && canvas) {
        result = placeOnCanvas(factory, *canvas, frameSize, source);
    }
    if (SUCCEEDED(result) && sourceSize != storedTarget) {
        ComPtr<IWICBitmapScaler> scaler;
        result = factory->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(result)) {
            result = scaler->Initialize(source.Get(), storedTarget.width, storedTarget.height,
                                        WICBitmapInterpolationModeFant);
        }
        source = scaler;
    }
    if (FAILED(result)) {
        return result;
    }

    std::unique_ptr<BYTE[]> pixels(new (std::nothrow) BYTE[*bytes]);
    if (!pixels) {
        return E_OUTOFMEMORY;
    }
    result = source->CopyPixels(nullptr, storedTarget.width * kBytesPerPixel, *bytes, pixels.get());
    if (FAILED(result)) {
        return result;
    }
    if (orientation != 1) {
        std::unique_ptr<BYTE[]> upright(new (std::nothrow) BYTE[*bytes]);
        if (!upright) {
            return E_OUTOFMEMORY;
        }
        copyUpright(reinterpret_cast<const std::uint32_t*>(pixels.get()), storedTarget, orientation,
                    reinterpret_cast<std::uint32_t*>(upright.get()));
        pixels = std::move(upright);
    }
    image.pixels = std::move(pixels);
    return S_OK;
}

}  // namespace

ImageSize targetSize(ImageSize original, const DecodeOptions& options) {
    if (original.width == 0 || original.height == 0) {
        return original;
    }
    ImageSize box = original;
    if (options.fitInto.width != 0 && options.fitInto.height != 0) {
        box.width = std::min(box.width, options.fitInto.width);
        box.height = std::min(box.height, options.fitInto.height);
    }
    if (options.sideLimit != 0) {
        box.width = std::min(box.width, options.sideLimit);
        box.height = std::min(box.height, options.sideLimit);
    }
    return fitInto(original, box);
}

ErrorKind classifyError(HRESULT code) {
    switch (code) {
        case HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND):
        case HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND):
        case HRESULT_FROM_WIN32(ERROR_INVALID_NAME):
        case HRESULT_FROM_WIN32(ERROR_DIRECTORY):  // a file used as a folder
        case HRESULT_FROM_WIN32(ERROR_FILENAME_EXCED_RANGE):
        case HRESULT_FROM_WIN32(ERROR_BAD_NETPATH):
        case HRESULT_FROM_WIN32(ERROR_BAD_NET_NAME):
            return ErrorKind::NotFound;
        case E_ACCESSDENIED:
        case HRESULT_FROM_WIN32(ERROR_SHARING_VIOLATION):
        case HRESULT_FROM_WIN32(ERROR_LOCK_VIOLATION):
            return ErrorKind::AccessDenied;
        case WINCODEC_ERR_COMPONENTNOTFOUND:
        case WINCODEC_ERR_UNKNOWNIMAGEFORMAT:
        case WINCODEC_ERR_UNSUPPORTEDVERSION:
        case WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT:
        case WINCODEC_ERR_UNSUPPORTEDOPERATION:
        case WINCODEC_ERR_COMPONENTINITIALIZEFAILURE:
            return ErrorKind::Unsupported;
        case WINCODEC_ERR_BADIMAGE:
        case WINCODEC_ERR_BADHEADER:
        case WINCODEC_ERR_BADMETADATAHEADER:
        case WINCODEC_ERR_BADSTREAMDATA:
        case WINCODEC_ERR_FRAMEMISSING:
        case WINCODEC_ERR_STREAMREAD:
        case HRESULT_FROM_WIN32(ERROR_HANDLE_EOF):
            return ErrorKind::Corrupt;
        case E_OUTOFMEMORY:
        case WINCODEC_ERR_IMAGESIZEOUTOFRANGE:
        case HRESULT_FROM_WIN32(ERROR_ARITHMETIC_OVERFLOW):
        case HRESULT_FROM_WIN32(ERROR_NOT_ENOUGH_MEMORY):
        case HRESULT_FROM_WIN32(ERROR_COMMITMENT_LIMIT):
            return ErrorKind::OutOfMemory;
        default:
            return ErrorKind::Other;
    }
}

HRESULT createWicFactory(ComPtr<IWICImagingFactory>& factory) {
    return CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                            IID_PPV_ARGS(factory.ReleaseAndGetAddressOf()));
}

DecodeResult decodeImage(IWICImagingFactory* factory, const std::wstring& path,
                         const DecodeOptions& options) {
    ImageData image;
    const HRESULT result = decode(factory, path, options, image);
    if (FAILED(result)) {
        return DecodeError{classifyError(result), result};
    }
    return DecodeResult(std::move(image));
}

}  // namespace glanceview
