---
id: TASK-5
title: Keyboard and mouse wheel image navigation
status: To Do
assignee: []
created_date: '2026-12-30T19:07:28Z'
updated_date: '2026-12-30T19:30:47Z'
field_updated_at:
  content: '2026-12-30T19:30:47.407Z'
labels:
  - mvp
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
priority: high
type: feature
ordinal: 6000
workflow_history:
  - at: '2026-12-30T19:07:28Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Support fast switching between images in the folder via mouse wheel (when LMB is not held) and keyboard shortcuts with configurable wrap-around looping.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Mouse wheel up/down switches previous/next image when LMB is not held
- [ ] #2 Left/Right, Space/Backspace, and Home/End navigate images cleanly
- [ ] #3 Wrap-around looping works when enabled and stops at ends when disabled
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
