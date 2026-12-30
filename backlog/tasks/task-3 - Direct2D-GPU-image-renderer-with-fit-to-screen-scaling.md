---
id: TASK-3
title: Direct2D GPU image renderer with fit-to-screen scaling
status: To Do
assignee: []
created_date: '2026-12-30T19:07:26Z'
updated_date: '2026-12-30T19:27:17Z'
field_updated_at:
  content: '2026-12-30T19:27:17.461Z'
labels:
  - mvp
  - direct2d
milestone: m-0
dependencies:
  - TASK-2
  - TASK-7
documentation:
  - doc-1
decisions:
  - decision-1
priority: high
type: feature
ordinal: 4000
workflow_history:
  - at: '2026-12-30T19:07:27Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Render decoded WIC bitmaps via Direct2D hardware render target centered on a dark background, handling window resize and D2DERR_RECREATE_TARGET cleanly.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Displays decoded image centered in fit-to-screen mode with high-quality interpolation
- [ ] #2 Does not upscale small images above 100% by default (respects config)
- [ ] #3 Handles window resize, DPI changes, and device-lost recovery cleanly
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
