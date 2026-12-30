---
id: TASK-3
title: Direct2D GPU image renderer with fit-to-screen scaling
status: To Do
assignee: []
created_date: '2026-12-30T19:07:26Z'
updated_date: '2026-12-30T23:24:22Z'
field_updated_at:
  labels: '2026-12-30T23:06:55.183Z'
  content: '2026-12-30T23:24:22.655Z'
labels:
  - direct2d
milestone: m-0
dependencies:
  - TASK-2
  - TASK-7
  - TASK-21
  - TASK-22
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-4
  - decision-5
  - decision-6
  - decision-7
priority: high
type: feature
ordinal: 4000
workflow_history:
  - at: '2026-12-30T19:07:27Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Show the decoded image with good quality at any size. Plain ID2D1RenderTarget::DrawBitmap has only linear interpolation, which gives visible moire when a large photo is reduced; decision-4 names the interface and modes to use. The screens for errors and for an empty folder belong here too, because every launch case needs something to show.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 The image is centered and fitted to the window; below 100% it is drawn through ID2D1DeviceContext with HIGH_QUALITY_CUBIC, at 100% and above with LINEAR
- [ ] #2 The render target DPI is fixed at 96 and at 150% scaling one image pixel at 100% covers exactly one device pixel
- [ ] #3 Small images are not enlarged above 100% unless UpscaleSmallImages=1
- [ ] #4 Replacing the screen-size version with the full resolution does not move or resize anything visible
- [ ] #5 An image with a side above GetMaximumBitmapSize() is shown reduced instead of failing
- [ ] #6 The CPU buffer is released after upload; after a lost device the resources are recreated and the image is decoded again
- [ ] #7 Resize and DPI change redraw correctly without decoding again
- [ ] #8 Transparent images are drawn over BackgroundColor
- [ ] #9 A failed image shows "Cannot open: <filename>"; without images "No images — Esc to exit" is shown; Esc and navigation keep working
- [ ] #10 T_image for a 12 MP JPEG is measured as defined in doc-1 §2 and recorded; if it exceeds 150 ms, the target or the design is reviewed with the user
- [ ] #11 One cold start (first launch after a reboot, scripts/measure-startup.ps1 -Cold) is recorded in the task notes; it has no threshold (moved from TASK-1)
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
