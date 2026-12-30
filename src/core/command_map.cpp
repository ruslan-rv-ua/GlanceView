#include "core/command_map.h"

#include <windows.h>

namespace glanceview {

Command mapKey(unsigned int virtualKey, KeyModifiers modifiers) {
    const bool noModifiers = !modifiers.alt && !modifiers.ctrl && !modifiers.shift;
    const bool onlyAlt = modifiers.alt && !modifiers.ctrl && !modifiers.shift;

    switch (virtualKey) {
        case VK_ESCAPE:
            return noModifiers ? Command::Exit : Command::None;
        case VK_F11:
            return noModifiers ? Command::ToggleFullscreen : Command::None;
        case VK_RETURN:
            return onlyAlt ? Command::ToggleFullscreen : Command::None;
        default:
            return Command::None;
    }
}

}  // namespace glanceview
