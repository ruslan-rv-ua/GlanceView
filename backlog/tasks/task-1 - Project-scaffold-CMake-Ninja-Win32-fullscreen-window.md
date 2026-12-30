---
id: TASK-1
title: 'Project scaffold: CMake + Ninja + Win32 fullscreen window'
status: To Do
assignee: []
created_date: '2026-12-30T19:07:25Z'
updated_date: '2026-12-30T23:06:53Z'
field_updated_at:
  content: '2026-12-30T23:06:53.338Z'
  labels: '2026-12-30T23:06:53.338Z'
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
priority: high
type: chore
ordinal: 1000
workflow_history:
  - at: '2026-12-30T19:07:25Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Set up the project so that every later task starts from a correct Windows program: CMake with presets for MSYS2 UCRT64, the glanceview_core library, a test target, and a borderless fullscreen window. Two traps are handled here from the start: MinGW does not embed a manifest by itself (without it Windows stretches the window and photos look blurred at 150%), and the Scoop gcc package leaks its headers into other compilers. Exact settings are in doc-3.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The release and debug presets build GlanceView.exe with the settings of doc-3 §3, also when Scoop gcc is on PATH and C_INCLUDE_PATH / CPLUS_INCLUDE_PATH are set
- [ ] #2 GlanceView.exe imports only DLLs listed in doc-3 §4
- [ ] #3 glanceview_core and glanceview_tests exist, every test case is registered separately, and ctest --no-tests=error passes with at least one smoke test
- [ ] #4 glanceview.rc embeds the manifest (PerMonitorV2, longPathAware, supportedOS Windows 10/11) and version info; the running process reports PerMonitorV2
- [ ] #5 The window opens borderless fullscreen without a splash screen on the monitor of the previous foreground window, then the one under the cursor, then the primary one; it is filled with the background color before Direct2D is initialized
- [ ] #6 Esc exits immediately; F11 and Alt+Enter toggle fullscreen and windowed mode without a beep; F10 does nothing; windowed mode starts at 80% of the work area and F11 restores the previous position
- [ ] #7 WM_DPICHANGED applies the suggested rectangle; after WM_DISPLAYCHANGE the window fits its monitor and is never left off-screen
- [ ] #8 In fullscreen the cursor hides after 2.5 s without movement and returns on movement, using WM_SETCURSOR (the CursorHideSec setting is connected in TASK-7)
- [ ] #9 --trace-startup and scripts/measure-startup.ps1 report T_window as defined in doc-1 §2; the warm median of 20 launches is at most 50 ms and is recorded in the task notes together with one cold start
- [ ] #10 doc-3 matches the real build, and the presence of d2d1_3.h in the installed MSYS2 package is confirmed
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified fullscreen toggle (F11/Alt+Enter), Esc exit and sharp rendering at 150% scaling
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
<!-- DOD:END -->
