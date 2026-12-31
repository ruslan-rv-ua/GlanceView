---
id: TASK-29
title: Read glanceview.ini also from the config folder next to the program
status: Done
assignee: []
created_date: '2026-12-31T04:47:49Z'
updated_date: '2026-12-31T04:54:19Z'
field_updated_at:
  status: '2026-12-31T04:54:19.590Z'
  content: '2026-12-31T04:54:19.590Z'
labels:
  - config
  - scoop
milestone: m-0
dependencies: []
documentation:
  - doc-1
decisions:
  - decision-2
modified_files:
  - src/core/config.cpp
  - tests/test_config.cpp
priority: high
type: enhancement
ordinal: 7600
workflow_history:
  - at: '2026-12-31T04:47:50Z'
    status: To Do
  - at: '2026-12-31T04:53:15Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T04:54:19Z'
    from: In Progress
    status: Done
    checked: {ac: [1, 2, 3, 4], dod: [1, 2, 3, 4, 5]}
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Scoop keeps a single persisted file through a hard link. Some editors save by replacing the file, which breaks the link, and the user's changes silently disappear at the next update. A persisted folder does not have this problem. In addition, the empty glanceview.ini that Scoop creates next to the program would hide an existing file in %APPDATA%\GlanceView. The user agreed on 2026-12-31 to look for the settings also in a folder config next to the program, and to persist that folder in the Scoop manifest (TASK-28). This changes the lookup order of decision-2 and doc-1 §3.6.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Settings are looked up in this order, the first existing file wins: glanceview.ini next to GlanceView.exe, config\glanceview.ini next to it, %APPDATA%\GlanceView\glanceview.ini, built-in defaults
- [x] #2 A missing or empty config folder changes nothing: the file in %APPDATA% is still used
- [x] #3 Unit tests cover the new place and the order of all places
- [x] #4 decision-2, doc-1 §3.6 and README.md describe the new lookup order
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [x] #2 All CTest unit tests pass (ctest --output-on-failure)
- [x] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [x] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [x] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Tests for the new candidate and the order; 2. configCandidates adds config\glanceview.ini after the file next to the exe; 3. check with the real program; 4. README, CHANGELOG, doc-1, doc-2, decision-2; 5. finalize.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31: release and debug build without warnings (-Werror), 210 of 210 tests; the changed test failed before the code was changed. The copied program was started in a folder with a Cyrillic name, with an image with a Cyrillic name and a substitute APPDATA folder; the background color on the screen showed which file was used:
- all three files: next to the exe; config and APPDATA: config;
- empty config folder or no config folder: APPDATA; empty file in config: defaults; no files: defaults.
Not verified: a real Scoop installation, that is TASK-28. The startup time was not measured again: the change adds one check whether a file exists.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
GlanceView also looks for glanceview.ini in the folder config next to the program, after the file next to the exe and before APPDATA. An empty or missing folder changes nothing. README, CHANGELOG, doc-1, doc-2 and decision-2 describe the order.
<!-- SECTION:FINAL_SUMMARY:END -->
