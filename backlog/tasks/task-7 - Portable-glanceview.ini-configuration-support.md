---
id: TASK-7
title: Portable glanceview.ini configuration support
status: To Do
assignee: []
created_date: '2026-12-30T19:07:29Z'
updated_date: '2026-12-30T19:30:50Z'
field_updated_at:
  content: '2026-12-30T19:30:50.372Z'
labels:
  - mvp
  - config
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-2
  - decision-3
priority: medium
type: feature
ordinal: 2000
workflow_history:
  - at: '2026-12-30T19:07:30Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Load settings from glanceview.ini next to GlanceView.exe (with %APPDATA%\GlanceView\glanceview.ini fallback if read-only), using sensible defaults when absent.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Reads ZoomFactor, PanMode, SingleInstance, LoopFolder, ShowHud, Fullscreen, BackgroundColor, UpscaleSmallImages, TransparentCheckerboard, CursorHideSec from [Viewer]
- [ ] #2 Works cleanly with built-in defaults when no INI file exists
- [ ] #3 Supports portable mode next to .exe and read-only fallback to %APPDATA%\GlanceView
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Merged cleanly into develop via git flow
- [ ] #3 Manually verified portable glanceview.ini loading, built-in defaults, and %APPDATA% fallback
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
