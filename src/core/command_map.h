#pragma once

namespace glanceview {

enum class Command {
    None,
    Exit,
    ToggleFullscreen,
    PreviousImage,
    NextImage,
    FirstImage,
    LastImage,
    ToggleHud,
};

struct KeyModifiers {
    bool alt = false;
    bool ctrl = false;
    bool shift = false;
};

// Maps a virtual key code (never a character, so the keyboard layout does not matter) to a command.
Command mapKey(unsigned int virtualKey, KeyModifiers modifiers);

}  // namespace glanceview
