---
id: TASK-18
title: Animated GIF playback via native WIC frames
status: To Do
assignee: []
created_date: '2026-12-30T19:11:58Z'
updated_date: '2026-12-30T23:07:09Z'
field_updated_at:
  content: '2026-12-30T23:07:09.151Z'
  labels: '2026-12-30T23:07:09.151Z'
labels:
  - wic
  - animation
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
  - decision-5
  - decision-6
priority: low
type: feature
ordinal: 18000
workflow_history:
  - at: '2026-12-30T19:11:59Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
GIF animations are common, and v0.1 shows only their first frame. Frames of a GIF are often partial and depend on the previous ones, so they must be composed correctly; the composition of the first frame already exists in TASK-2.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Frames are composed on the logical screen with frame offsets, transparency and all disposal methods (none, background, previous); covered by CTest with fixtures
- [ ] #2 Multi-frame GIFs animate at their declared delays; delays below 20 ms are played as 100 ms, as browsers do; the loop count is respected
- [ ] #3 Hold-to-zoom works while a GIF is playing
- [ ] #4 P pauses and resumes playback without affecting Space navigation
- [ ] #5 Frames are decoded on the worker, and memory for long animations stays bounded
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
