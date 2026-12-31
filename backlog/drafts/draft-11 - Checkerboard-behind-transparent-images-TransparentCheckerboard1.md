---
id: DRAFT-11
title: Checkerboard behind transparent images (TransparentCheckerboard=1)
status: Draft
assignee: []
created_date: '2026-12-30T23:06:29Z'
updated_date: '2026-12-31T06:15:16Z'
labels:
  - direct2d
dependencies:
  - TASK-3
  - TASK-7
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-4
priority: low
type: enhancement
ordinal: 12400
workflow_history:
  - at: '2026-12-30T23:06:31Z'
    status: To Do
  - at: '2026-12-31T06:15:14Z'
    from: To Do
    status: Draft
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
On the dark background dark parts of a transparent PNG cannot be seen. An optional checkerboard makes transparency visible. Moved from v0.1 because it is not needed for basic viewing.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 With TransparentCheckerboard=1 a subtle checkerboard is drawn behind images with transparency, only inside the image rectangle
- [ ] #2 Squares keep their size on screen while zooming and scale with the monitor DPI
- [ ] #3 Images without transparency and the default setting look as before
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
