# GlanceView

Ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView**.

> **Status:** planning. There is no program to download yet; the features below describe the goals of `v0.1 MVP`.

## Highlights
- **Instant startup (target: window on screen within 50 ms):** native C++20 + Win32 + Direct2D + WIC, zero splash screen, zero managed runtime.
- **Press-and-hold zoom (Loupe):** hold `LMB` to immediately zoom 3× (and never below 100% of real pixels) at the cursor, move the mouse to look around the whole photo; release to snap back to fit-to-screen.
- **Distraction-free fullscreen:** opens borderless fullscreen, `Esc` exits immediately, `F11` toggles windowed mode.
- **Portable & Scoop-ready:** single standalone `.exe` + portable `glanceview.ini`.

## Settings
GlanceView works without any settings file. To change something, create a text file named `glanceview.ini` in UTF-8 next to `GlanceView.exe`, or in `%APPDATA%\GlanceView\`. If both exist, only the one next to the program is used. GlanceView never changes this file; new settings apply at the next start.

```ini
[Viewer]
; a comment is a line of its own
Fullscreen=0
BackgroundColor=#202020
```

| Key | Values | Default | Meaning |
|---|---|---|---|
| `ZoomFactor` | `1.5` – `10.0` | `3.0` | magnification of the press-and-hold zoom |
| `LoopFolder` | `0`, `1` | `1` | after the last image, continue with the first one |
| `ShowHud` | `0`, `1` | `1` | show the file name and other details in the corner |
| `Fullscreen` | `0`, `1` | `1` | start in fullscreen (`1`) or in a window (`0`) |
| `BackgroundColor` | `#RRGGBB` | `#101010` | color around the image |
| `UpscaleSmallImages` | `0`, `1` | `0` | enlarge small images to fit the screen |
| `CursorHideSec` | `0` – `60` | `2.5` | seconds until the resting cursor hides in fullscreen; `0` = never |

Decimal numbers use a dot. A wrong value is replaced by the default of that key.

## Project Documentation
- Product Requirements: [backlog/docs/GlanceView-PRD.md](backlog/docs/GlanceView-PRD.md)
- Architecture: [backlog/docs/GlanceView-Architecture.md](backlog/docs/GlanceView-Architecture.md)
- Build guide: [backlog/docs/GlanceView-Build-Guide.md](backlog/docs/GlanceView-Build-Guide.md)
- Decisions (ADRs): `backlog/decisions/`
- Roadmap & Tasks: `backlog/tasks/` (`backlog browser`)

## License
[MIT](LICENSE)
