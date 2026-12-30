---
id: doc-1
title: GlanceView PRD
created_date: '2026-12-30T19:06:59Z'
updated_date: '2026-12-30T19:30:44Z'
labels:
  - prd
  - spec
---
# GlanceView — Product Requirements Document (PRD)

## 1. Vision & Problem Statement
**GlanceView** is an ultra-fast, lightweight, open-source (**MIT**) Windows image viewer inspired by **FastStone MaxView**, focused on rapid photo inspection without clutter or startup lag.

Existing open-source viewers on Windows either lack FastStone's signature **press-and-hold instant zoom & pan** interaction or suffer from slow cold startup due to heavy managed runtimes (.NET/WPF/Electron) and splash screens. GlanceView solves both with a native C++20 Win32 + Direct2D + WIC implementation and zero external runtime dependencies.

## 2. Target Metrics & Principles
- **Cold startup:** < 50 ms from invocation (e.g. pressing `Enter` in Total Commander) to first frame on screen.
- **Zero splash screen, zero tray-resident workaround required.**
- **Binary footprint:** single portable `.exe` (~200–500 KB), no external DLLs.
- **Tactile-first zoom:** instant, cursor-anchored hold-to-zoom with GPU-accelerated rendering.
- **Windows ergonomics:** seamless with Total Commander (`glanceview "%1"`) and Scoop.
- **License:** MIT (`LICENSE` at repository root).
- **Architecture & Testing:** pure logic isolated in `glanceview_core` under pragmatic TDD (`CTest`); see `doc-2` and `decision-3`.

## 3. Milestone 1 — `v0.1 MVP`

### 3.1 Launch, Single Instance & Input Arguments
- Accepts a file path (`GlanceView.exe "C:\path\photo.jpg"`) or folder path (`GlanceView.exe "C:\path\folder"`).
- **Single-instance by default (`SingleInstance=1`):** if GlanceView is already running, a new launch forwards the target path via `WM_COPYDATA` to the existing window, switches immediately to the new image, and brings the window to front. Multi-instance can be enabled via `SingleInstance=0`.
- Scans sibling supported image files in the parent folder using Windows natural sorting (`StrCmpLogicalW`, matching Explorer and Total Commander).
- Supports full Unicode / Cyrillic paths and HiDPI displays (`PerMonitorV2`).

### 3.2 Image Decoding, Transparency & Error Handling
- Uses **Windows Imaging Component (WIC)** for all system-supported formats: `JPG/JPEG`, `PNG`, `BMP`, `GIF` (first frame), `TIFF`, `ICO`, plus `WebP`/`HEIC`/`AVIF` automatically when Windows codecs are present.
- Automatically applies **EXIF orientation** metadata so smartphone photos always render upright.
- Renders with **Direct2D** (GPU hardware acceleration) with high-quality interpolation, dark background (`#101010` configurable), centered fit-to-screen scaling (small images not upscaled above 100% by default, configurable).
- **Transparent PNG/WebP:** rendered over the dark background by default, with optional subtle checkerboard behind the image (`TransparentCheckerboard=0|1`).
- **Corrupt / unsupported files:** displays a clean centered message (`Cannot open: <filename>`) without crashing, while keeping navigation (`←`/`→`/wheel) and `Esc` responsive.

### 3.3 Core Signature Feature: Click-and-Hold Zoom (Loupe) & Cursor Behavior
- **Left Mouse Button Down (`WM_LBUTTONDOWN`):** immediately zooms the viewport to `ZoomFactor` (default `3.0×` relative to current fit-to-screen size), anchored precisely at the pixel under the mouse cursor. **Zero delay** — double-click is intentionally **not** bound on LMB so there is never any disambiguation lag.
- **Mouse Move while holding LMB:** pans **proportionally** across the zoomed image (FastStone MaxView style — one smooth cursor sweep reaches every corner of the zoomed photo), clamped cleanly to image bounds. Optional 1:1 grab-and-drag available via `PanMode=Direct`.
- **Mouse Wheel while holding LMB:** dynamically adjusts the zoom multiplier on the fly (`1.5×` – `10.0×`).
- **Left Mouse Button Up (`WM_LBUTTONUP` / `WM_CAPTURECHANGED`):** immediately snaps back to fit-to-screen view.
- Every new hold starts cleanly at the configured default `ZoomFactor`.
- **Cursor behavior:** auto-hides in fullscreen after inactivity (`CursorHideSec=2.5`, `0` to disable), restores immediately on mouse move, and hides/uses a subtle indicator while holding LMB so it never obscures fine detail under zoom.

