---
id: TASK-7
title: Portable glanceview.ini configuration support
status: To Do
assignee: []
created_date: '2026-12-30T19:07:29Z'
updated_date: '2026-12-30T23:06:58Z'
field_updated_at:
  content: '2026-12-30T23:06:58.903Z'
  labels: '2026-12-30T23:06:58.903Z'
labels:
  - config
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-2
  - decision-3
priority: high
type: feature
ordinal: 2000
workflow_history:
  - at: '2026-12-30T19:07:30Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Users need a few settings that survive updates through Scoop persist. GlanceView reads glanceview.ini and never writes it. Keys, types, ranges and defaults are in doc-1 §3.6, the parser rules in decision-2. Keys marked v0.2 are added by their own tasks.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 All v0.1 keys of doc-1 §3.6 are read from [Viewer]; section and key names are case-insensitive
- [ ] #2 An invalid or out-of-range value uses the default of that key only and produces a warning; unknown keys produce a warning and are ignored
- [ ] #3 UTF-8 with and without BOM, CRLF and LF, comments, blank lines and an empty file are handled
- [ ] #4 Numbers use a dot as decimal separator whatever the locale
- [ ] #5 The first existing file is used: next to the exe, then %APPDATA%\GlanceView, then built-in defaults; the lookup takes the candidate paths as input
- [ ] #6 Fullscreen, BackgroundColor and CursorHideSec take effect in the window from TASK-1
- [ ] #7 Every rule above except the last has CTest cases that need no real user folders
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified portable glanceview.ini loading, built-in defaults, and %APPDATA% fallback
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
