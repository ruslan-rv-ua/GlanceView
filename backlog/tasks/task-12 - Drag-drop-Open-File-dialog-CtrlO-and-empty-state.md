---
id: TASK-12
title: Drag & drop, Open File dialog (Ctrl+O), and empty state
status: To Do
assignee: []
created_date: '2026-12-30T19:11:53Z'
updated_date: '2026-12-30T19:27:22Z'
field_updated_at:
  content: '2026-12-30T19:27:22.521Z'
labels:
  - v0.2
  - ux
  - files
milestone: m-1
dependencies:
  - TASK-2
documentation:
  - doc-1
decisions:
  - decision-1
priority: medium
type: feature
ordinal: 11000
workflow_history:
  - at: '2026-12-30T19:11:54Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Handle launching GlanceView with no arguments gracefully, support dropping an image or folder onto the window (WM_DROPFILES), and provide Ctrl+O file picker.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Launching without arguments shows a clean minimal prompt instead of exiting silently
- [ ] #2 Dragging an image or folder onto the window opens it immediately
- [ ] #3 Ctrl+O opens the native Windows file picker for images
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
