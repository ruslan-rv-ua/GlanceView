---
id: TASK-6
title: Minimal DirectWrite corner HUD
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T19:07:28Z'
updated_date: '2026-12-31T04:26:54Z'
field_updated_at:
  status: '2026-12-31T04:26:54.305Z'
  assignee: '2026-12-31T04:04:11.084Z'
  labels: '2026-12-30T23:06:57.956Z'
  content: '2026-12-31T04:26:53.456Z'
labels:
  - hud
milestone: m-0
dependencies:
  - TASK-4
  - TASK-5
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-6
modified_files:
  - CMakeLists.txt
  - src/core/hud_text.h
  - src/core/hud_text.cpp
  - src/core/command_map.h
  - src/core/command_map.cpp
  - src/core/hold_zoom_controller.cpp
  - src/ui/hud_renderer.h
  - src/ui/hud_renderer.cpp
  - src/ui/d2d_renderer.h
  - src/ui/d2d_renderer.cpp
  - src/ui/app_window.h
  - src/ui/app_window.cpp
  - src/ui/main.cpp
  - tests/test_hud_text.cpp
  - tests/test_command_map.cpp
  - tests/test_hold_zoom_controller.cpp
  - README.md
  - CHANGELOG.md
priority: medium
type: feature
ordinal: 7000
workflow_history:
  - at: '2026-12-30T19:07:29Z'
    status: To Do
  - at: '2026-12-31T04:04:11Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T04:20:56Z'
    checked: {ac: [1, 2, 3, 4, 5], dod: [1, 2, 3, 5]}
  - at: '2026-12-31T04:26:53Z'
    checked: {ac: [6], dod: [4]}
  - at: '2026-12-31T04:26:54Z'
    from: In Progress
    status: Done
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Render a subtle semi-transparent HUD overlay in the corner using DirectWrite showing filename, current index/total, image dimensions, and active zoom factor.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Displays filename, index/total (e.g. 1 / 24), original resolution, and the scale in percent of real pixels while zooming
- [x] #2 The index appears once the folder scan has finished
- [x] #3 The mark ↓ is shown next to the resolution when the image was reduced to the GPU limit
- [x] #4 Toggles visibility with the I key in any keyboard layout; ShowHud sets the initial state
- [x] #5 Legible on both bright and dark images, with text size following the monitor DPI
- [x] #6 One cold start with an image (first launch after a reboot, scripts/measure-startup.ps1 -Cold -Image <12 MP JPEG>) is recorded in the task notes; it has no threshold (moved from TASK-3)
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
1. Tests first: src/core/hud_text, a pure function that turns name, position in the folder, original size, reduced flag and scale into the text of the HUD. Missing parts are left out.
2. command_map: the I key (ToggleHud), ignored while it repeats; hold_zoom_controller lets it through during a hold.
3. src/ui/hud_renderer draws the text with DirectWrite on a dark half-transparent panel in the top left corner. d2d_renderer shares its DirectWrite factory with it and draws it over the image or the message.
4. app_window remembers name, position and size of what is on the screen, not of what is being loaded. ShowHud sets the initial state.
5. Error screen: only the position, because the message already has the name. Empty screen and plain background: no HUD. Long names: one line, shortened before the extension. Window too small for the panel: no HUD.
6. Measure T_window, T_image, frame time in the loupe and size against develop; prepare DirectWrite while the worker decodes if that saves time.
7. Check the real program with screenshots; ask for 150% scaling, the look and the cold start after a reboot.
8. Update doc-2, README, CHANGELOG and this task.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (i5-14500, UHD 770, Windows 11 build 26300, one monitor 1680x1050 at 100%, 60 Hz, MSYS2 UCRT64 GCC 16.2):
- Clean release and debug builds with -Werror; 210 of 210 tests pass in both, 12 of them new, also when every test is repeated 10 times.
- Startup with a 12 MP JPEG, 60 launches of each version in random order: T_window 39.2 ms before and 39.7 ms now, T_image 109.5 ms before and 111.5 ms now (target 150). Without loading the font while the worker decodes T_image was 113.8 ms.
- Moving in the loupe, 12 and 70 MP: median 16.7 ms per frame (one monitor refresh) with the HUD on and off, 99% of the frames within 18.1 ms; the CPU time per frame is below 1 ms in both cases.
- GlanceView.exe 379392 bytes (limit 500 KB, before 373760); the imported DLLs are the same.

Real GlanceView.exe, driven by messages to its own window and checked through screenshots:
- White, black, checkered and noisy images, light and dark BackgroundColor; Cyrillic, Japanese, Hebrew and emoji names; names of 219-237 characters in fullscreen and in windows down to 184x161 (shortened in front of the extension); no HUD at 184x91 and 120x21.
- One image (1 / 1), ten images, 20000 files: the first frame has no index, the next one has it. 20000x1500 shows the mark, also in the loupe.
- Loupe: percent at the start, after wheel steps, at the limit; it disappears after the release.
- I: on, off, during a hold, a held key switches once; ShowHud=0. Real key presses in the English and the Ukrainian layout.
- Slow 70 MP photos: 298 screenshots during navigation, name and picture always belonged together, 55 of them while the next image was loading; the same when the next image arrives during a hold.
- Damaged and missing file: only the position. Empty folder, no argument, missing folder: no HUD.

Choices: top left corner; error screen only with the position; empty screen without HUD; the old picture keeps its name until the new one is shown; names are shortened only when they do not fit the window.

Real check at 150% display scaling on 2026-12-31 (set for some seconds with the user's consent, then returned to 100%): GetDpiForWindow = 144; text and panel are 1.5 times larger in the window that was open during the change and after a new start in fullscreen, also in the loupe and with a long name; back at 100% the size is the old one.
The user saw screenshots and accepted the look.
Not verified: the HUD after a lost graphics device.

Cold start on 2026-12-31, run by the user with scripts/measure-startup.ps1 -Cold -Image <12 MP JPEG> 3 min 20 s after a restart (the event log reports a full boot, no fast startup): T_window 33.9 ms, T_image 109.2 ms. This is a single launch and not slower than warm launches (39.7 and 111.5 ms); Windows may have loaded parts of it before, this was not examined.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The top left corner shows the file name, the position in the folder, the original size, the mark ↓ for an image reduced to the GPU limit and, during a hold, the scale in percent. I switches it on and off, also during a hold; ShowHud sets the initial state. The text comes from the new core module hud_text, hud_renderer draws it with DirectWrite on a dark half-transparent panel, and AppWindow remembers name and position of the picture on the screen, so they stay right while the next image is loading. If a picture that is already shown cannot be drawn any more, the error message now names that picture and not the one being loaded.

Choices: the error screen shows only the position, the empty screen nothing; long names are shortened in front of the extension; a very small window has no HUD.

Evidence: clean release and debug builds, 210 tests (12 new) repeated 10 times, screenshots of the real program, 298 of them during slow navigation without a wrong name, real key presses in two keyboard layouts, 150% scaling, look accepted by the user. The loupe keeps 60 frames per second. T_window unchanged, T_image 111.5 ms against 109.5 ms (target 150), first launch after a restart 109.2 ms, 379392 bytes, no new DLLs.

Not verified: the HUD after a lost graphics device. CI has not run, because it does not exist yet.
<!-- SECTION:FINAL_SUMMARY:END -->
