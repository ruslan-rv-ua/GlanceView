---
id: TASK-3
title: Direct2D GPU image renderer with fit-to-screen scaling
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T19:07:26Z'
updated_date: '2026-12-31T01:32:13Z'
field_updated_at:
  status: '2026-12-31T01:32:13.160Z'
  assignee: '2026-12-31T01:09:43.865Z'
  labels: '2026-12-30T23:06:55.183Z'
  content: '2026-12-31T01:32:13.160Z'
labels:
  - direct2d
milestone: m-0
dependencies:
  - TASK-2
  - TASK-7
  - TASK-21
  - TASK-22
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-4
  - decision-5
  - decision-6
  - decision-7
modified_files:
  - CMakeLists.txt
  - scripts/make-fixtures.py
  - scripts/measure-startup.ps1
  - src/core/viewport.h
  - src/core/viewport.cpp
  - src/core/wic_loader.cpp
  - src/core/folder_list.h
  - src/core/folder_list.cpp
  - src/ui/d2d_renderer.h
  - src/ui/d2d_renderer.cpp
  - src/ui/app_window.h
  - src/ui/app_window.cpp
  - src/ui/main.cpp
  - src/ui/startup_trace.h
  - src/ui/startup_trace.cpp
  - tests/test_viewport.cpp
  - tests/test_folder_list.cpp
  - tests/test_wic_loader.cpp
  - README.md
  - CHANGELOG.md
priority: high
type: feature
ordinal: 4000
workflow_history:
  - at: '2026-12-30T19:07:27Z'
    status: To Do
  - at: '2026-12-31T01:09:43Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T01:27:54Z'
    checked: {ac: [1, 3, 4, 5, 6, 7, 8, 10], dod: [1, 2, 3, 5]}
  - at: '2026-12-31T01:29:29Z'
    checked: {ac: [2, 9]}
  - at: '2026-12-31T01:32:13Z'
    from: In Progress
    status: Done
    checked: {dod: [4]}
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Show the decoded image with good quality at any size. Plain ID2D1RenderTarget::DrawBitmap has only linear interpolation, which gives visible moire when a large photo is reduced; decision-4 names the interface and modes to use. The screens for errors and for an empty folder belong here too, because every launch case needs something to show.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The image is centered and fitted to the window; below 100% it is drawn through ID2D1DeviceContext with HIGH_QUALITY_CUBIC, at 100% and above with LINEAR
- [x] #2 The render target DPI is fixed at 96 and at 150% scaling one image pixel at 100% covers exactly one device pixel
- [x] #3 Small images are not enlarged above 100% unless UpscaleSmallImages=1
- [x] #4 Replacing the screen-size version with the full resolution does not move or resize anything visible
- [x] #5 An image with a side above GetMaximumBitmapSize() is shown reduced instead of failing
- [x] #6 The CPU buffer is released after upload; after a lost device the resources are recreated and the image is decoded again
- [x] #7 Resize and DPI change redraw correctly without decoding again
- [x] #8 Transparent images are drawn over BackgroundColor
- [x] #9 A failed image shows "Cannot open: <filename>"; without images "No images — Esc to exit" is shown; Esc keeps working (navigation on the error screen moved to TASK-5)
- [x] #10 T_image for a 12 MP JPEG is measured as defined in doc-1 §2 and recorded; if it exceeds 150 ms, the target or the design is reviewed with the user
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [x] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [x] #3 All CTest unit tests pass (ctest --output-on-failure)
- [x] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [x] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Tests first: tests/test_viewport.cpp. src/core/viewport.h/.cpp: fitInto (size inside a box, the same rounding as the decoder) and fitView (scale and rectangle in whole pixels, centered, optional enlarging). targetSize of wic_loader uses fitInto, so the screen-size version has exactly the size of its place on screen.
2. src/ui/d2d_renderer.h/.cpp: factory, ID2D1HwndRenderTarget at 96 DPI, ID2D1DeviceContext, bitmap upload, drawing of the background, the image and a centered message. DirectWrite is loaded with the first message only. A lost device is reported to the window, which recreates the target and requests the image again.
3. src/ui/app_window: state of the window (loading, image, cannot open, no images), results of the worker, WM_PAINT, WM_SIZE, error screens. A folder error counts only while nothing is shown. The first request starts before Direct2D and assumes a limit of 16384; it is repeated if the GPU allows less.
4. src/ui/main: opens the target, initializes the renderer after the window is shown, message box and non-zero exit code if Direct2D does not work.
5. --trace-startup with an image writes T_image_us; scripts/measure-startup.ps1 gets -Image.
6. Compare T_window and size before and after; if importing d2d1.dll and dwrite.dll delays the window, load them at run time.
7. Verify the real program with screenshots: sizes, orientations, Cyrillic paths, transparency, small and too large images, damaged file, empty and unreadable folder, no arguments, resize, F11, lost device.
8. Update doc-2, doc-3, README, CHANGELOG; cold start after a reboot by the user; finalize.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (i5-14500, UHD 770, Windows 11 build 26300, one monitor 1680x1050 at 100%, MSYS2 UCRT64 GCC 16.2):
- Clean release and debug builds with -Werror; 152 of 152 tests pass in both, 16 of them new, also when every test is repeated 10 times.
- T_image for a 12 MP JPEG (4000x3000, 5.6 MB), warm, median of 20: 107.3, 108.4, 118.6 and 122.8 ms (target 150 ms). The two higher values were taken while the machine was busier.
- T_window is not slower than before this task: 37.4, 38.1, 38.4 ms against 39.2, 40.6, 38.9 ms for the previous version, measured alternately. On the busier machine the medians of single series went up to 48.6 ms.
- GlanceView.exe 370176 bytes (limit 500 KB). New imports: d2d1.dll and DWrite.dll; they do not delay the window.

