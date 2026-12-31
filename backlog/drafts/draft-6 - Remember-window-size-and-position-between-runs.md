---
id: DRAFT-6
title: Remember window size and position between runs
status: Draft
assignee: []
created_date: '2026-12-31T05:47:42Z'
updated_date: '2026-12-31T05:50:52Z'
labels:
  - draft
  - config
  - window
dependencies: []
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Idea: Remember the size and position of the window between runs. Today windowed mode always starts at 80% of the work area, centered, and there is no setting to change that, so a user who prefers another place has to move the window at every start. Not urgent.

Points to settle before this becomes a task:
- Where to store it: in glanceview.ini or in a separate file. This depends on the open discussion about GlanceView writing its settings; decision-2 and doc-1 §3.6 currently say that it never writes them.
- When to save: once when the program closes, not at every move of the window.
- A saved position may be outside the screens after a monitor was unplugged or the resolution changed; the window must still open visibly.

Whether the program starts in fullscreen or in a window (F11) is not part of this idea; it is discussed together with remembering the I key.
<!-- SECTION:DESCRIPTION:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
