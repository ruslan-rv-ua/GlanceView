---
id: TASK-14
title: Minimal right-click context menu and hotkey help overlay (F1)
status: To Do
assignee: []
created_date: '2026-12-30T19:11:55Z'
updated_date: '2026-12-31T05:58:42Z'
field_updated_at:
  labels: '2026-12-30T23:07:05.426Z'
  content: '2026-12-31T05:58:42.303Z'
labels:
  - ui
milestone: m-1
dependencies:
  - TASK-6
  - TASK-8
  - TASK-9
  - TASK-15
  - TASK-30
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
priority: low
type: feature
ordinal: 13000
workflow_history:
  - at: '2026-12-30T19:11:56Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Provide a native Win32 context menu on right-click (Copy image, Copy path, Open in Explorer, Delete, Details in the corner, Fullscreen, Exit) and a toggleable F1 hotkey cheatsheet overlay.

Agreed with the user on 2026-12-31: Details in the corner (I) and Fullscreen (F11) show a check mark and do exactly the same as their keys, including saving the choice (TASK-30). The other settings in the menu are not part of this task, see DRAFT-7.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Right-click opens a native menu with Copy image, Copy path, Open in Explorer, Delete, Details in the corner, Fullscreen and Exit; items that need an image are disabled when none is shown
- [ ] #2 Details in the corner and Fullscreen show a check mark for the current state and do the same as I and F11, including saving the choice
- [ ] #3 Menu items show their hotkeys
- [ ] #4 The menu does not open during a loupe hold, and the cursor is visible while it is open
- [ ] #5 F1 toggles a concise DirectWrite hotkey cheatsheet overlay
- [ ] #6 Zero persistent UI chrome added to normal viewing mode
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
