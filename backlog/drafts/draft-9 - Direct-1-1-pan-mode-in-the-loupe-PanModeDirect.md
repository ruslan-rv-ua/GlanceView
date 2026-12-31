---
id: DRAFT-9
title: Direct 1:1 pan mode in the loupe (PanMode=Direct)
status: Draft
assignee: []
created_date: '2026-12-30T23:06:28Z'
updated_date: '2026-12-31T06:08:35Z'
labels:
  - zoom
  - ux
dependencies:
  - TASK-4
  - TASK-7
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-3
priority: low
type: feature
ordinal: 12200
workflow_history:
  - at: '2026-12-30T23:06:29Z'
    status: To Do
  - at: '2026-12-31T06:08:28Z'
    from: To Do
    status: Draft
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Some users prefer to grab the photo and drag it 1:1 instead of the proportional pan. Moved from v0.1 because it is a second pan model with its own problem: the cursor reaches the screen edge before the image does.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 With PanMode=Direct the image moves by exactly the distance of the mouse movement, clamped to the image bounds
- [ ] #2 Panning is not limited by the screen edge: the hidden cursor is moved back to the center and the jump does not affect the image
- [ ] #3 After release the cursor is visible again at the point where the button was pressed
- [ ] #4 Scale, wheel zoom and release behave as in the proportional mode
- [ ] #5 The pan logic is in core and covered by CTest
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
