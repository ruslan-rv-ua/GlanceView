#pragma once

#include <windows.h>

#include <d2d1_1.h>
#include <dwrite.h>
#include <wrl/client.h>

#include <cstdint>
#include <string>

#include "core/image_data.h"
#include "core/viewport.h"

namespace glanceview {

// Draws the content of the window through Direct2D (decision-4). One unit is one physical pixel.
class D2dRenderer {
public:
    // The device was removed, reset or replaced: call recreate(). The image is gone then.
    static bool isDeviceLost(HRESULT result);

    HRESULT initialize(HWND window, COLORREF backgroundColor);
    HRESULT recreate();
    bool isReady() const { return target_ != nullptr; }

    // Images with a longer side are refused by setImage.
    std::uint32_t maxImageSide() const;

    // Call it when the client area has another size.
    HRESULT resize(ImageSize clientSize);

    // Copies the image to the GPU. After an error the previous image stays.
    HRESULT setImage(const ImageData& image);
    void clearImage() { image_.Reset(); }

    // Each draws the whole client area and shows it.
    HRESULT drawBackground();
    HRESULT drawImage(const ImagePlace& place);
    HRESULT drawMessage(const std::wstring& text);

private:
    HRESULT createTarget();

    HWND window_ = nullptr;
    COLORREF backgroundColor_ = 0;
    Microsoft::WRL::ComPtr<ID2D1Factory> factory_;
    Microsoft::WRL::ComPtr<IDWriteFactory> textFactory_;  // created for the first message

    // These belong to the device and are lost with it. target_ and context_ are the same object.
    Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target_;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> context_;
    Microsoft::WRL::ComPtr<ID2D1Bitmap> image_;
};

}  // namespace glanceview
