---
id: TASK-5
title: Keyboard and mouse wheel image navigation
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T19:07:28Z'
updated_date: '2026-12-31T01:51:50Z'
field_updated_at:
  status: '2026-12-31T01:51:50.156Z'
  assignee: '2026-12-31T01:51:48.282Z'
  labels: '2026-12-30T23:06:57.022Z'
  content: '2026-12-31T01:51:49.260Z'
labels:
  - navigation
milestone: m-0
dependencies:
  - TASK-3
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-5
modified_files:
  - CMakeLists.txt
  - src/core/wheel_accumulator.h
  - src/core/wheel_accumulator.cpp
  - src/core/command_map.h
  - src/core/command_map.cpp
  - src/ui/app_window.h
  - src/ui/app_window.cpp
  - src/ui/main.cpp
  - tests/test_wheel_accumulator.cpp
  - tests/test_command_map.cpp
  - README.md
  - CHANGELOG.md
priority: high
type: feature
ordinal: 4500
workflow_history:
  - at: '2026-12-30T19:07:28Z'
    status: To Do
  - at: '2026-12-31T01:45:41Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T01:51:48Z'
    checked: {ac: [1, 2, 3, 4, 5, 6], dod: [1, 2, 3, 4, 5]}
  - at: '2026-12-31T01:51:50Z'
    from: In Progress
    status: Done
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Flipping through a folder must be fast and predictable with a mouse, a touchpad and any keyboard layout. Touchpads send many small wheel deltas, a held key repeats faster than large photos can be decoded, and letter shortcuts break in the Ukrainian layout if characters are used instead of key codes.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Wheel up, Left, Backspace and PgUp show the previous image; wheel down, Right, Space and PgDn the next one; Home and End the first and last one
- [x] #2 Wheel deltas are accumulated to 120 units per step, the remainder is dropped when the direction changes, and the horizontal wheel is ignored; covered by CTest
- [x] #3 Shortcuts are mapped from virtual key codes in command_map, covered by CTest, and work in the Ukrainian layout
- [x] #4 Holding an arrow key moves through the list without freezing: only the last requested image is decoded, and Esc responds at once
- [x] #5 Looping works when LoopFolder=1 and stops at the ends when it is 0
- [x] #6 On the error screen (damaged, missing or unreadable file) navigation to the other images of the folder and Esc keep working (moved from TASK-3)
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
1. Tests first: wheel_accumulator (whole steps, remainder, change of direction) and the navigation keys in command_map.
2. AppWindow: one navigate(command, steps) for keys and wheel. It moves in FolderList by LoopFolder and calls DecodeWorker::show once, only when another image became the current one.
3. The previous image or message stays on the screen until the new result arrives, so there is no dark flash.
4. Before the folder list has arrived navigation does nothing (doc-2 section 3.1). Ctrl+wheel is ignored: it is reserved for zoom in v0.2, and touchpads send it for a pinch.
5. Check the real program with messages sent only to its own window; measure startup and size; repeat all tests.
6. Update doc-2, README, CHANGELOG and this task.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (i5-14500, Windows 11 build 26300, one monitor 1680x1050, MSYS2 UCRT64 GCC 16.2):
- Clean release and debug builds without warnings; 162 of 162 tests pass in both, 10 of them new, also when every test is repeated 10 times.
- T_window and T_image have not changed: 70 launches of the old and the new version in random alternation gave medians of 40.7 and 40.6 ms for the window and 111.1 ms for the image in both. While the machine was busier, both versions exceeded the 50 ms target for the window (54-57 ms).
- GlanceView.exe 371200 bytes (limit 500 KB); the imported DLLs are the same.

Real GlanceView.exe, driven by messages posted only to its own window and checked through its picture:
- Every key, the wheel, small deltas (3 x 40), a change of direction, several steps in one message; the horizontal wheel and Ctrl+wheel do nothing.
- LoopFolder 1 and 0; a folder with one image (nothing is read again); an empty folder.
- Damaged file, text file named .png, missing file and a file locked by another program between good ones; the locked file opens after it is released and visited again. Esc works on the error screens.
- Cyrillic folder and file names; five real photos (Windows wallpapers) compared with a Lanczos reduction: mean difference at most 0.15 of 255.
- Ukrainian layout: all eight keys, Esc and the wheel as real input (SendInput) while the window was in front.
- A key held for 60 repeats of 33 ms over 40 photos of 24 MP: the window answers within 1.2 ms, the right photo appears 77-121 ms after the last repeat, about half of the files are read. Esc during a hold closes within 53-66 ms (10 times).
- A 196 MP PNG: Esc closes in 43 ms while it loads; keys during loading are ignored.

Behaviour to know:
- Until the folder list has arrived, navigation does nothing and the keys are not remembered. The list follows the first image, so with a very slow first file navigation starts only after that file is shown.
- While a key is held, the worker decodes the last requested image whenever it is free. A photo that takes longer than the key repeat is outdated when it is ready and is not shown (decision-5), so with 24 MP photos the picture changes only after the key is released.
- One running decode cannot be interrupted: leaving the 196 MP file during its full-resolution decode took 1.7 s until the next image appeared.
- The previous image or message stays on screen until the new one is ready.

Not verified: the feel of a real wheel and touchpad.

For TASK-4: keys and wheel meet in AppWindow::navigate and AppWindow::onMouseWheel; ignore navigation there during a hold.
For TASK-6: during loading the path of the current image is already the new one while the old picture is still visible.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
GlanceView moves through the images of a folder with the wheel, touchpad and keyboard. The new core module wheel_accumulator turns wheel deltas into steps, command_map knows the navigation keys, and AppWindow::navigate moves in the FolderList by LoopFolder and asks the worker once for the new image. The previous picture stays until the new one is ready. It also works from the error screen. Ctrl+wheel is ignored, because it is reserved for zoom and touchpads send it for a pinch.

Evidence: clean release and debug builds, 162 tests (10 new) repeated 10 times, scenarios on the real program including the Ukrainian layout, held keys over 24 MP photos, damaged, missing and locked files. Startup time unchanged, 371200 bytes.

Not verified: the feel of a real wheel and touchpad. With photos that decode slower than the key repeat, the picture changes only after the key is released.
<!-- SECTION:FINAL_SUMMARY:END -->
