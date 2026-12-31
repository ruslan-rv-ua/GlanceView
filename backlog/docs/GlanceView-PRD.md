---
id: doc-1
title: GlanceView PRD
created_date: '2026-12-30T19:06:59Z'
updated_date: '2026-12-31T06:36:56Z'
labels:
  - prd
  - spec
---
# GlanceView — Product Requirements Document (PRD)

## 1. Vision & Problem Statement
**GlanceView** is an ultra-fast, lightweight, open-source (**MIT**) Windows image viewer inspired by **FastStone MaxView**, focused on rapid photo inspection without clutter or startup lag.

Existing open-source viewers on Windows either lack FastStone's signature **press-and-hold instant zoom & pan** interaction or suffer from slow cold startup due to heavy managed runtimes (.NET/WPF/Electron) and splash screens. GlanceView solves both with a native C++20 Win32 + Direct2D + WIC implementation and zero external runtime dependencies.

## 2. Target Metrics & Principles

### 2.1 Startup metrics
Startup is described by two separate metrics. Both are targets until measured.

| Metric | From → to | Target |
|---|---|---|
| `T_window` | process creation (`GetProcessTimes`) → window shown, filled with `BackgroundColor` | ≤ 50 ms |
| `T_image` | process creation → first fit-to-screen frame of a 12 MP JPEG on a local SSD | ≤ 150 ms, to be confirmed by the first measurements |

- **Method:** Release build, warm file cache, median of 20 launches, using `--trace-startup` and `scripts/measure-startup.ps1`. The machine is recorded together with the result.
- **Cold start** (first launch after a reboot) is measured and recorded as well, but has no threshold: it depends mostly on the disk and the GPU driver.
- The window is shown before Direct2D is initialized, before decoding and before the folder scan.

### 2.2 Principles
- **Zero splash screen, zero tray-resident workaround required.**
- **Always responsive:** `Esc` and navigation react immediately, even while a large image or a slow network file is loading.
- **Binary footprint:** single portable `.exe` with a target size of up to 500 KB (checked in CI; the limit is adjusted only deliberately), no external DLLs.
- **Tactile-first zoom:** instant, cursor-anchored hold-to-zoom with GPU-accelerated rendering.
- **Windows ergonomics:** seamless with Total Commander (`glanceview "%1"`) and Scoop.
- **License:** MIT (`LICENSE` at repository root).
- **Architecture & Testing:** pure logic isolated in `glanceview_core` under pragmatic TDD (`CTest`); see `doc-2` and `decision-3`.

## 3. Milestone 1 — `v0.1 MVP`

### 3.1 Launch & Input Arguments
- Accepts a file path (`GlanceView.exe "C:\path\photo.jpg"`) or folder path (`GlanceView.exe "C:\path\folder"`).
- Every launch opens its own window. Single-instance mode comes in v0.2 (§4.1).
- Lists supported image files of the same folder in Windows natural order (`StrCmpLogicalW`), as Explorer does when sorting by name. The sort order chosen in Total Commander is not known to GlanceView and is not followed.
- Supports full Unicode / Cyrillic paths and HiDPI displays (`PerMonitorV2`).
- Extensions included in the list: `.jpg .jpeg .jpe .jfif .png .bmp .dib .gif .tif .tiff .ico .webp .heic .heif .avif .jxl`.

**Launch edge cases**

| Situation | Behaviour |
|---|---|
| No arguments | Empty state: `No images — Esc to exit` |
| More than one argument | The first path is used, the rest are ignored |
| Path does not exist | Error screen `Cannot open: <filename>`; if the parent folder exists, navigation through its images works |
| File is not an image or is corrupt | Error screen; navigation works |
| Folder is empty or has no supported files | Empty state |
| Extension not in the list, but the content can be decoded | The image is shown and takes its sorted place in the list |
| Hidden or system files | Skipped by the folder scan; opened when passed explicitly |
| File deleted between the scan and decoding | Error screen; the entry stays in the list (live updates come in v0.2) |
| Path longer than `MAX_PATH` | Works when long paths are enabled in Windows (`longPathAware` manifest), otherwise the error screen |
| Slow network share | The window appears at once with a dark background; `Esc` works while the file loads |
| Folder path passed with a trailing backslash inside quotes (`"C:\folder\"`) | The stray quote produced by Windows argument parsing is removed |

