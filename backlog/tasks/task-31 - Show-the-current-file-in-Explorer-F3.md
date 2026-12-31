---
id: TASK-31
title: Show the current file in Explorer (F3)
status: To Do
assignee: []
created_date: '2026-12-31T06:14:46Z'
labels:
  - files
milestone: m-1
dependencies:
  - TASK-5
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
priority: medium
type: feature
ordinal: 6000
workflow_history:
  - at: '2026-12-31T06:14:48Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
While viewing, a user wants to get to the file itself, for example to rename or move it, without looking for it by hand. Split from TASK-15 on 2026-12-31, so that the context menu (TASK-14) does not have to wait for the folder watcher.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 F3 opens Windows Explorer with the current image selected, also for Unicode paths and network folders
- [ ] #2 From fullscreen the Explorer window is visible in front of GlanceView
- [ ] #3 When no image is shown, F3 does nothing; if the file no longer exists, the viewer keeps working
- [ ] #4 F3 is ignored during a loupe hold
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
