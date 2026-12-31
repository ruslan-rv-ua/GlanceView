---
id: TASK-4
title: Click-and-hold zoom (Loupe) with cursor-anchored pan
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T19:07:27Z'
updated_date: '2026-12-31T02:24:09Z'
field_updated_at:
  status: '2026-12-31T02:24:09.474Z'
  assignee: '2026-12-31T01:59:44.454Z'
  labels: '2026-12-30T23:06:56.113Z'
  content: '2026-12-31T02:24:08.602Z'
labels:
  - zoom
  - ux
milestone: m-0
dependencies:
  - TASK-3
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-4
  - decision-6
modified_files:
  - CMakeLists.txt
  - src/core/viewport.h
  - src/core/viewport.cpp
  - src/core/hold_zoom_controller.h
  - src/core/hold_zoom_controller.cpp
  - src/core/wheel_accumulator.h
  - src/ui/app_window.h
  - src/ui/app_window.cpp
  - src/ui/d2d_renderer.h
  - src/ui/d2d_renderer.cpp
  - src/ui/main.cpp
  - tests/test_viewport.cpp
  - tests/test_hold_zoom_controller.cpp
  - tests/test_wheel_accumulator.cpp
  - README.md
  - CHANGELOG.md
priority: high
type: feature
ordinal: 5000
workflow_history:
  - at: '2026-12-30T19:07:27Z'
    status: To Do
  - at: '2026-12-31T01:59:44Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T02:24:08Z'
    checked: {ac: [1, 2, 3, 4, 5, 6, 7, 8, 9], dod: [1, 2, 3, 4, 5]}
  - at: '2026-12-31T02:24:09Z'
    from: In Progress
    status: Done
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
This is the signature interaction of GlanceView: press to see real detail at once, move to look around, release to return. The feel depends on exact geometry, so formulas and expected values are fixed in doc-2 §4. The direct 1:1 pan mode is TASK-25; cursor hiding after inactivity is in TASK-1.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 viewport implements the formulas of doc-2 §4.1, and every row of the table in doc-2 §4.2 has a CTest case
- [x] #2 Pressing LMB zooms at once to the larger of ZoomFactor x fit and 100%, with the image point under the cursor staying in place unless the image bounds prevent it
- [x] #3 One cursor sweep across the image reaches all its edges; an axis on which the enlarged image fits the window stays centered; a press in the margin acts on the nearest image edge
- [x] #4 Each wheel step while holding changes the scale by 1.25 within the limits of doc-2 §4.1 and keeps the point under the cursor
- [x] #5 Release, WM_CAPTURECHANGED, WM_CANCELMODE and loss of focus return to fit; the next hold starts at the configured scale
- [x] #6 hold_zoom_controller is a pure state machine in core; tests cover repeated end events and keys during a hold (Esc exits, F11 ends the hold and toggles, navigation and RMB are ignored)
- [x] #7 In windowed mode the click that activates the window also zooms
- [x] #8 The cursor is hidden while holding and visible after release
- [x] #9 If the full resolution is not loaded yet, the loupe works on the screen-size version and sharpens without a jump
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
1. Tests first: extend tests/test_viewport.cpp with every row of doc-2 section 4.2 and with properties: whole pixels, anchor, both edges reachable by the last cursor pixel, centered axis, margin.
2. src/core/viewport: loupeStartScale, loupeScaleAfterWheel (limits after every step), loupeView. The result has the same type as the fit view, so the renderer draws both. The enlarged image also starts at whole pixels and has a whole size, otherwise 100% would be blurred. The last pixel of the image counts as its edge: a cursor never gets further in fullscreen.
3. src/core/hold_zoom_controller with tests: press, move, wheel, another image, end; which commands work during a hold.
4. wheel_accumulator: reset(), so that no remainder passes between zoom and navigation.
5. app_window: mouse messages, capture, the four end events, cursor; ZoomFactor from the config. A hold starts only on a visible image. A new image during a hold stays enlarged at its own start scale; an error screen ends the hold.
6. Measure drawing during a move for 12 and 50 MP photos, above and below 100%; limit the drawing to the visible part if it is slow.
7. Check the real program with a script that sends input only to its own window and compares the screen with the source pictures.
8. The user judges the feel with a real mouse.
9. Update doc-2, README, CHANGELOG and this task.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (i5-14500, UHD 770, Windows 11 build 26300, one monitor 1680x1050 at 100%, 60 Hz, MSYS2 UCRT64 GCC 16.2):
- Clean release and debug builds with -Werror; 198 of 198 tests pass in both, 36 of them new, also when every test is repeated 10 times.
- T_window and T_image have not changed: three alternating series of 20 launches each gave 38.4-39.2 ms (old) and 37.9-38.6 ms (new) for the window, 109.4-110 and 108.9-109.3 ms for a 12 MP JPEG.
- GlanceView.exe 373760 bytes (limit 500 KB, before 371200); the imported DLLs are the same.
- Drawing during a move takes one monitor refresh per frame (median 16.7 ms) at every scale from 33% to 350%, for 12 MP and 62 MP. The press is handled in 1-2 ms, the picture appears with the next refresh. Limiting the drawing to the visible part was not needed.

