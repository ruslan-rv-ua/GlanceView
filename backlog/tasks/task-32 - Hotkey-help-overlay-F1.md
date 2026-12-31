---
id: TASK-32
title: Hotkey help overlay (F1)
status: To Do
assignee: []
created_date: '2026-12-31T06:14:48Z'
labels:
  - ui
milestone: m-1
dependencies:
  - TASK-6
  - TASK-8
  - TASK-9
  - TASK-13
  - TASK-14
  - TASK-31
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
priority: low
type: feature
ordinal: 9000
workflow_history:
  - at: '2026-12-31T06:14:50Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Hotkeys cannot be seen anywhere in the program, so a user has to look them up in README. Split from TASK-14 on 2026-12-31: the overlay lists all keys, so it comes after the tasks that add them, while the menu does not have to wait for all of them.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 F1 shows and hides a concise DirectWrite overlay with all hotkeys and mouse actions of the released version
- [ ] #2 The list matches doc-1 section 6 and README
- [ ] #3 The text is readable on light and dark images and fits a small window and high DPI
- [ ] #4 Nothing of the overlay is visible until F1 is pressed; F1 is ignored during a loupe hold
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
