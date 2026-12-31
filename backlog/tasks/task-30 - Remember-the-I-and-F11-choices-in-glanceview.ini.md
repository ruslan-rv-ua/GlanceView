---
id: TASK-30
title: Remember the I and F11 choices in glanceview.ini
status: To Do
assignee: []
created_date: '2026-12-31T05:58:30Z'
updated_date: '2026-12-31T06:15:06Z'
field_updated_at:
  content: '2026-12-31T06:15:06.226Z'
labels:
  - config
  - ui
milestone: m-1
dependencies: []
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-2
priority: high
type: feature
ordinal: 1000
workflow_history:
  - at: '2026-12-31T05:58:31Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A user who hides the details in the corner (I) or prefers a window (F11) has to do it again at every start, or has to know about glanceview.ini and edit it by hand. The program should remember these two choices by itself.

Agreed with the user on 2026-12-31: the choice is written into glanceview.ini itself, not into a separate file, and at once, not when the program closes. This changes decision-2 and doc-1 §3.6, which say that GlanceView never writes the file. Other settings are not remembered here: window size and position are in DRAFT-6, settings in the menu in DRAFT-7.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Pressing I saves ShowHud and pressing F11 or Alt+Enter saves Fullscreen at once; the next start uses the saved values
- [ ] #2 The file that was read at the start is changed; only the value concerned changes or is added, while comments, other keys, unknown lines, BOM and line endings stay as they were
- [ ] #3 Without a settings file one is created with only the changed key: in the folder config next to the program if that folder exists, otherwise in %APPDATA%\GlanceView
- [ ] #4 If the file cannot be written, viewing continues without an error message and the existing file stays intact
- [ ] #5 With several open windows the last key press wins, and a change of the other key made in another window is not lost
- [ ] #6 Saving does not delay the reaction to the key or the start of the program
- [ ] #7 CTest covers the change of the file text and the choice of the place for a new file
- [ ] #8 decision-2, doc-1, doc-2 and README describe that GlanceView writes these two keys
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
