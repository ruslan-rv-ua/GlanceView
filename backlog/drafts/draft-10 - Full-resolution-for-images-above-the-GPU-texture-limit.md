---
id: DRAFT-10
title: Full resolution for images above the GPU texture limit
status: Draft
assignee: []
created_date: '2026-12-30T23:06:31Z'
updated_date: '2026-12-31T06:10:57Z'
labels:
  - direct2d
  - performance
dependencies:
  - TASK-4
  - TASK-6
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-4
  - decision-6
priority: low
type: enhancement
ordinal: 12600
workflow_history:
  - at: '2026-12-30T23:06:33Z'
    status: To Do
  - at: '2026-12-31T06:10:48Z'
    from: To Do
    status: Draft
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
In v0.1 panoramas and scans with a side above GetMaximumBitmapSize() are reduced, so the loupe does not show their real pixels. Direct2D 1.3 image sources (ID2D1DeviceContext2::CreateImageSourceFromWic) can split such images into tiles and may solve this without own tiling code (decision-6).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 It is verified and recorded whether CreateImageSourceFromWic works with the render target of decision-4; if not, own tiles are used
- [ ] #2 An image with a side above the GPU limit shows its real pixels at 100% in the loupe, and the HUD no longer shows the reduction mark
- [ ] #3 Esc and navigation respond immediately while such an image is loading
- [ ] #4 Peak memory for a 200 MP image is measured and recorded in the task notes
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
