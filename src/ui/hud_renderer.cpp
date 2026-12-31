#include "ui/hud_renderer.h"

#include <d2d1helper.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>

namespace glanceview {
namespace {

using Microsoft::WRL::ComPtr;

// At 100% display scaling.
constexpr float kMargin = 12.0F;  // from the edges of the window to the panel
constexpr float kPaddingX = 10.0F;
constexpr float kPaddingY = 6.0F;
constexpr float kCornerRadius = 6.0F;
constexpr float kMinTextWidth = 120.0F;

// The dark panel keeps the light text readable on every image.
constexpr D2D1_COLOR_F kPanelColor{0.0F, 0.0F, 0.0F, 0.6F};
constexpr D2D1_COLOR_F kTextColor{0.94F, 0.94F, 0.94F, 1.0F};

// One line for every line of the text; a file name keeps its extension when it is shortened.
HRESULT createLayout(IDWriteFactory* textFactory, IDWriteTextFormat* format,
                     const std::wstring& text, float maxWidth, float maxHeight,
                     ComPtr<IDWriteTextLayout>& layout) {
    HRESULT result = textFactory->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()),
                                                   format, maxWidth, maxHeight, &layout);
    if (SUCCEEDED(result)) {
        result = layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    }
    ComPtr<IDWriteInlineObject> ellipsis;
    if (SUCCEEDED(result)) {
        result = textFactory->CreateEllipsisTrimmingSign(format, &ellipsis);
    }
    if (SUCCEEDED(result)) {
        const DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER, L'.', 1};
        result = layout->SetTrimming(&trimming, ellipsis.Get());
    }
    return result;
}

}  // namespace

HRESULT drawHud(ID2D1RenderTarget* target, IDWriteFactory* textFactory, IDWriteTextFormat* format,
                const std::wstring& text, float scaling) {
    // Whole pixels keep the edges of the panel sharp.
    const float margin = std::round(kMargin * scaling);
    const float paddingX = std::round(kPaddingX * scaling);
    const float paddingY = std::round(kPaddingY * scaling);
    const D2D1_SIZE_F window = target->GetSize();
    const float maxWidth = window.width - 2.0F * (margin + paddingX);
    if (maxWidth < kMinTextWidth * scaling) {
        return S_OK;
    }

    ComPtr<IDWriteTextLayout> layout;
    HRESULT result = createLayout(textFactory, format, text, maxWidth, window.height, layout);
    DWRITE_TEXT_METRICS metrics{};
    if (SUCCEEDED(result)) {
        result = layout->GetMetrics(&metrics);
    }
    if (FAILED(result)) {
        return result;
    }
    const D2D1_RECT_F panel =
        D2D1::RectF(margin, margin,
                    margin + 2.0F * paddingX + std::ceil(std::min(metrics.width, maxWidth)),
                    margin + 2.0F * paddingY + std::ceil(metrics.height));
    if (panel.bottom > window.height / 2.0F) {
        return S_OK;  // it would hide most of the image
    }

    ComPtr<ID2D1SolidColorBrush> panelBrush;
    ComPtr<ID2D1SolidColorBrush> textBrush;
    result = target->CreateSolidColorBrush(kPanelColor, &panelBrush);
    if (SUCCEEDED(result)) {
        result = target->CreateSolidColorBrush(kTextColor, &textBrush);
    }
    if (FAILED(result)) {
        return result;
    }
    const float radius = kCornerRadius * scaling;
    target->FillRoundedRectangle(D2D1::RoundedRect(panel, radius, radius), panelBrush.Get());
    target->DrawTextLayout(D2D1::Point2F(panel.left + paddingX, panel.top + paddingY),
                           layout.Get(), textBrush.Get());
    return S_OK;
}

}  // namespace glanceview
