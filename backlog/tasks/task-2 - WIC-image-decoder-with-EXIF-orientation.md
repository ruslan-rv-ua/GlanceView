---
id: TASK-2
title: WIC image decoder with EXIF orientation
status: To Do
assignee: []
created_date: '2026-12-30T19:07:25Z'
updated_date: '2026-12-30T23:06:54Z'
field_updated_at:
  content: '2026-12-30T23:06:54.268Z'
  labels: '2026-12-30T23:06:54.268Z'
labels:
  - wic
  - files
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-6
  - decision-7
priority: high
type: feature
ordinal: 3000
workflow_history:
  - at: '2026-12-30T19:07:26Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Images must open upright and at the needed size, and a broken file must never close the viewer. The decoder is part of glanceview_core and is tested with real fixture files. Command line and folder list moved to TASK-21, the worker thread is TASK-22, single instance is TASK-24.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Decodes to premultiplied 32bppPBGRA at full resolution or to a requested maximum size, using IWICBitmapSourceTransform where supported and IWICBitmapScaler otherwise
- [ ] #2 All eight EXIF orientations produce the correct picture at both full and reduced size; the reported original size is the size after orientation
- [ ] #3 The first GIF frame is composed on the logical screen, including a partial frame with an offset
- [ ] #4 Missing, locked, corrupt, unsupported and too large files return a typed error according to decision-7
- [ ] #5 A size limit can be passed; an image above it is reduced with Fant and marked as reduced
- [ ] #6 tests/data contains small fixtures for orientations 1-8, a corrupt JPEG, a PNG with alpha, a GIF with a partial first frame and a Cyrillic file name, and CTest covers them
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
