# GlanceView

Ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView**.

> **Status:** planning. There is no program to download yet; the features below describe the goals of `v0.1 MVP`.

## Highlights
- **Instant startup (target: window on screen within 50 ms):** native C++20 + Win32 + Direct2D + WIC, zero splash screen, zero managed runtime.
- **Press-and-hold zoom (Loupe):** hold `LMB` to immediately zoom 3× (and never below 100% of real pixels) at the cursor, move the mouse to look around the whole photo; release to snap back to fit-to-screen.
- **Distraction-free fullscreen:** opens borderless fullscreen, `Esc` exits immediately, `F11` toggles windowed mode.
- **Portable & Scoop-ready:** single standalone `.exe` + portable `glanceview.ini`.

## Project Documentation
- Product Requirements: [backlog/docs/GlanceView-PRD.md](backlog/docs/GlanceView-PRD.md)
- Architecture: [backlog/docs/GlanceView-Architecture.md](backlog/docs/GlanceView-Architecture.md)
- Build guide: [backlog/docs/GlanceView-Build-Guide.md](backlog/docs/GlanceView-Build-Guide.md)
- Decisions (ADRs): `backlog/decisions/`
- Roadmap & Tasks: `backlog/tasks/` (`backlog browser`)

## License
[MIT](LICENSE)
