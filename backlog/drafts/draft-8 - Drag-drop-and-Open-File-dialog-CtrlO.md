---
id: DRAFT-8
title: Drag & drop and Open File dialog (Ctrl+O)
status: Draft
assignee: []
created_date: '2026-12-30T19:11:53Z'
updated_date: '2026-12-31T06:04:28Z'
field_updated_at:
  labels: '2026-12-30T23:07:03.570Z'
  content: '2026-12-30T23:07:03.570Z'
labels:
  - ux
  - files
dependencies:
  - TASK-3
  - TASK-5
  - TASK-21
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
priority: medium
type: feature
ordinal: 11000
workflow_history:
  - at: '2026-12-30T19:11:54Z'
    status: To Do
  - at: '2026-12-31T06:04:18Z'
    from: To Do
    status: Draft
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Images should also open without a file manager. The empty state for a launch without arguments is already part of v0.1 (TASK-3); this task adds ways to open something from it.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Dropping an image or folder onto the window opens it as if passed at launch; with several files the first one is used
- [ ] #2 Ctrl+O opens the native Windows file picker for the supported extensions; cancelling changes nothing
- [ ] #3 Both work from the empty state and the error screen, and the empty state mentions Ctrl+O
- [ ] #4 The limitation with programs running as administrator is documented in README
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