Real GlanceView.exe, compared with the source pictures through screenshots:
- 8000x4500, 12000x700, 900x9000, 4000x3000 and 800x600 in fullscreen and in a window; all edges and corners, the margin, positions outside the window. At 100% the screen shows the source pixels exactly (at most 1 of 255 for the 12000 px picture), enlarged pictures match a calculated linear interpolation.
- ZoomFactor 1.5, 3 and 10; UpscaleSmallImages=1; 20000x1500 (above the texture limit) has the right place and stays reduced until TASK-27.
- Wheel steps, both limits, small deltas, Ctrl+wheel ignored, no remainder between zoom and navigation in either direction.
- Navigation keys and right button do nothing; Esc closes within 35-70 ms; F11 in both directions; WM_CAPTURECHANGED, WM_CANCELMODE, WM_KILLFOCUS and repeated releases.
- A 62 MP JPEG: hold on the screen-size version, the full resolution came 0.3-0.4 s later; the content moved by less than 0.1 pixel.
- The next image arriving during a hold is enlarged at its own start scale; a damaged file ends the hold; a press on the error screen does nothing.
- Resize during a hold keeps the scale.
- With real mouse and keyboard input: click on the inactive window activates and zooms, release outside the window, Alt+Tab, F11, Esc, quick second press, cursor hidden during a hold (also for 3 s without a move) and visible after it, together with the inactivity timer.
- The user judged the feel with a real mouse and accepted it.

Two mistakes in the old formula of doc-2 were found by the tests and corrected there and in the code:
- In fullscreen the cursor stops at the last pixel, so the last pixels of a large photo could not be shown; now the last pixel of the image counts as its edge.
- A captured cursor outside the window pushed the picture back from the edge it had reached; now the nearest point of the image counts.

Behaviour to know:
- In windowed mode Windows sends the wheel to the window under the cursor, so the wheel does nothing in the loupe while the cursor is outside.
- Windows may send a mouse move with the real cursor position at any time; scripts that post messages have to repeat their position before a screenshot.

Not verified: a touchpad, a loupe at 150% scaling, a monitor faster than 60 Hz. A lost graphics device during a hold was only faked in a throwaway build.

For TASK-6: the active scale is the scale of the ImagePlace drawn in AppWindow::draw. HoldZoomController::filter lets only Exit and ToggleFullscreen through during a hold; the new command for I has to be added there.
For TASK-13 and TASK-25: a wheel with Ctrl is still ignored, also during a hold.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Holding the left mouse button enlarges the image at the cursor, moving the mouse looks around, releasing returns to the whole image. The geometry is in the core module viewport (loupeStartScale, loupeScaleAfterWheel, loupeView), the rules of a hold in the new pure state machine hold_zoom_controller; AppWindow only translates messages, captures the mouse and hides the cursor. The wheel changes the scale during a hold and never leaves a remainder for navigation. ZoomFactor takes effect. The loupe works in whole pixels, so 100% shows the exact source pixels.

Choices made here and written to doc-1 and doc-2: a hold starts only on a visible image; an image that arrives during a hold is enlarged as well; an error screen and F11 end the hold. Two mistakes in the formula of doc-2 (unreachable last pixels in fullscreen, picture moving back when the cursor leaves the window) are corrected.

Evidence: clean release and debug builds, 198 tests (36 new) repeated 10 times, screenshots of the real program compared with the source pixels, real mouse and keyboard input, feel accepted by the user. 60 frames per second for 12 and 62 MP photos at every scale, startup unchanged, 373760 bytes.

Not verified: touchpad, 150% scaling, monitors above 60 Hz. CI has not run, because it does not exist yet.
<!-- SECTION:FINAL_SUMMARY:END -->