### 3.2 Image Decoding, Transparency & Error Handling
- Uses **Windows Imaging Component (WIC)**: `JPG/JPEG`, `PNG`, `BMP`, `GIF` (first frame, composed on the logical screen), `TIFF` (first page), `ICO`. `WebP`, `HEIC`, `AVIF` and `JPEG XL` work when the corresponding Windows codec is installed; some are Microsoft Store extensions, and the HEVC one needed for HEIC is paid.
- Automatically applies **EXIF orientation** metadata so smartphone photos always render upright.
- Decodes on a background thread (`decision-5`). While holding an arrow key, only the last requested image is decoded.
- Decodes to screen size first and loads the full resolution afterwards for the loupe (`decision-6`).
- Images larger than the GPU texture limit are reduced to it, and the HUD shows `↓`.
- Renders with **Direct2D** and high-quality reduction (`decision-4`), dark background (`#101010`, configurable), centered fit-to-screen scaling. Small images are not upscaled above 100% by default (configurable).
- **Transparent PNG/WebP:** rendered over the background color.
- **Corrupt / unsupported files:** a clean centered message (`Cannot open: <filename>`) without crashing; navigation and `Esc` keep working.

### 3.3 Core Signature Feature: Click-and-Hold Zoom (Loupe) & Cursor Behavior
The exact formulas and test cases are in `doc-2` §4.

- **Left mouse button down:** immediately zooms, anchored at the image point under the cursor. **Zero delay** — double-click is intentionally **not** bound on LMB so there is never any disambiguation lag.
- **Scale:** `ZoomFactor` (default `3.0×`) relative to the fit-to-screen size, but **never below 100%**. A large photo therefore always shows its real pixels.
- **Mouse move while holding:** one cursor sweep across the image reaches every edge and corner. Clamped to image bounds. If the enlarged image is still smaller than the window along one axis, it stays centered on that axis.
- **Click outside the image** (in the empty margin): zooms to the nearest edge of the image.
- **Mouse wheel while holding:** each step multiplies or divides the scale by `1.25`, keeping the point under the cursor. Range: from `1.5×` fit up to `10×` fit or 100%, whichever is larger.
- **Release, lost mouse capture or lost focus:** immediately returns to fit-to-screen.
- Every new hold starts at the configured `ZoomFactor`.
- **Changes on screen while holding:** a next image that was requested before the press and arrives now is shown enlarged as well. If it cannot be opened, the hold ends. A press without an image on screen does nothing.
- **In windowed mode** the click that activates the window also starts the zoom.
- **Keys while holding:** `Esc` exits. `F11` / `Alt+Enter` end the hold and toggle the mode. Navigation keys and the right mouse button are ignored. `I` works as usual.
- **Cursor:** hidden while holding. In fullscreen it also hides after inactivity (`CursorHideSec=2.5`, `0` to disable) and returns on mouse move.

### 3.4 Window Mode & Navigation
- Starts in **borderless fullscreen**. Monitor choice: the monitor of the window that was in the foreground at launch (for example Total Commander) → the monitor under the cursor → the primary monitor.
- **Windowed mode** (`Fullscreen=0` or `F11`): initially 80% of the work area, centered. `F11` restores the previous window position and size.
- When the monitor DPI changes, the window takes the rectangle suggested by Windows. When the display configuration changes, a fullscreen window is fitted to its current monitor again, and a window left off-screen is moved back.
- **`Esc`:** immediately exits the application.
- **`F11` / `Alt+Enter`:** toggles borderless fullscreen and windowed mode, without a system beep. From v0.2 on the choice is remembered (§3.6). `F10` does nothing (it must not open the window menu loop).
- **Navigation (when LMB is not held):**
  - previous: wheel up, `←`, `Backspace`, `PgUp`; next: wheel down, `→`, `Space`, `PgDn`; `Home` / `End` for first / last;
  - wrap-around looping is enabled by default (configurable).
- **Touchpads and high-resolution wheels** send small wheel deltas. They are accumulated, and one image is switched per 120 units. The horizontal wheel is ignored.
- **Keyboard layout does not matter:** shortcuts use virtual key codes, so `I` works in the Ukrainian layout too.

