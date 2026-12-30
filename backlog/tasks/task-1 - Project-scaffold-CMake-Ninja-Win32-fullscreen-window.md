---
id: TASK-1
title: 'Project scaffold: CMake + Ninja + Win32 fullscreen window'
status: To Do
assignee: []
created_date: '2026-12-30T19:07:25Z'
updated_date: '2026-12-30T19:18:30Z'
field_updated_at:
  content: '2026-12-30T19:18:30.392Z'
labels:
  - mvp
  - build
  - win32
milestone: m-0
dependencies: []
documentation:
  - doc-1
decisions:
  - decision-1
priority: high
type: chore
ordinal: 1000
workflow_history:
  - at: '2026-12-30T19:07:25Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Set up CMakeLists.txt (C++20, MinGW-w64 static runtime, Direct2D/DirectWrite/WIC libs, PerMonitorV2 DPI manifest) and create a clean borderless fullscreen Win32 window on the monitor under cursor.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 CMake + Ninja builds a standalone GlanceView.exe with no external MinGW DLL dependencies
- [ ] #2 Launches in borderless fullscreen on the cursor monitor with zero splash screen
- [ ] #3 Esc exits immediately; F11 and Alt+Enter toggle fullscreen/windowed mode
- [ ] #4 Cold startup to visible window is under 50 ms
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
<!-- DOD:END -->
