---
id: TASK-18
title: Animated GIF playback via native WIC frames
status: To Do
assignee: []
created_date: '2026-12-30T19:11:58Z'
updated_date: '2026-12-30T19:27:26Z'
field_updated_at:
  content: '2026-12-30T19:27:26.372Z'
labels:
  - v0.3
  - wic
  - animation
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
ordinal: 18000
workflow_history:
  - at: '2026-12-30T19:11:59Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Decode multi-frame GIF files using native WIC frame metadata (frame delay and disposal method) with P to pause/resume playback (keeping Space strictly for next image) and zero external codec libraries.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Multi-frame GIFs animate smoothly at their declared frame delays
- [ ] #2 Hold-to-zoom works seamlessly while GIF is playing
- [ ] #3 Pressing P pauses/resumes GIF playback without conflicting with Space navigation
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
