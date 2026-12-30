---
id: TASK-4
title: Click-and-hold zoom (Loupe) with cursor-anchored pan
status: To Do
assignee: []
created_date: '2026-12-30T19:07:27Z'
updated_date: '2026-12-30T23:06:56Z'
field_updated_at:
  content: '2026-12-30T23:06:56.113Z'
  labels: '2026-12-30T23:06:56.113Z'
labels:
  - zoom
  - ux
milestone: m-0
dependencies:
  - TASK-3
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-4
  - decision-6
priority: high
type: feature
ordinal: 5000
workflow_history:
  - at: '2026-12-30T19:07:27Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
This is the signature interaction of GlanceView: press to see real detail at once, move to look around, release to return. The feel depends on exact geometry, so formulas and expected values are fixed in doc-2 §4. The direct 1:1 pan mode is TASK-25; cursor hiding after inactivity is in TASK-1.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 viewport implements the formulas of doc-2 §4.1, and every row of the table in doc-2 §4.2 has a CTest case
- [ ] #2 Pressing LMB zooms at once to the larger of ZoomFactor x fit and 100%, with the image point under the cursor staying in place unless the image bounds prevent it
- [ ] #3 One cursor sweep across the image reaches all its edges; an axis on which the enlarged image fits the window stays centered; a press in the margin acts on the nearest image edge
- [ ] #4 Each wheel step while holding changes the scale by 1.25 within the limits of doc-2 §4.1 and keeps the point under the cursor
- [ ] #5 Release, WM_CAPTURECHANGED, WM_CANCELMODE and loss of focus return to fit; the next hold starts at the configured scale
- [ ] #6 hold_zoom_controller is a pure state machine in core; tests cover repeated end events and keys during a hold (Esc exits, F11 ends the hold and toggles, navigation and RMB are ignored)
- [ ] #7 In windowed mode the click that activates the window also zooms
- [ ] #8 The cursor is hidden while holding and visible after release
- [ ] #9 If the full resolution is not loaded yet, the loupe works on the screen-size version and sharpens without a jump
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
