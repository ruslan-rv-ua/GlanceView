# GlanceView

Ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView**.

> **Status:** in development. There is no program to download yet. The current source already opens an image or a folder, shows the image fitted to the screen, moves through the images of the folder, has the press-and-hold zoom and shows the file name and other details in the corner. The highlights below describe the goals of `v0.1 MVP`.

## Highlights
- **Instant startup (target: window on screen within 50 ms):** native C++20 + Win32 + Direct2D + WIC, zero splash screen, zero managed runtime.
- **Press-and-hold zoom (Loupe):** hold `LMB` to immediately zoom 3× (and never below 100% of real pixels) at the cursor, move the mouse to look around the whole photo; release to snap back to fit-to-screen.
- **Distraction-free fullscreen:** opens borderless fullscreen, `Esc` exits immediately, `F11` toggles windowed mode.
- **Portable & Scoop-ready:** single standalone `.exe` + portable `glanceview.ini`.

## Usage
```powershell
GlanceView.exe "C:\Photos\sunset.jpg"
GlanceView.exe "C:\Photos"
```

A folder opens with its first image. An opened file is shown together with the other images of its folder, in the order of Explorer sorted by name.

| Input | Action |
|---|---|
| Wheel up, `←`, `Backspace`, `PgUp` | previous image |
| Wheel down, `→`, `Space`, `PgDn` | next image |
| `Home` / `End` | first / last image |
| hold the left mouse button | enlarge the image at the cursor; move to look around, release to see the whole image again |
| wheel while holding | change the magnification |
| `I` | show or hide the details in the corner |
| `F11`, `Alt+Enter` | switch between fullscreen and a window |
| `Esc` | close the program |

After the last image comes the first one again, unless `LoopFolder=0` is set. While a key is held, large photos are skipped, and the one where you stop is shown.

**Press-and-hold zoom** starts at three times the size that fits the screen (`ZoomFactor`), or at 100% if that is larger, so a large photo shows its real pixels at once. Moving the cursor across the image reaches all its edges and corners. The wheel changes the magnification between 1.5 and 10 times the fitted size, for very large images up to 100%. The next press starts at `ZoomFactor` again.

**The corner** at the top left shows the file name, the position in the folder and the original size of the image, for example `3 / 24  ·  4000×3000`, and while you zoom also the magnification: `100%` means real pixels. `↓` after the size means that the image is too large for the graphics card and is shown reduced. `ShowHud=0` hides the corner at the start; `I` brings it back.

- **Formats:** JPEG, PNG, BMP, GIF (first frame), TIFF (first page) and ICO. WebP, HEIC, AVIF and JPEG XL work when the Windows codec for them is installed.
- Photos are turned upright by their EXIF orientation. Transparent parts show the background color.
- Small images keep their real size unless `UpscaleSmallImages=1` is set.
- Images with a side above the limit of the graphics card (usually 16384 pixels) are shown reduced.

## Settings
GlanceView works without any settings file. To change something, create a text file named `glanceview.ini` in UTF-8 in one of these places. The first file found is used, the others are ignored:

1. next to `GlanceView.exe`
2. in a folder named `config` next to `GlanceView.exe`
3. in `%APPDATA%\GlanceView\`

GlanceView never changes this file; new settings apply at the next start.

```ini
[Viewer]
; a comment is a line of its own
Fullscreen=0
BackgroundColor=#202020
```

| Key | Values | Default | Meaning |
|---|---|---|---|
| `ZoomFactor` | `1.5` – `10.0` | `3.0` | magnification at the start of the press-and-hold zoom, relative to the image fitted to the screen |
| `LoopFolder` | `0`, `1` | `1` | after the last image, continue with the first one |
| `ShowHud` | `0`, `1` | `1` | show the file name and other details in the corner at the start |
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