Real GlanceView.exe, compared with the source pictures through screenshots:
- 100%: pictures of 33x21, 1x1 and 801x601 pixels are on the screen pixel by pixel. UpscaleSmallImages=1 enlarges them to the window.
- Reduction: a 3000x3000 ring pattern shows no moire (remaining contrast 3.2, Lanczos 1.9, no filter 90); 12 MP photo against Lanczos: mean difference 0.6 of 255.
- Orientation 1, 3 and 6, Cyrillic paths, a folder with a trailing backslash, 50 MP, 16384x12288, 3000x24000.
- 20000x1500 is shown reduced (limit of this GPU: 16384).
- Transparent PNG over #101010 matches the calculated colors (difference below 1 of 255); over #204060 and #F0F0F0 it was checked by eye.
- Error screen for a damaged file, a text file named .jpg, a missing file, folder and drive and a folder without read permission; an image inside such a folder opens and stays. Empty screen for no argument, an empty folder and a folder without images. Text is readable on dark and light backgrounds and long names wrap.
- F11, resizing down to no client area, minimizing and maximizing with the image file already deleted: nothing is decoded again.
- Esc closes within 25-160 ms, also at any moment while a 200 MP file is loading.

First version and full resolution take exactly the same place. The content did move by up to 0.4 pixels when the JPEG codec rounded an odd size up; the decoder of TASK-2 now avoids that (limit 0.25 pixels, measured 0.02). It costs about 15-30 ms, only for such sizes.

Checked with throwaway builds that fake the condition, not with a real event:
- a lost device at the first and at a later frame, during both uploads, on the error and the empty screen; a device that is lost again and again ends with a message box and exit code 1;
- no memory on the GPU, texture limits of 2048 and 1024, Direct2D that does not start;
- WM_DPICHANGED to 150%: the picture stays exact pixel by pixel, text grows, nothing is decoded again.

Behaviour to know:
- After upload only about 20 MB of ordinary memory are in use besides GPU memory. The Intel driver keeps a second copy of the image (424 MB for 50 MP); uploading in strips does not change that.
- When F11 switches the mode, the old content may be visible for one frame (about 16 ms), because Windows changes the window and its content separately.
- The interpolation follows the scale of the bitmap: the screen-size version is copied 1:1, HIGH_QUALITY_CUBIC works from the full resolution.
- A drive root in a message is shown as its path, because it has no name.

For TASK-5: AppWindow::list_ holds the folder; after moving in it call requestCurrentImage(). It switches to Screen::Loading, where every paint draws only the background.

Real check at 150% display scaling on 2026-12-31 (set for some seconds with the user's consent, then returned to 100%): with GetDpiForWindow = 144 an 801x601 picture is on the screen pixel by pixel in the window that was open during the change, after F11 and after a new start in fullscreen. The text of the error screen is 1.5 times larger and shrinks again when the scaling returns to 100%. This also settles the open point of TASK-1 about sharpness at 150%.
By the user's decision the navigation part of criterion 9 moved to TASK-5, because navigation does not exist yet.

By the user's decision the cold start measurement moved to TASK-6: it has no threshold and a reboot was not possible now. TASK-6 adds DirectWrite to the startup, so the value measured there is closer to the finished version.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
GlanceView shows images. The new d2d_renderer draws through ID2D1HwndRenderTarget and ID2D1DeviceContext in physical pixels: the image fitted and centered, "Cannot open: <name>" and "No images — Esc to exit". The new core module viewport holds the fit geometry in whole pixels and shares its rounding with the decoder, so the full resolution takes exactly the place of the screen-size version. AppWindow keeps the state of the window, passes the real window size and the texture limit of the GPU to the worker, redraws after resize and DPI changes without decoding, and recovers from a lost device by decoding again. BackgroundColor and UpscaleSmallImages take effect. --trace-startup and scripts/measure-startup.ps1 -Image measure T_image.

The decoder no longer moves JPEG content by a fraction of a pixel when the codec rounds an odd size up.

Evidence: clean release and debug builds with -Werror, 152 tests (16 new), screenshots of the real program compared with the source pictures, also at real 150% scaling. T_image 107-123 ms for a 12 MP JPEG (target 150), T_window unchanged, 370176 bytes, only allowed DLLs.

Not checked with a real event: a lost graphics device and a GPU with a smaller texture limit; both were faked in throwaway builds. The cold start measurement moved to TASK-6, navigation on the error screen to TASK-5, both by the user's decision. CI has not run, because nothing is pushed yet.
<!-- SECTION:FINAL_SUMMARY:END -->
