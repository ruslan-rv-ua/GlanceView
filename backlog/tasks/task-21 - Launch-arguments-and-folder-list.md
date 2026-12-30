---
id: TASK-21
title: Launch arguments and folder list
status: To Do
assignee: []
created_date: '2026-12-30T23:06:20Z'
labels:
  - files
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-3
  - decision-5
  - decision-7
priority: high
type: feature
ordinal: 2500
workflow_history:
  - at: '2026-12-30T23:06:22Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The viewer needs to know which images surround the opened file, and must react predictably to unusual launches: no arguments, a missing path, an empty folder, an unknown extension. This logic is pure and belongs in glanceview_core. It was split from TASK-2, which mixed five subsystems. The launch cases are listed in doc-1 §3.1.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 A file path and a folder path are accepted, including spaces, Cyrillic names and a stray trailing quote; with several arguments the first path is used
- [ ] #2 The folder scan uses the static extension list of doc-1 §3.1 case-insensitively, skips hidden and system files and does not enumerate WIC codecs
- [ ] #3 Entries are sorted with StrCmpLogicalW and the opened file is found regardless of letter case
- [ ] #4 A file opened explicitly is always in the list at its sorted place, even when hidden or with an unlisted extension
- [ ] #5 Next, previous, first and last work with looping on and off, including lists of 0 and 1 entries
- [ ] #6 Every row of the launch edge case table that concerns arguments or the list has a CTest case
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
