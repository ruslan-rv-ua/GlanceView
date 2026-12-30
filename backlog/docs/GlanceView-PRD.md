---
id: doc-1
title: GlanceView PRD
created_date: '2026-12-30T19:06:59Z'
updated_date: '2026-12-30T19:12:14Z'
labels:
  - prd
  - spec
---
# GlanceView — Product Requirements Document (PRD)

## 1. Vision & Problem Statement
**GlanceView** is an ultra-fast, lightweight, open-source Windows image viewer inspired by **FastStone MaxView**, focused on rapid photo inspection without clutter or startup lag.

Existing open-source viewers on Windows either lack FastStone's signature **press-and-hold instant zoom & pan** interaction or suffer from slow cold startup due to heavy managed runtimes (.NET/WPF/Electron) and splash screens. GlanceView solves both with a native C++20 Win32 + Direct2D + WIC implementation and zero external runtime dependencies.

## 2. Target Metrics & Principles
- **Cold startup:** < 50 ms from invocation (e.g. pressing `Enter` in Total Commander) to first frame on screen.
- **Zero splash screen, zero tray-resident workaround required.**
- **Binary footprint:** single portable `.exe` (~200–500 KB), no external DLLs.
- **Tactile-first zoom:** instant, cursor-anchored hold-to-zoom with GPU-accelerated rendering.
- **Windows ergonomics:** seamless with Total Commander (`glanceview "%1"`) and Scoop.

## 3. Milestone 1 — `v0.1 MVP`

### 3.1 Launch & Input Arguments
- Accepts a file path (`GlanceView.exe "C:\path\photo.jpg"`) or folder path (`GlanceView.exe "C:\path\folder"`).
- Scans sibling supported image files in the parent folder using Windows natural sorting (`StrCmpLogicalW`, matching Explorer and Total Commander).
- Supports full Unicode / Cyrillic paths and HiDPI displays (`PerMonitorV2`).

### 3.2 Image Decoding & Rendering
- Uses **Windows Imaging Component (WIC)** for all system-supported formats: `JPG/JPEG`, `PNG`, `BMP`, `GIF` (first frame), `TIFF`, `ICO`, plus `WebP`/`HEIC`/`AVIF` automatically when Windows codecs are present.
- Automatically applies **EXIF orientation** metadata so smartphone photos always render upright.
- Renders with **Direct2D** (GPU hardware acceleration) with high-quality interpolation, dark background (`#101010` configurable), centered fit-to-screen scaling (small images not upscaled above 100% by default, configurable).

### 3.3 Core Signature Feature: Click-and-Hold Zoom (Loupe)
- **Left Mouse Button Down (`WM_LBUTTONDOWN`):** immediately zooms the viewport to `ZoomFactor` (default `3.0×` relative to current fit-to-screen size), anchored precisely at the pixel under the mouse cursor.
- **Mouse Move while holding LMB:** pans smoothly across the zoomed image, clamped cleanly to image bounds.
- **Mouse Wheel while holding LMB:** dynamically adjusts the zoom multiplier on the fly (`1.5×` – `10.0×`).
- **Left Mouse Button Up (`WM_LBUTTONUP`):** immediately snaps back to fit-to-screen view.
- Every new hold starts cleanly at the configured default `ZoomFactor`.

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
- Keys (`[Viewer]`): `ZoomFactor=3.0`, `LoopFolder=1`, `ShowHud=1`, `Fullscreen=1`, `BackgroundColor=#101010`, `UpscaleSmallImages=0`.

## 4. Milestone 2 — `v0.2 Daily Driver`
- **Delete to Recycle Bin (`Del`):** sends current file to Recycle Bin and advances to the next image.
- **Clipboard Copy:** `Ctrl+C` copies current image bitmap; `Ctrl+Shift+C` copies full file path.
- **Adjacent Image Prefetch:** background worker pre-decodes prev/next images for instant flipping on large photos.
- **Drag & Drop + `Ctrl+O` + Empty State:** graceful launch without arguments, drop files/folders onto window, native file picker.
- **Persistent Zoom Mode:** `Ctrl+Wheel` / `+`/`-` sticky zoom, `1` for 100% 1:1 original pixels, `0` reset fit.
- **Minimal Context Menu (RMB) & Hotkey Help (`F1`):** zero chrome until invoked.
- **Open in Explorer (`F3`) & Live Folder Watcher:** reveal current file in Explorer and refresh list on external folder changes.
- **README & Scoop Packaging:** user documentation and Scoop manifest with persisted `glanceview.ini`.

## 5. Milestone 3 — `v0.3 MaxView Essentials`
Zero-dependency native MaxView extras:
- **View-only GPU Rotation (`L`/`R`) & Flip (`H`/`V`)** via Direct2D transforms.
- **EXIF & File Metadata Overlay** (camera, lens, ISO, exposure, file size, date via WIC).
- **Animated GIF Playback** via native WIC multi-frame decoding.

## 6. Future Ideas (`backlog/drafts/`)
Kept as drafts to evaluate only after `v0.1`–`v0.3` prove themselves in daily use:
- Edge-hover auto-hide panels (FastStone MaxView style).
- Lossless JPEG rotation and basic Crop / Resize / Save As.
- Extended bundled decoders (animated WebP, standalone AVIF/HEIC, SVG).
- Archive browsing (`ZIP` / `CBZ`) without extracting.
- Slideshow mode and quick Copy/Move photo to favorite folder.

## 7. Explicit Non-Goals
- Full-featured image editor (layers, filters, retouching, drawing tools).
- Heavy file manager, folder tree browser, or photo library/catalog database.
- Tray-resident background daemon workaround or managed runtime frameworks (.NET/Electron).
