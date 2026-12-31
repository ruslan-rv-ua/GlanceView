---
id: TASK-15
title: 'Live folder watcher: follow changes of the open folder'
status: To Do
assignee: []
created_date: '2026-12-30T19:11:56Z'
updated_date: '2026-12-31T06:15:12Z'
field_updated_at:
  labels: '2026-12-30T23:07:06.340Z'
  content: '2026-12-31T06:15:12.701Z'
labels:
  - files
milestone: m-1
dependencies:
  - TASK-5
  - TASK-8
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-5
priority: low
type: enhancement
ordinal: 8000
workflow_history:
  - at: '2026-12-30T19:11:57Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
While the window is open, other programs add, delete and rename images in the folder, but the list stays as it was at the start. Watch the open folder with ReadDirectoryChangesW, so that the list follows the changes. F3 (Open in Explorer) is TASK-31. The prefetch cache (TASK-10) comes later and takes care of its own entries.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Added, deleted and renamed images update the list after a short quiet period (about 300 ms), so mass changes cause one update
- [ ] #2 The current image stays selected and on screen; if it was deleted from outside, it stays visible until navigation, which continues from its former position
- [ ] #3 Deleting with Del does not cause a second jump or a flicker
- [ ] #4 If watching is not possible or its buffer overflows, the folder is scanned again and the viewer keeps working
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
