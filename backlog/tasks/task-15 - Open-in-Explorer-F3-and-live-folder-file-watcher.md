---
id: TASK-15
title: Open in Explorer (F3) and live folder file watcher
status: To Do
assignee: []
created_date: '2026-12-30T19:11:56Z'
updated_date: '2026-12-30T23:07:06Z'
field_updated_at:
  content: '2026-12-30T23:07:06.340Z'
  labels: '2026-12-30T23:07:06.340Z'
labels:
  - files
milestone: m-1
dependencies:
  - TASK-5
  - TASK-8
  - TASK-10
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-5
priority: low
type: enhancement
ordinal: 14000
workflow_history:
  - at: '2026-12-30T19:11:57Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Allow revealing the current file in Windows Explorer (F3) and monitor the open directory via ReadDirectoryChangesW so externally added/deleted files update the navigation list smoothly.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 F3 opens Windows Explorer with the current image selected
- [ ] #2 Added, deleted and renamed images update the list after a short quiet period (about 300 ms), so mass changes cause one update
- [ ] #3 The current image stays selected and on screen; if it was deleted from outside, it stays visible until navigation, which continues from its former position
- [ ] #4 Changed and deleted files are removed from the prefetch cache
- [ ] #5 Deleting with Del does not cause a second jump or a flicker
- [ ] #6 If watching is not possible or its buffer overflows, the folder is scanned again and the viewer keeps working
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
