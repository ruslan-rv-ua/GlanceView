---
id: TASK-13
title: Persistent zoom mode (Ctrl+Wheel, +/-, 0 fit, 1 actual 100%)
status: To Do
assignee: []
created_date: '2026-12-30T19:11:54Z'
updated_date: '2026-12-30T19:27:23Z'
field_updated_at:
  content: '2026-12-30T19:27:23.160Z'
labels:
  - v0.2
  - zoom
  - ux
milestone: m-1
dependencies:
  - TASK-4
documentation:
  - doc-1
decisions:
  - decision-1
  - decision-3
priority: medium
type: feature
ordinal: 12000
workflow_history:
  - at: '2026-12-30T19:11:55Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Add optional persistent zoom controls alongside temporary hold-to-zoom: Ctrl+Wheel or +/- for sticky zoom, 1 for 100% 1:1 original pixels, 0 to reset fit-to-screen, and LMB drag panning when zoomed.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Ctrl+Wheel and +/- zoom persistently around cursor; 0 resets to fit-to-screen
- [ ] #2 Pressing 1 toggles 100% actual pixel size (1:1)
- [ ] #3 Hold-to-zoom LMB behavior remains instant and unaffected when in fit-to-screen mode
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
