---
id: TASK-10
title: Background prefetch cache for adjacent images
status: To Do
assignee: []
created_date: '2026-12-30T19:07:32Z'
updated_date: '2026-12-31T06:15:13Z'
field_updated_at:
  labels: '2026-12-30T23:07:01.688Z'
  content: '2026-12-31T06:15:13.632Z'
labels:
  - performance
milestone: m-1
dependencies:
  - TASK-5
  - TASK-22
  - TASK-8
  - TASK-15
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-5
  - decision-6
priority: low
type: enhancement
ordinal: 10000
workflow_history:
  - at: '2026-12-30T19:07:33Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Flipping through 20-50 MP photos should feel instant. The decode worker from TASK-22 already exists; this task only adds requests for the neighbours and a cache. It is last on purpose: 24 MP photos already appear in about 0.1 s, so the gain is mostly for very large files and slow drives, and nothing else waits for it.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 After the current image is complete, the next and previous images are decoded ahead on the existing worker
- [ ] #2 A request for a visible image always goes before prefetch, and outdated prefetch requests are dropped
- [ ] #3 The cache is limited in megabytes (default 512 MB, CPU and GPU together); images that do not fit are not prefetched
- [ ] #4 Moving to a prefetched neighbour shows it without a visible loading state
- [ ] #5 The cache can drop a single file and everything; eviction is covered by CTest
- [ ] #6 Files deleted with Del, and files that the folder watcher reports as changed, renamed or deleted, are removed from the cache
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
