---
id: TASK-10
title: Background prefetch cache for adjacent images
status: To Do
assignee: []
created_date: '2026-12-30T19:07:32Z'
updated_date: '2026-12-30T23:07:01Z'
field_updated_at:
  content: '2026-12-30T23:07:01.688Z'
  labels: '2026-12-30T23:07:01.688Z'
labels:
  - performance
milestone: m-1
dependencies:
  - TASK-5
  - TASK-22
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-5
  - decision-6
priority: medium
type: enhancement
ordinal: 10000
workflow_history:
  - at: '2026-12-30T19:07:33Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Flipping through 20-50 MP photos should feel instant. The decode worker from TASK-22 already exists; this task only adds requests for the neighbours and a cache.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 After the current image is complete, the next and previous images are decoded ahead on the existing worker
- [ ] #2 A request for a visible image always goes before prefetch, and outdated prefetch requests are dropped
- [ ] #3 The cache is limited in megabytes (default 512 MB, CPU and GPU together); images that do not fit are not prefetched
- [ ] #4 Moving to a prefetched neighbour shows it without a visible loading state
- [ ] #5 The cache can drop a single file and everything, for use by delete and the folder watcher; eviction is covered by CTest
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
