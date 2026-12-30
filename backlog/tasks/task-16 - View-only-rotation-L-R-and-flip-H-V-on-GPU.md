---
id: TASK-16
title: View-only rotation (L/R) and flip (H/V) on GPU
status: To Do
assignee: []
created_date: '2026-12-30T19:11:57Z'
updated_date: '2026-12-30T23:07:07Z'
field_updated_at:
  content: '2026-12-30T23:07:07.263Z'
  labels: '2026-12-30T23:07:07.263Z'
labels:
  - direct2d
milestone: m-2
dependencies:
  - TASK-4
  - TASK-5
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
priority: low
type: feature
ordinal: 16000
workflow_history:
  - at: '2026-12-30T19:11:57Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Support instant 90-degree clockwise/counter-clockwise rotation (R/L) and horizontal/vertical flip (H/V) purely via Direct2D transforms without modifying files on disk.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 R and L rotate the view by 90 degrees clockwise and counter-clockwise using GPU transforms
- [ ] #2 H and V flip horizontally and vertically as seen on screen, also after rotation
- [ ] #3 Fit, loupe and pan use the rotated image size; Viewport has CTest cases for all four rotations and both flips
- [ ] #4 The transform is applied on top of the EXIF orientation and is reset when another image is shown
- [ ] #5 Original image file on disk is never modified
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
