#include "ui/d2d_renderer.h"

#include <d2d1helper.h>
#include <dxgi.h>

#include <algorithm>

#include "ui/hud_renderer.h"

namespace glanceview {
namespace {

using Microsoft::WRL::ComPtr;

// Fixed for every monitor, so that one Direct2D unit is one physical pixel.
constexpr float kPixelDpi = 96.0F;

constexpr wchar_t kFontName[] = L"Segoe UI";
constexpr float kFontSize = 20.0F;  // at 100% display scaling, like the margin
constexpr float kTextMargin = 24.0F;

D2D1_COLOR_F toColor(COLORREF color) {
    return D2D1::ColorF(static_cast<float>(GetRValue(color)) / 255.0F,
                        static_cast<float>(GetGValue(color)) / 255.0F,
                        static_cast<float>(GetBValue(color)) / 255.0F);
}

COLORREF readableTextColor(COLORREF background) {
    const int brightness = (299 * GetRValue(background) + 587 * GetGValue(background) +
                            114 * GetBValue(background)) / 1000;
    return brightness < 128 ? RGB(0xE0, 0xE0, 0xE0) : RGB(0x20, 0x20, 0x20);
}

// A minimized window has no area, but a render target needs one.
D2D1_SIZE_U targetPixels(ImageSize clientSize) {
    return D2D1::SizeU(std::max(clientSize.width, 1U), std::max(clientSize.height, 1U));
}

}  // namespace

bool D2dRenderer::isDeviceLost(HRESULT result) {
    return result == D2DERR_RECREATE_TARGET || result == DXGI_ERROR_DEVICE_REMOVED ||
           result == DXGI_ERROR_DEVICE_RESET || result == DXGI_ERROR_DEVICE_HUNG;
}

HRESULT D2dRenderer::initialize(HWND window, COLORREF backgroundColor) {
    window_ = window;
    backgroundColor_ = backgroundColor;
    const HRESULT created =
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, factory_.ReleaseAndGetAddressOf());
    return SUCCEEDED(created) ? createTarget() : created;
}

HRESULT D2dRenderer::recreate() {
    image_.Reset();
    context_.Reset();
    target_.Reset();
    return createTarget();
}

HRESULT D2dRenderer::createTarget() {
    RECT client{};
    if (!GetClientRect(window_, &client)) {
        return HRESULT_FROM_WIN32(GetLastError());
    }
    const ImageSize size{static_cast<std::uint32_t>(client.right),
                         static_cast<std::uint32_t>(client.bottom)};
    ComPtr<ID2D1HwndRenderTarget> target;
    HRESULT result = factory_->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(),
                                     kPixelDpi, kPixelDpi),
        D2D1::HwndRenderTargetProperties(window_, targetPixels(size)), &target);
    if (SUCCEEDED(result)) {
        result = target.As(&context_);
    }
    if (SUCCEEDED(result)) {
        target_ = target;
    }
    return result;
}

std::uint32_t D2dRenderer::maxImageSide() const {
    return target_->GetMaximumBitmapSize();
}

HRESULT D2dRenderer::resize(ImageSize clientSize) {
    return target_->Resize(targetPixels(clientSize));
}

HRESULT D2dRenderer::setImage(const ImageData& image) {
    ComPtr<ID2D1Bitmap> bitmap;
    const HRESULT result = target_->CreateBitmap(
        D2D1::SizeU(image.size.width, image.size.height), image.pixels.get(), image.stride(),
        D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
            kPixelDpi, kPixelDpi),
        &bitmap);
    if (SUCCEEDED(result)) {
        image_ = bitmap;
    }
    return result;
}

HRESULT D2dRenderer::drawBackground() {
    context_->BeginDraw();
    context_->Clear(toColor(backgroundColor_));
    return context_->EndDraw();
}

