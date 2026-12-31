---
id: TASK-29
title: Read glanceview.ini also from the config folder next to the program
status: To Do
assignee: []
created_date: '2026-12-31T04:47:49Z'
labels:
  - config
  - scoop
milestone: m-0
dependencies: []
documentation:
  - doc-1
decisions:
  - decision-2
priority: high
type: enhancement
ordinal: 7600
workflow_history:
  - at: '2026-12-31T04:47:50Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Scoop keeps a single persisted file through a hard link. Some editors save by replacing the file, which breaks the link, and the user's changes silently disappear at the next update. A persisted folder does not have this problem. In addition, the empty glanceview.ini that Scoop creates next to the program would hide an existing file in %APPDATA%\GlanceView. The user agreed on 2026-12-31 to look for the settings also in a folder config next to the program, and to persist that folder in the Scoop manifest (TASK-28). This changes the lookup order of decision-2 and doc-1 §3.6.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Settings are looked up in this order, the first existing file wins: glanceview.ini next to GlanceView.exe, config\glanceview.ini next to it, %APPDATA%\GlanceView\glanceview.ini, built-in defaults
- [ ] #2 A missing or empty config folder changes nothing: the file in %APPDATA% is still used
- [ ] #3 Unit tests cover the new place and the order of all places
- [ ] #4 decision-2, doc-1 §3.6 and README.md describe the new lookup order
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
