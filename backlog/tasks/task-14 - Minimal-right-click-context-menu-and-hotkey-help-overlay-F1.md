---
id: TASK-14
title: Minimal right-click context menu and hotkey help overlay (F1)
status: To Do
assignee: []
created_date: '2026-12-30T19:11:55Z'
updated_date: '2026-12-30T19:27:23Z'
field_updated_at:
  content: '2026-12-30T19:27:23.797Z'
labels:
  - v0.2
  - ui
milestone: m-1
dependencies:
  - TASK-6
  - TASK-8
  - TASK-9
documentation:
  - doc-1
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
- [ ] #1 Right-click opens a clean native menu with core actions
- [ ] #2 F1 toggles a concise DirectWrite hotkey cheatsheet overlay
- [ ] #3 Zero persistent UI chrome added to normal viewing mode
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
