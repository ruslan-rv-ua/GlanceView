---
id: TASK-10
title: Background prefetch cache for adjacent images
status: To Do
assignee: []
created_date: '2026-12-30T19:07:32Z'
updated_date: '2026-12-30T19:27:21Z'
field_updated_at:
  content: '2026-12-30T19:27:21.885Z'
labels:
  - v0.2
  - performance
milestone: m-1
dependencies:
  - TASK-5
documentation:
  - doc-1
decisions:
  - decision-1
  - decision-3
priority: medium
type: enhancement
ordinal: 10000
workflow_history:
  - at: '2026-12-30T19:07:33Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Pre-decode previous and next images on a lightweight background worker thread so flipping through large 20-50 MP photos feels instant.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Pre-decodes prev/next image asynchronously without blocking UI or zoom
- [ ] #2 Cancels stale decode jobs promptly when user scrolls rapidly
- [ ] #3 Keeps memory footprint bounded (e.g. current + prev + next only)
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
