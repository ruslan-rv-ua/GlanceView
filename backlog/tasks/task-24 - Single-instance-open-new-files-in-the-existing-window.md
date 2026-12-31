---
id: TASK-24
title: 'Single instance: open new files in the existing window'
status: To Do
assignee: []
created_date: '2026-12-30T23:06:26Z'
updated_date: '2026-12-31T06:15:08Z'
field_updated_at:
  content: '2026-12-31T06:15:08.056Z'
labels:
  - win32
  - ux
milestone: m-1
dependencies:
  - TASK-3
  - TASK-5
  - TASK-30
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-3
priority: medium
type: feature
ordinal: 3000
workflow_history:
  - at: '2026-12-30T23:06:27Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
With SingleInstance=1 a new launch should show its image in the open window instead of adding another one. Moved from v0.1, where the program normally starts in fullscreen and covers Total Commander, so a second launch is rare. Since TASK-30 the program remembers windowed mode; then opening one image after another from Total Commander is common, and without this task windows pile up. The handoff has several traps (foreground rules, startup race, hung instance, different privilege levels).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 With SingleInstance=1 a second launch passes its path via WM_COPYDATA, and the open window shows the new image and folder and comes to the front (AllowSetForegroundWindow is called by the new process)
- [ ] #2 The mutex is in the Local\ namespace; if it exists but the window does not yet, the new process retries for about 200 ms
- [ ] #3 The message is sent with SendMessageTimeout; if the existing window is hung or unreachable, including when it runs as administrator, the new process opens its own window
- [ ] #4 The received message is validated (identifier, length, terminator); parsing is a pure core function covered by CTest
- [ ] #5 A handoff during a loupe hold ends the hold
- [ ] #6 SingleInstance=0 opens a separate window for every launch
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
