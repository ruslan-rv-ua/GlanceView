---
id: doc-2
title: GlanceView Architecture
created_date: '2026-12-30T19:30:44Z'
labels:
  - architecture
  - spec
---
# GlanceView — Architecture & Module Layout

## 1. Design Goals
- **Sub-50 ms cold start:** minimal Win32 startup path, no heavy initialization before first paint.
- **Strict core / UI separation:** all testable logic lives in `glanceview_core` (zero `HWND` or Direct2D coupling), enabling fast CTest TDD (`< 1 s`).
- **RAII everywhere:** thin `ComPtr`-style smart wrappers for WIC / Direct2D / DirectWrite interfaces; no manual leak-prone `Release()` chains.
- **Single standalone executable:** statically linked MinGW-w64 runtime (`-static-libgcc -static-libstdc++ -static`), linking only standard Windows system DLLs (`user32`, `gdi32`, `ole32`, `shlwapi`, `shell32`, `d2d1`, `dwrite`, `windowscodecs`).

## 2. Repository Directory Layout
```text
GlanceView/
├── CMakeLists.txt
├── .gitattributes
├── .gitignore
├── AGENTS.md
├── LICENSE
├── README.md
├── CHANGELOG.md
├── backlog/                    # PRD, Architecture, ADRs, Milestones, Tasks, Drafts
├── src/
│   ├── core/                   # glanceview_core static library (TDD via CTest)
│   │   ├── config.h / .cpp         # glanceview.ini parser, defaults, path resolution
│   │   ├── folder_list.h / .cpp    # folder scanning, WIC extension filter, StrCmpLogicalW sort, navigation
│   │   ├── viewport.h / .cpp       # fit-to-screen, cursor-anchored zoom, proportional & 1:1 pan clamping
│   │   ├── image_data.h            # decoded 32bppPBGRA pixel buffer + metadata (width, height, format)
│   │   └── wic_loader.h / .cpp     # WIC decoding + automatic EXIF orientation transform
│   ├── ui/                     # thin Win32 + Direct2D + DirectWrite shell (GlanceView.exe)
│   │   ├── main.cpp                # wWinMain, COM init, CLI args, single-instance WM_COPYDATA handoff
│   │   ├── app_window.h / .cpp     # WndProc, fullscreen/windowed toggle, cursor auto-hide, input routing
│   │   ├── d2d_renderer.h / .cpp   # Direct2D render target, checkerboard/bg, image draw, error screen, device-lost recovery
│   │   └── hud_renderer.h / .cpp   # DirectWrite minimal corner HUD & F1/Tab overlays
│   └── resources/
│       ├── app.manifest            # PerMonitorV2 DPI awareness + UTF-8/common controls
│       ├── glanceview.rc           # Icon, manifest, and Windows Version Info
│       └── glanceview.ico          # App icon (v0.2)
└── tests/                      # glanceview_tests.exe (CTest, never bundled in release exe)
    ├── test_runner.h               # Minimal zero-dependency assertion & test registry
    ├── test_main.cpp
    ├── test_config.cpp
    ├── test_folder_list.cpp
    ├── test_viewport.cpp
    └── test_wic_loader.cpp
```

## 3. Core Data Flow
1. **`wWinMain`** loads `Config` (`glanceview.ini` or defaults) and parses CLI arguments (`CommandLineToArgvW`).
2. If `SingleInstance=1` and an existing GlanceView window is found (via named mutex + window class), forward the target path via `WM_COPYDATA` and exit immediately.
3. **`FolderList`** resolves the target file/folder, enumerates sibling WIC-supported images sorted with `StrCmpLogicalW`, and tracks the active index.
4. **`WicLoader`** decodes the active image to premultiplied `32bppPBGRA` with EXIF orientation applied; failures return a typed error (never crash) so `D2DRenderer` displays a clean centered error message while keeping navigation active.
5. **`Viewport`** computes all display rectangles purely in floating-point DIPs/pixels:
   - **Normal mode:** centered fit-to-screen (optionally capping at 100% if `UpscaleSmallImages=0`).
   - **Hold-to-zoom (`LMB` down):** anchors the image point directly under the cursor at `ZoomFactor` (default `3.0×`).
   - **Proportional pan (`PanMode=Proportional`):** maps cursor movement smoothly across the full scrollable image extent so one screen sweep reaches every corner; clamped to image bounds.
   - **Direct pan (`PanMode=Direct`):** classic 1:1 pixel grab-and-drag; clamped to image bounds.
   - **Release (`LMB` up / `WM_CAPTURECHANGED`):** snaps immediately back to fit-to-screen.
6. **`D2DRenderer`** uploads the `ImageData` buffer to an `ID2D1Bitmap` and draws using the rectangle produced by `Viewport`, followed by `HudRenderer` if enabled.

## 4. Error Handling & Resilience
- **Corrupt / missing codec:** render centered message (`Cannot open: <filename>`) on the dark background; navigation (`←`/`→`/wheel) and `Esc` remain responsive.
- **Direct2D device lost (`D2DERR_RECREATE_TARGET`):** discard device-dependent resources (`ID2D1HwndRenderTarget`, `ID2D1Bitmap`, brushes) and recreate transparently on next `WM_PAINT`.
- **Window resize / DPI change (`WM_SIZE`, `WM_DPICHANGED`):** resize render target, update DPI, recompute `Viewport` without re-decoding the image from disk.
