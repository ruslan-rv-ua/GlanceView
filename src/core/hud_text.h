#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "core/image_data.h"

namespace glanceview {

struct FolderPosition {
    std::size_t index = 0;  // from 0
    std::size_t total = 0;
};

// What the HUD tells about the content of the window. Everything missing is left out.
struct HudContent {
    std::wstring name{};                       // the file name without its folder
    std::optional<FolderPosition> position{};  // known after the folder scan
    std::optional<ImageSize> originalSize{};
    bool reduced = false;                      // the image was above the texture limit of the GPU
    std::optional<double> scale{};             // only while zooming; 1.0 = 100%
};

// The name on the first line, the other details on the second one. Empty when nothing is known.
std::wstring hudText(const HudContent& content);

}  // namespace glanceview