### 3.5 Minimal Corner HUD
- Subtle, semi-transparent corner overlay rendered with DirectWrite showing filename, index (`1 / 24`), original resolution (`1920×1080`), and the active scale in percent of real pixels while zooming.
- `↓` next to the resolution means the image was reduced to the GPU limit.
- The index appears once the folder scan has finished.
- It always describes the picture on the screen, also while the next one is loading.
- The error screen shows only the index, because the message already has the name. The empty state has no HUD.
- A name that is too long for the window is shortened in front of its extension. A very small window has no HUD.
- Toggleable on/off with `I`. From v0.2 on the choice is remembered (§3.6).

### 3.6 Portable Configuration (`glanceview.ini`)
- UTF-8 file. Lookup order: next to `GlanceView.exe` → `config\glanceview.ini` next to it → `%APPDATA%\GlanceView\glanceview.ini` → built-in defaults. The first existing file is used as a whole.
- From v0.2 on GlanceView writes two keys itself, at once when the key is pressed: `ShowHud` (`I`) and `Fullscreen` (`F11`, `Alt+Enter`). The next start uses them. Everything else in the file stays as it is (`decision-2`).
- It changes the file that was read at the start. If there is none, it creates one with only the changed key: in the folder `config` next to the program if that folder exists, otherwise in `%APPDATA%\GlanceView`.
- With several open windows the last key press wins. The other windows do not change.
- If the file cannot be written, the choice is not remembered, and there is no message. A read-only file therefore keeps its values.
- An invalid value falls back to the default of that key; unknown keys are ignored. Both produce a warning in the debug output (`decision-2`).

Section `[Viewer]`:

| Key | Type | Allowed values | Default | From |
|---|---|---|---|---|
| `ZoomFactor` | number | `1.5` – `10.0` | `3.0` | v0.1 |
| `LoopFolder` | flag | `0`, `1` | `1` | v0.1 |
| `ShowHud` | flag | `0`, `1` | `1` | v0.1 |
| `Fullscreen` | flag | `0`, `1` | `1` | v0.1 |
| `BackgroundColor` | color | `#RRGGBB` | `#101010` | v0.1 |
| `UpscaleSmallImages` | flag | `0`, `1` | `0` | v0.1 |
| `CursorHideSec` | number | `0` – `60` (`0` = never) | `2.5` | v0.1 |
| `SingleInstance` | flag | `0`, `1` | `1` | v0.2 |
| `PanMode` | word | `Proportional`, `Direct` | `Proportional` | later (DRAFT-9) |
| `TransparentCheckerboard` | flag | `0`, `1` | `0` | later (DRAFT-11) |

### 3.7 Known limitations of v0.1
- Colors are not converted: Display P3 photos (iPhone) look slightly less saturated until ICC support in v0.3.
- Images above the GPU texture limit are not shown at their real pixels.
- The folder list is not updated while the window is open.

### 3.8 Distribution
- The program has its own icon.
- A portable zip with its SHA-256 on the GitHub releases page, built by CI from a `v*` tag.
- A Scoop manifest (`MIT`) in the author's own bucket with a persisted `config` folder for `glanceview.ini`.

## 4. Milestone 2 — `v0.2 Daily Driver`

### 4.1 Features
- **Remembered choices:** the details in the corner (`I`) and fullscreen or window (`F11`) stay as they were at the next start (§3.6).
- **Single instance (`SingleInstance=1`):** a new launch passes its path to the already open window, which shows the image and comes to the front.
- **Delete to Recycle Bin (`Del`):** sends current file to Recycle Bin and advances to the next image; asks for confirmation where no Recycle Bin exists. After the last file the empty state is shown.
- **Clipboard Copy:** `Ctrl+C` copies current image bitmap; `Ctrl+Shift+C` copies full file path.
- **Adjacent Image Prefetch:** prev/next images are decoded ahead within a memory limit.
- **Persistent Zoom Mode:** `Ctrl+Wheel` / `+`/`-` sticky zoom, `1` toggles 100%, `0` returns to fit.
- **Minimal Context Menu (RMB) & Hotkey Help (`F1`):** zero chrome until invoked.
- **Open in Explorer (`F3`) & Live Folder Watcher:** reveal current file in Explorer and refresh list on external folder changes.
- **User documentation:** complete README (controls, settings, Total Commander setup) and CHANGELOG.

