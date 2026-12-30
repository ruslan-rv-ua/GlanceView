---
id: TASK-18
title: Animated GIF playback via native WIC frames
status: To Do
assignee: []
created_date: '2026-12-30T19:11:58Z'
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
priority: low
type: feature
ordinal: 18000
workflow_history:
  - at: '2026-12-30T19:11:59Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Decode multi-frame GIF files using native WIC frame metadata (frame delay and disposal method) with Space pause/resume and zero external codec libraries.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Multi-frame GIFs animate smoothly at their declared frame delays
- [ ] #2 Hold-to-zoom works seamlessly while GIF is playing
<!-- AC:END -->