### 3.4 Window Mode & Navigation
- Starts in **borderless fullscreen** on the monitor under the cursor (or primary monitor).
- **`Esc`:** immediately exits the application.
- **`F11` / `Alt+Enter`:** toggles borderless fullscreen and windowed mode.
- **Navigation (when LMB is not held):** `Mouse Wheel`, `Left`/`Right`, `Space`/`Backspace`, `Home`/`End`, wrap-around looping enabled by default (configurable).

### 3.5 Minimal Corner HUD
- Subtle, semi-transparent corner overlay rendered with DirectWrite showing filename, index (`1 / 24`), resolution (`1920×1080`), and active zoom factor.
- Toggleable on/off with `I`.

### 3.6 Portable Configuration (`glanceview.ini`)
- Loaded from `glanceview.ini` next to `GlanceView.exe` (falls back to `%APPDATA%\GlanceView\glanceview.ini` if read-only).
- Keys (`[Viewer]`):
  - `ZoomFactor=3.0`
  - `PanMode=Proportional` (`Proportional` | `Direct`)
  - `SingleInstance=1`
  - `LoopFolder=1`
  - `ShowHud=1`
  - `Fullscreen=1`
  - `BackgroundColor=#101010`
  - `UpscaleSmallImages=0`
  - `TransparentCheckerboard=0`
  - `CursorHideSec=2.5`

## 4. Milestone 2 — `v0.2 Daily Driver`
- **Delete to Recycle Bin (`Del`):** sends current file to Recycle Bin and advances to the next image.
- **Clipboard Copy:** `Ctrl+C` copies current image bitmap; `Ctrl+Shift+C` copies full file path.
- **Adjacent Image Prefetch:** background worker pre-decodes prev/next images for instant flipping on large photos.
- **Drag & Drop + `Ctrl+O` + Empty State:** graceful launch without arguments, drop files/folders onto window, native file picker.
- **Persistent Zoom Mode:** `Ctrl+Wheel` / `+`/`-` sticky zoom, `1` for 100% 1:1 original pixels, `0` reset fit.
- **Minimal Context Menu (RMB) & Hotkey Help (`F1`):** zero chrome until invoked.
- **Open in Explorer (`F3`) & Live Folder Watcher:** reveal current file in Explorer and refresh list on external folder changes.
- **App Icon (`.ico`), Windows Version Info (`.rc`), & GitHub Actions CI:** native icon/metadata and automated Release build + `ctest` + DLL check.
- **README, CHANGELOG & Scoop Packaging:** user documentation and Scoop manifest (`MIT`) with persisted `glanceview.ini`.

## 5. Milestone 3 — `v0.3 MaxView Essentials`
Zero-dependency native MaxView extras:
- **View-only GPU Rotation (`L`/`R`) & Flip (`H`/`V`)** via Direct2D transforms.
- **EXIF & File Metadata Overlay (`Tab`)** (camera, lens, ISO, exposure, file size, date via WIC).
- **Animated GIF Playback (`P` pause/resume)** via native WIC multi-frame decoding.
- **ICC Color Profile Management** via native WIC `IWICColorTransform`.

## 6. Unified Hotkey Map (Conflict-Free)
| Input | Action | Milestone |
|---|---|---|
| Hold `LMB` + move | Instant 3× zoom + proportional pan; release resets | v0.1 |
| Hold `LMB` + `Wheel` | Adjust hold-zoom magnification (`1.5×–10×`) | v0.1 |
| `Wheel` / `←` `→` / `Space` `Backspace` | Previous / next image | v0.1 |
| `Home` / `End` | First / last image | v0.1 |
| `Esc` | Exit immediately | v0.1 |
| `F11` / `Alt+Enter` | Toggle fullscreen / windowed | v0.1 |
| `I` | Toggle minimal corner HUD | v0.1 |
| `Del` | Move current file to Recycle Bin | v0.2 |
| `Ctrl+C` / `Ctrl+Shift+C` | Copy image / copy file path | v0.2 |
| `Ctrl+O` | Open file dialog | v0.2 |
| `Ctrl+Wheel` / `+` `-` / `1` / `0` | Persistent zoom / 100% actual / reset fit | v0.2 |
| `RMB` / `F1` | Context menu / hotkey cheatsheet | v0.2 |
| `F3` | Reveal file in Windows Explorer | v0.2 |
| `R` / `L` / `H` / `V` | View-only rotate CW/CCW / flip H/V | v0.3 |
| `Tab` | Toggle EXIF & file metadata overlay | v0.3 |
| `P` | Pause / resume animated GIF | v0.3 |

## 7. Future Ideas (`backlog/drafts/`)
Kept as drafts to evaluate only after `v0.1`–`v0.3` prove themselves in daily use:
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
