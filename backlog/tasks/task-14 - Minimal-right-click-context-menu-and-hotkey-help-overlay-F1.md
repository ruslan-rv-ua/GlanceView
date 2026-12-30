---
id: TASK-14
title: Minimal right-click context menu and hotkey help overlay (F1)
status: To Do
assignee: []
created_date: '2026-12-30T19:11:55Z'
updated_date: '2026-12-30T23:07:05Z'
field_updated_at:
  content: '2026-12-30T23:07:05.426Z'
  labels: '2026-12-30T23:07:05.426Z'
labels:
  - ui
milestone: m-1
dependencies:
  - TASK-6
  - TASK-8
  - TASK-9
  - TASK-15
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
Provide a native Win32 context menu on right-click (Copy image, Copy path, Open in Explorer, Delete, Fullscreen, Exit) and a toggleable F1 hotkey cheatsheet overlay.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Right-click opens a native menu with Copy image, Copy path, Open in Explorer, Delete, Fullscreen and Exit; items that need an image are disabled when none is shown
- [ ] #2 The menu does not open during a loupe hold, and the cursor is visible while it is open
- [ ] #3 F1 toggles a concise DirectWrite hotkey cheatsheet overlay
- [ ] #4 Zero persistent UI chrome added to normal viewing mode
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
