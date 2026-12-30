---
id: TASK-13
title: Persistent zoom mode (Ctrl+Wheel, +/-, 0 fit, 1 actual 100%)
status: To Do
assignee: []
created_date: '2026-12-30T19:11:54Z'
updated_date: '2026-12-30T23:07:04Z'
field_updated_at:
  content: '2026-12-30T23:07:04.497Z'
  labels: '2026-12-30T23:07:04.497Z'
labels:
  - zoom
  - ux
milestone: m-1
dependencies:
  - TASK-4
documentation:
  - doc-1
  - doc-2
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
For longer inspection holding the button is tiring, so zoom can also stay on. This adds a third view state, Sticky, in which LMB drags the image instead of starting the loupe. States and transitions are defined in doc-1 §4.2.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Transitions between Fit, Hold and Sticky follow doc-1 §4.2 and are covered by CTest
- [ ] #2 Ctrl+Wheel zooms around the cursor in steps of 1.25; + and - do the same around the window center
- [ ] #3 1 switches to 100%, pressed again at 100% it returns to fit; 0 always returns to fit; a new image starts in fit
- [ ] #4 Dragging with LMB in Sticky pans 1:1 within the image bounds, and release keeps the zoom
- [ ] #5 Keys work on the main keyboard and the numeric keypad (VK_OEM_PLUS, VK_OEM_MINUS, VK_ADD, VK_SUBTRACT, 0, 1, VK_NUMPAD0, VK_NUMPAD1)
- [ ] #6 In Fit the loupe behaves exactly as before
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