### 4.2 View states
| State | Enter | LMB | Leave |
|---|---|---|---|
| **Fit** | start, new image, `0` | press → Hold | — |
| **Hold** | LMB press in Fit | move pans, release → Fit | release, lost capture or focus, `F11` → Fit; a file that cannot be opened → error screen; a new image stays in Hold |
| **Sticky** | `Ctrl+Wheel`, `+`, `-` or `1` in Fit | press and drag pans 1:1, release keeps the zoom | `0` or a new image → Fit; `1` at 100% → Fit |

`1` in Sticky at another scale switches to 100%. Zoom keys are ignored during Hold.

### 4.3 Known limitations
If Total Commander runs as administrator and GlanceView does not (or the other way round), Windows blocks the single-instance handoff between them. A new launch then opens its own window.

## 5. Milestone 3 — `v0.3 MaxView Essentials`
Zero-dependency native MaxView extras:
- **View-only GPU Rotation (`L`/`R`) & Flip (`H`/`V`)** via Direct2D transforms.
- **EXIF & File Metadata Overlay (`Tab`)** (camera, lens, ISO, exposure, file size, date via WIC).
- **Animated GIF Playback (`P` pause/resume)** via native WIC multi-frame decoding.
- **ICC Color Profile Management** via native WIC `IWICColorTransform`.

## 6. Unified Hotkey Map (Conflict-Free)
| Input | Action | Milestone |
|---|---|---|
| Hold `LMB` + move | Instant zoom (3×, at least 100%) + pan; release resets | v0.1 |
| Hold `LMB` + `Wheel` | Adjust loupe magnification | v0.1 |
| `Wheel up` / `←` / `Backspace` / `PgUp` | Previous image | v0.1 |
| `Wheel down` / `→` / `Space` / `PgDn` | Next image | v0.1 |
| `Home` / `End` | First / last image | v0.1 |
| `Esc` | Exit immediately | v0.1 |
| `F11` / `Alt+Enter` | Toggle fullscreen / windowed | v0.1 |
| `I` | Toggle minimal corner HUD | v0.1 |
| `Del` | Move current file to Recycle Bin | v0.2 |
| `Ctrl+C` / `Ctrl+Shift+C` | Copy image / copy file path | v0.2 |
| `Ctrl+O` | Open file dialog | later (DRAFT-8) |
| `Ctrl+Wheel` / `+` `-` | Persistent zoom | v0.2 |
| `1` / `0` | Toggle 100% / return to fit | v0.2 |
| `RMB` / `F1` | Context menu / hotkey cheatsheet | v0.2 |
| `F3` | Reveal file in Windows Explorer | v0.2 |
| `R` / `L` / `H` / `V` | View-only rotate CW/CCW / flip H/V | v0.3 |
| `Tab` | Toggle EXIF & file metadata overlay | v0.3 |
| `P` | Pause / resume animated GIF | v0.3 |

`+`, `-`, `0` and `1` work both on the main keyboard and on the numeric keypad.

## 7. Future Ideas (`backlog/drafts/`)
Kept as drafts to evaluate only after `v0.1`–`v0.3` prove themselves in daily use:
- Drag & drop onto the window and the Open File dialog (`Ctrl+O`); moved out of v0.2 on 2026-12-31.
- Direct 1:1 panning in the loupe (`PanMode=Direct`); moved out of v0.2 on 2026-12-31.
- Full resolution for images above the GPU texture limit; moved out of v0.2 on 2026-12-31.
- Checkerboard behind transparent images (`TransparentCheckerboard=1`); moved out of v0.2 on 2026-12-31.
- Edge-hover auto-hide panels (FastStone MaxView style).
- Lossless JPEG rotation and basic Crop / Resize / Save As.
- Extended bundled decoders (animated WebP, standalone AVIF/HEIC, SVG).
- Archive browsing (`ZIP` / `CBZ`) without extracting.
- Slideshow mode and quick Copy/Move photo to favorite folder.

## 8. Explicit Non-Goals
- Full-featured image editor (layers, filters, retouching, drawing tools).
- Heavy file manager, folder tree browser, or photo library/catalog database.
- Tray-resident background daemon workaround or managed runtime frameworks (.NET/Electron).
- LMB double-click actions that add latency to instant hold-to-zoom.
