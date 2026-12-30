---
id: TASK-7
title: Portable glanceview.ini configuration support
status: To Do
assignee: []
created_date: '2026-12-30T19:07:29Z'
updated_date: '2026-12-30T19:18:34Z'
field_updated_at:
  content: '2026-12-30T19:18:34.158Z'
labels:
  - mvp
  - config
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-1
decisions:
  - decision-2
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
- [ ] #1 Reads ZoomFactor, LoopFolder, ShowHud, Fullscreen, BackgroundColor, UpscaleSmallImages from [Viewer]
- [ ] #2 Works cleanly with built-in defaults when no INI file exists
- [ ] #3 Supports portable mode next to .exe and read-only fallback to %APPDATA%\GlanceView
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
<!-- DOD:END -->
