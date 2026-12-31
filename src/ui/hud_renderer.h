#pragma once

#include <windows.h>

#include <d2d1.h>
#include <dwrite.h>

#include <string>

namespace glanceview {

inline constexpr float kHudFontSize = 14.0F;  // at 100% display scaling

// Draws the text in the top left corner, over what is already there. Call it between BeginDraw and
// EndDraw. A line that is too long is shortened in front of the file extension. In a window that is
// too small for the text nothing is drawn. scaling is 1.0 at 100% display scaling.
HRESULT drawHud(ID2D1RenderTarget* target, IDWriteFactory* textFactory, IDWriteTextFormat* format,
                const std::wstring& text, float scaling);

}  // namespace glanceview
