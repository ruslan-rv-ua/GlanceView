---
id: TASK-16
title: View-only rotation (L/R) and flip (H/V) on GPU
status: To Do
assignee: []
created_date: '2026-12-30T19:11:57Z'
updated_date: '2026-12-30T19:27:25Z'
field_updated_at:
  content: '2026-12-30T19:27:25.106Z'
labels:
  - v0.3
  - direct2d
milestone: m-2
dependencies:
  - TASK-3
documentation:
  - doc-1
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
- [ ] #1 R and L rotate view 90 degrees instantly using GPU transforms
- [ ] #2 H and V flip view horizontally/vertically; zoom and pan respect active transform
- [ ] #3 Original image file on disk is never modified
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