HRESULT D2dRenderer::drawImage(const ImagePlace& place, const std::wstring& hud) {
    context_->BeginDraw();
    context_->Clear(toColor(backgroundColor_));
    if (image_) {
        const D2D1_RECT_F rect =
            D2D1::RectF(static_cast<float>(place.left), static_cast<float>(place.top),
                        static_cast<float>(place.left) + static_cast<float>(place.size.width),
                        static_cast<float>(place.top) + static_cast<float>(place.size.height));
        // The bitmap may already be reduced to its place. Then it is copied pixel by pixel.
        const D2D1_SIZE_U pixels = image_->GetPixelSize();
        const bool reducing =
            place.size.width < pixels.width || place.size.height < pixels.height;
        context_->DrawBitmap(image_.Get(), &rect, 1.0F,
                             reducing ? D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC
                                      : D2D1_INTERPOLATION_MODE_LINEAR,
                             nullptr, nullptr);
    }
    static_cast<void>(drawCorner(hud));  // the image is worth showing without it, too
    return context_->EndDraw();
}

float D2dRenderer::textScaling() const {
    return static_cast<float>(GetDpiForWindow(window_)) / 96.0F;
}

HRESULT D2dRenderer::createTextFormat(float size, ComPtr<IDWriteTextFormat>& format) {
    if (!textFactory_) {
        ComPtr<IUnknown> factory;
        HRESULT created = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                              __uuidof(IDWriteFactory), &factory);
        if (SUCCEEDED(created)) {
            created = factory.As(&textFactory_);
        }
        if (FAILED(created)) {
            return created;
        }
    }
    return textFactory_->CreateTextFormat(kFontName, nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                          DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                          size * textScaling(), L"", &format);
}

void D2dRenderer::prepareHud() {
    ComPtr<IDWriteTextFormat> format;
    if (SUCCEEDED(createTextFormat(kHudFontSize, format))) {
        ComPtr<IDWriteTextLayout> layout;
        DWRITE_TEXT_METRICS metrics{};
        if (SUCCEEDED(textFactory_->CreateTextLayout(L"0", 1, format.Get(), 100.0F, 100.0F,
                                                     &layout))) {
            static_cast<void>(layout->GetMetrics(&metrics));  // this loads the font
        }
    }
}

HRESULT D2dRenderer::drawCorner(const std::wstring& hud) {
    if (hud.empty()) {
        return S_OK;
    }
    ComPtr<IDWriteTextFormat> format;
    const HRESULT result = createTextFormat(kHudFontSize, format);
    return SUCCEEDED(result)
               ? drawHud(context_.Get(), textFactory_.Get(), format.Get(), hud, textScaling())
               : result;
}

HRESULT D2dRenderer::drawMessage(const std::wstring& text, const std::wstring& hud) {
    ComPtr<IDWriteTextFormat> format;
    HRESULT result = createTextFormat(kFontSize, format);
    if (SUCCEEDED(result)) {
        result = format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    if (SUCCEEDED(result)) {
        result = format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
    if (SUCCEEDED(result)) {
        // A long file name without spaces must not leave the window.
        result = format->SetWordWrapping(DWRITE_WORD_WRAPPING_EMERGENCY_BREAK);
    }
    ComPtr<ID2D1SolidColorBrush> brush;
    if (SUCCEEDED(result)) {
        result = context_->CreateSolidColorBrush(toColor(readableTextColor(backgroundColor_)),
                                                 &brush);
    }
    if (FAILED(result)) {
        return result;
    }

    const D2D1_SIZE_F size = context_->GetSize();
    const float margin = std::min(kTextMargin * textScaling(), size.width / 4.0F);
    context_->BeginDraw();
    context_->Clear(toColor(backgroundColor_));
    context_->DrawText(text.c_str(), static_cast<UINT32>(text.size()), format.Get(),
                       D2D1::RectF(margin, 0.0F, size.width - margin, size.height), brush.Get());
    static_cast<void>(drawCorner(hud));  // the message is worth showing without it, too
    return context_->EndDraw();
}

}  // namespace glanceview
