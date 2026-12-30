---
id: TASK-1
title: 'Project scaffold: CMake + Ninja + Win32 fullscreen window'
status: To Do
assignee: []
created_date: '2026-12-30T19:07:25Z'
updated_date: '2026-12-30T19:30:48Z'
field_updated_at:
  content: '2026-12-30T19:30:48.650Z'
labels:
  - mvp
  - build
  - win32
milestone: m-0
dependencies: []
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
priority: high
type: chore
ordinal: 1000
workflow_history:
  - at: '2026-12-30T19:07:25Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Set up CMakeLists.txt (C++20, MinGW-w64 static runtime, Direct2D/DirectWrite/WIC libs, PerMonitorV2 DPI manifest, glanceview_core static library, and CTest glanceview_tests target), .gitignore, and a clean borderless fullscreen Win32 window on the monitor under cursor.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 CMake + Ninja builds a standalone GlanceView.exe with no external MinGW DLL dependencies
- [ ] #2 CMake configures glanceview_core static library and CTest target (ctest --output-on-failure passes)
- [ ] #3 Launches in borderless fullscreen on the cursor monitor with zero splash screen
- [ ] #4 Esc exits immediately; F11 and Alt+Enter toggle fullscreen/windowed mode
- [ ] #5 Cold startup to visible window is under 50 ms
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Merged cleanly into develop via git flow
- [ ] #3 Manually verified cold startup (<50 ms), borderless fullscreen toggle (F11/Alt+Enter), and Esc exit
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
