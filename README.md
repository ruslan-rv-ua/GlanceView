# GlanceView

Ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView**.

> **Status:** Planning & architecture complete (`v0.1 MVP` in progress).

## Highlights
- **Instant cold startup (< 50 ms):** native C++20 + Win32 + Direct2D + WIC, zero splash screen, zero managed runtime.
- **Press-and-hold zoom (Loupe):** hold `LMB` to immediately zoom 3× anchored at the cursor with FastStone-style proportional panning; release to snap back to fit-to-screen.
- **Distraction-free fullscreen:** opens borderless fullscreen, `Esc` exits immediately, `F11` toggles windowed mode.
- **Portable & Scoop-ready:** single standalone `.exe` + portable `glanceview.ini`.

## Project Documentation
- Product Requirements: [backlog/docs/GlanceView-PRD.md](backlog/docs/GlanceView-PRD.md)
- Architecture: [backlog/docs/GlanceView-Architecture.md](backlog/docs/GlanceView-Architecture.md)
- Decisions (ADRs): `backlog/decisions/`
- Roadmap & Tasks: `backlog/tasks/` (`backlog browser`)

## License
[MIT](LICENSE)
