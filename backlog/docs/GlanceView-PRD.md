---
id: doc-1
title: GlanceView PRD
created_date: '2026-12-30T19:06:59Z'
labels:
  - prd
  - spec
---
# GlanceView — Product Requirements Document (PRD)

## 1. Vision & Problem Statement
**GlanceView** is an ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView**, focused exclusively on rapid photo inspection without clutter or startup lag.

Existing open-source viewers on Windows either lack FastStone's signature **press-and-hold instant zoom & pan** interaction or suffer from slow cold startup due to heavy managed runtimes (.NET/WPF/Electron) and splash screens. GlanceView solves both by using a native Win32 + Direct2D + WIC implementation with zero external runtime dependencies.

## 2. Target Metrics & Principles
- **Cold startup:** < 50 ms from invocation (e.g. pressing `Enter` in Total Commander) to first frame on screen.
- **Zero splash screen, zero tray-resident workaround required.**
- **Binary footprint:** single portable `.exe` (~200–500 KB), no external DLLs.
- **Tactile-first zoom:** instant, cursor-anchored hold-to-zoom with GPU-accelerated rendering.
- **Keyboard & mouse ergonomics:** seamless with Total Commander (`glanceview "%1"`) and Scoop.

## 3. MVP Scope (`v0.1 MVP`)

### 3.1 Launch & Input Arguments
- Accepts a file path (`GlanceView.exe "C:\path\photo.jpg"`) or folder path (`GlanceView.exe "C:\path\folder"`).
- Scans sibling supported image files in the parent folder using Windows natural sorting (`StrCmpLogicalW`, matching Explorer and Total Commander).
- Supports full Unicode / Cyrillic paths and HiDPI displays (`PerMonitorV2`).

### 3.2 Image Decoding & Rendering
- Uses **Windows Imaging Component (WIC)** for decoding all system-supported formats: `JPG/JPEG`, `PNG`, `BMP`, `GIF` (first frame), `TIFF`, `ICO`, plus `WebP`/`HEIC`/`AVIF` automatically when Windows codecs are present.
- Automatically applies **EXIF orientation** metadata so smartphone photos always render upright.
- Renders with **Direct2D** (GPU hardware acceleration) with high-quality interpolation, dark background (`#101010` configurable), centered fit-to-screen scaling (small images not upscaled beyond 100% by default, configurable).

### 3.3 Core Signature Feature: Click-and-Hold Zoom (Loupe)
- **Left Mouse Button Down (`WM_LBUTTONDOWN`):** immediately zooms the entire viewport to `zoom_factor` (default `3.0×` relative to current fit-to-screen size), anchored precisely at the pixel under the mouse cursor.
- **Mouse Move while holding LMB:** pans smoothly across the zoomed image, clamped cleanly to image bounds.
- **Mouse Wheel while holding LMB:** dynamically adjusts the zoom multiplier on the fly (e.g. `1.5×` – `10.0×`).
- **Left Mouse Button Up (`WM_LBUTTONUP`):** immediately snaps back to normal fit-to-screen view.
- Every new hold starts cleanly at the configured default `zoom_factor` (default `3.0×`).

### 3.4 Window Mode & Controls
- Starts in **borderless fullscreen** on the monitor under the cursor (or primary monitor).
- **`Esc`:** immediately exits the application.
- **`F11` / `Alt+Enter`:** toggles between borderless fullscreen and normal windowed mode.
- **Navigation (when LMB is not held):**
  - `Mouse Wheel Up/Down`, `Left`/`Right`, `Space`/`Backspace` — previous / next image.
  - `Home` / `End` — first / last image.
  - Wrap-around looping enabled by default (configurable).

### 3.5 Minimal Corner HUD
- Subtle, semi-transparent corner overlay rendered with DirectWrite showing: filename, position (`1 / 24`), image resolution (`1920×1080`), and zoom level while zooming.
- Toggleable on/off with `I` (default visibility configurable in `glanceview.ini`).

### 3.6 Portable Configuration (`glanceview.ini`)
- Loaded from `glanceview.ini` next to `GlanceView.exe` (falls back to `%APPDATA%\GlanceView\glanceview.ini` if the executable directory is read-only).
- Sensible built-in defaults if no INI file exists.
- Planned initial keys (`[Viewer]`): `ZoomFactor=3.0`, `LoopFolder=1`, `ShowHud=1`, `Fullscreen=1`, `BackgroundColor=#101010`, `UpscaleSmallImages=0`.

## 4. Post-MVP Scope (`v0.2 Daily Driver`)
- **Delete to Recycle Bin (`Del`):** sends current file to Windows Recycle Bin (`SHFileOperation` / `IFileOperation`) and automatically advances to the next image (or closes if folder becomes empty).
- **Clipboard Copy:** `Ctrl+C` copies current image bitmap to Windows clipboard; `Ctrl+Shift+C` copies full file path.
- **Adjacent Image Prefetch:** lightweight background worker pre-decodes next/previous image for zero-lag flipping on large 20–50 MP photos.
- **Scoop Integration:** clean release archive & Scoop manifest with `persist: "glanceview.ini"`.

## 5. Explicit Non-Goals
To keep GlanceView minimal, instant, and maintainable, the following FastStone MaxView / viewer features are **intentionally out of scope**:
- Built-in image editing (crop, resize, filters, annotations, Save As).
- File manager, folder tree, or thumbnail gallery browser.
- Edge-hover multi-panel toolbars and docked UI chrome.
- Slideshow mode, image rating/sorting/move-to-folder workflows.
- Archive browsing (`ZIP`/`CBZ`/`RAR`).
- Animated GIF/WebP playback, SVG rendering, or bundled third-party codec libraries (relying on Windows WIC keeps the binary tiny; revisit only if genuinely needed later).
- Manual lossless JPEG rotation.
