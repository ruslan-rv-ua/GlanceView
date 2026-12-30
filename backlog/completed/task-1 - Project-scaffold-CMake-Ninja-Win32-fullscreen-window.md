---
id: TASK-1
title: 'Project scaffold: CMake + Ninja + Win32 fullscreen window'
status: Done
assignee:
  - '@Ruslan'
created_date: '2026-12-30T19:07:25Z'
updated_date: '2026-12-30T23:25:51Z'
field_updated_at:
  status: '2026-12-30T23:25:51.502Z'
  assignee: '2026-12-30T23:15:52.916Z'
  labels: '2026-12-30T23:06:53.338Z'
  content: '2026-12-30T23:25:51.502Z'
labels:
  - build
  - win32
milestone: m-0
dependencies: []
documentation:
  - doc-1
  - doc-2
  - doc-3
decisions:
  - decision-1
  - decision-3
  - decision-4
modified_files:
  - CMakeLists.txt
  - CMakePresets.json
  - scripts/measure-startup.ps1
  - src
  - tests
  - AGENTS.md
priority: high
type: chore
ordinal: 1000
workflow_history:
  - at: '2026-12-30T19:07:25Z'
    status: To Do
  - at: '2026-12-30T23:15:52Z'
    from: To Do
    status: In Progress
  - at: '2026-12-30T23:21:01Z'
    checked: {ac: [1, 2, 3, 4, 7, 8, 10], dod: [1, 2]}
  - at: '2026-12-30T23:24:21Z'
    checked: {ac: [10]}
  - at: '2026-12-30T23:25:12Z'
    checked: {ac: [6]}
  - at: '2026-12-30T23:25:51Z'
    from: In Progress
    status: Done
    checked: {dod: [4]}
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Set up the project so that every later task starts from a correct Windows program: CMake with presets for MSYS2 UCRT64, the glanceview_core library, a test target, and a borderless fullscreen window. Two traps are handled here from the start: MinGW does not embed a manifest by itself (without it Windows stretches the window and photos look blurred at 150%), and the Scoop gcc package leaks its headers into other compilers. Exact settings are in doc-3.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The release and debug presets build GlanceView.exe with the settings of doc-3 §3, also when Scoop gcc is on PATH and C_INCLUDE_PATH / CPLUS_INCLUDE_PATH are set
- [x] #2 GlanceView.exe imports only DLLs listed in doc-3 §4
- [x] #3 glanceview_core and glanceview_tests exist, every test case is registered separately, and ctest --no-tests=error passes with at least one smoke test
- [x] #4 glanceview.rc embeds the manifest (PerMonitorV2, longPathAware, supportedOS Windows 10/11) and version info; the running process reports PerMonitorV2
- [ ] #5 The window opens borderless fullscreen without a splash screen on the monitor of the previous foreground window, then the one under the cursor, then the primary one; it is filled with the background color before Direct2D is initialized
- [x] #6 Esc exits immediately; F11 and Alt+Enter toggle fullscreen and windowed mode without a beep; F10 does nothing; windowed mode starts at 80% of the work area and F11 restores the previous position
- [x] #7 WM_DPICHANGED applies the suggested rectangle; after WM_DISPLAYCHANGE the window fits its monitor and is never left off-screen
- [x] #8 In fullscreen the cursor hides after 2.5 s without movement and returns on movement, using WM_SETCURSOR (the CursorHideSec setting is connected in TASK-7)
- [x] #9 doc-3 matches the real build, and the presence of d2d1_3.h in the installed MSYS2 package is confirmed
- [x] #10 --trace-startup and scripts/measure-startup.ps1 report T_window as defined in doc-1 §2; the warm median of 20 launches is at most 50 ms and is recorded in the task notes
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [x] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified fullscreen toggle (F11/Alt+Enter), Esc exit and sharp rendering at 150% scaling
- [x] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. CMakePresets.json (release, debug) with full compiler paths from GLANCEVIEW_UCRT64 and unset C_INCLUDE_PATH / CPLUS_INCLUDE_PATH; CMakeLists.txt with glanceview_core, GlanceView.exe, glanceview_tests.
2. Core, test first: command_map (Esc, F11, Alt+Enter), window_geometry (80% rectangle, fit to monitor, keep on screen), startup option --trace-startup.
3. Manifest and version info in glanceview.rc.
4. app_window: monitor choice, fullscreen toggle, DPI and display changes, cursor hiding; main: startup order and trace.
5. scripts/measure-startup.ps1.
6. Verify: hostile environment build, imports, size, live window checks, measurements.
7. Correct doc-3 and doc-2, update CHANGELOG/README if users are affected.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (i5-14500, UHD 770, Windows 11 build 26300, one monitor 1680x1050 at 100%):
- Release and debug build without warnings (also with -Werror) while Scoop gcc is on PATH and C_INCLUDE_PATH / CPLUS_INCLUDE_PATH point to it; no dependency of the release build comes from Scoop gcc. 14 of 14 tests pass.
- Imports: GDI32, KERNEL32, USER32, api-ms-win-crt-*. Size 266,240 bytes. One manifest embedded; the running process reports PerMonitorV2.
- T_window, warm, median of 20: 34.2 ms and 34.3 ms in two series (min 30.8, max 44.9).
- Real key presses in the live window: F11, Alt+Enter, F10, a lone Alt and Esc; F11 restores the previous rectangle; the cursor hides after 2.5 s and returns on movement; the screen pixel is #101010.
- Simulated by messages: WM_DPICHANGED, WM_DISPLAYCHANGE with a window off-screen and with a damaged fullscreen window; minimize and restore; maximized to fullscreen and back.
- d2d1_3.h is present in the installed MSYS2 package and compiles.
In fullscreen WM_DPICHANGED fits the window to the monitor instead of taking the scaled rectangle, which would not match the monitor.
Not verified yet: monitor choice with two monitors, absence of the beep by ear, 150% scaling, one cold start after a reboot.

By the user's decision the cold start measurement moved to TASK-3: it has no target value and a reboot was not possible now.
The user cannot check 150% scaling (scaling cannot be changed) or the monitor choice (there is no second monitor). Both remain unverified on real hardware.

The user confirmed on 2026-12-31 that F11 and Alt+Enter make no sound.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Project scaffold: CMake presets for MSYS2 UCRT64, glanceview_core library, 14 CTest cases, manifest and version info, a borderless fullscreen window with F11 / Alt+Enter / Esc, cursor hiding, --trace-startup and scripts/measure-startup.ps1.

Evidence: clean release and debug builds without warnings, all tests pass, only allowed DLLs, 266,240 bytes, T_window 34 ms (warm median of 20).

Closed with two items open by the user's decision, because the hardware is not available:
- acceptance criterion 5: monitor choice was not tried with two monitors (the rest of the criterion works on one monitor);
- Definition of Done 3: sharpness at 150% scaling was not seen on a real screen (the process reports PerMonitorV2; F11, Alt+Enter and Esc are verified).
The cold start measurement moved to TASK-3.
<!-- SECTION:FINAL_SUMMARY:END -->
