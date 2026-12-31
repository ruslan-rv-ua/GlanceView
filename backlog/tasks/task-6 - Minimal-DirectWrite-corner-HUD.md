---
id: TASK-6
title: Minimal DirectWrite corner HUD
status: To Do
assignee: []
created_date: '2026-12-30T19:07:28Z'
updated_date: '2026-12-31T01:31:36Z'
field_updated_at:
  labels: '2026-12-30T23:06:57.956Z'
  content: '2026-12-31T01:31:36.474Z'
labels:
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
  - decision-6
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
- [ ] #1 Displays filename, index/total (e.g. 1 / 24), original resolution, and the scale in percent of real pixels while zooming
- [ ] #2 The index appears once the folder scan has finished
- [ ] #3 The mark ↓ is shown next to the resolution when the image was reduced to the GPU limit
- [ ] #4 Toggles visibility with the I key in any keyboard layout; ShowHud sets the initial state
- [ ] #5 Legible on both bright and dark images, with text size following the monitor DPI
- [ ] #6 One cold start with an image (first launch after a reboot, scripts/measure-startup.ps1 -Cold -Image <12 MP JPEG>) is recorded in the task notes; it has no threshold (moved from TASK-3)
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
