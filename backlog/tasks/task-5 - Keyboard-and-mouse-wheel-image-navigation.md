---
id: TASK-5
title: Keyboard and mouse wheel image navigation
status: To Do
assignee: []
created_date: '2026-12-30T19:07:28Z'
updated_date: '2026-12-31T01:29:30Z'
field_updated_at:
  labels: '2026-12-30T23:06:57.022Z'
  content: '2026-12-31T01:29:30.803Z'
labels:
  - navigation
milestone: m-0
dependencies:
  - TASK-3
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-5
priority: high
type: feature
ordinal: 4500
workflow_history:
  - at: '2026-12-30T19:07:28Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Flipping through a folder must be fast and predictable with a mouse, a touchpad and any keyboard layout. Touchpads send many small wheel deltas, a held key repeats faster than large photos can be decoded, and letter shortcuts break in the Ukrainian layout if characters are used instead of key codes.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Wheel up, Left, Backspace and PgUp show the previous image; wheel down, Right, Space and PgDn the next one; Home and End the first and last one
- [ ] #2 Wheel deltas are accumulated to 120 units per step, the remainder is dropped when the direction changes, and the horizontal wheel is ignored; covered by CTest
- [ ] #3 Shortcuts are mapped from virtual key codes in command_map, covered by CTest, and work in the Ukrainian layout
- [ ] #4 Holding an arrow key moves through the list without freezing: only the last requested image is decoded, and Esc responds at once
- [ ] #5 Looping works when LoopFolder=1 and stops at the ends when it is 0
- [ ] #6 On the error screen (damaged, missing or unreadable file) navigation to the other images of the folder and Esc keep working (moved from TASK-3)
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
