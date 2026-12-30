---
id: TASK-6
title: Minimal DirectWrite corner HUD
status: To Do
assignee: []
created_date: '2026-12-30T19:07:28Z'
updated_date: '2026-12-30T19:30:47Z'
field_updated_at:
  content: '2026-12-30T19:30:47.741Z'
labels:
  - mvp
  - hud
milestone: m-0
dependencies:
  - TASK-4
  - TASK-5
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
priority: medium
type: feature
ordinal: 7000
workflow_history:
  - at: '2026-12-30T19:07:29Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Render a subtle semi-transparent HUD overlay in the corner using DirectWrite showing filename, current index/total, image dimensions, and active zoom factor.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Displays filename, index/total (e.g. 1 / 24), resolution, and active zoom factor while zooming
- [ ] #2 Toggles visibility with the I key
- [ ] #3 Cleanly legible on both bright and dark images without cluttering the viewport
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
