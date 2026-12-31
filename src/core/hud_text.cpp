#include "core/hud_text.h"

#include <algorithm>
#include <cmath>

namespace glanceview {
namespace {

constexpr wchar_t kSeparator[] = L"  ·  ";

void append(std::wstring& text, const std::wstring& part, const wchar_t* separator) {
    if (!text.empty() && !part.empty()) {
        text += separator;
    }
    text += part;
}

}  // namespace

std::wstring hudText(const HudContent& content) {
    std::wstring details;
    if (content.position) {
        append(details,
               std::to_wstring(content.position->index + 1) + L" / " +
                   std::to_wstring(content.position->total),
               kSeparator);
    }
    if (content.originalSize) {
        append(details,
               std::to_wstring(content.originalSize->width) + L"×" +
                   std::to_wstring(content.originalSize->height) + (content.reduced ? L" ↓" : L""),
               kSeparator);
    }
    if (content.scale) {
        const long percent = std::max(std::lround(*content.scale * 100.0), 1L);
        append(details, std::to_wstring(percent) + L"%", kSeparator);
    }

    std::wstring text = content.name;
    append(text, details, L"\n");
    return text;
}

}  // namespace glanceview
