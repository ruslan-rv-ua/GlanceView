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
        case VK_LEFT:
        case VK_BACK:
        case VK_PRIOR:
            return noModifiers ? Command::PreviousImage : Command::None;
        case VK_RIGHT:
        case VK_SPACE:
        case VK_NEXT:
            return noModifiers ? Command::NextImage : Command::None;
        case VK_HOME:
            return noModifiers ? Command::FirstImage : Command::None;
        case VK_END:
            return noModifiers ? Command::LastImage : Command::None;
        case 'I':
            return noModifiers ? Command::ToggleHud : Command::None;
        default:
            return Command::None;
    }
}

}  // namespace glanceview
