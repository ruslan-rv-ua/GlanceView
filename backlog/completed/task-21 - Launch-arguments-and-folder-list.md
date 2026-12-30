---
id: TASK-21
title: Launch arguments and folder list
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T23:06:20Z'
updated_date: '2026-12-30T23:42:31Z'
field_updated_at:
  status: '2026-12-30T23:42:31.243Z'
  assignee: '2026-12-30T23:38:30.528Z'
  content: '2026-12-30T23:42:31.243Z'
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
modified_files:
  - CMakeLists.txt
  - src/core/folder_list.h
  - src/core/folder_list.cpp
  - src/core/launch_args.h
  - src/core/launch_args.cpp
  - src/core/wic_loader.cpp
  - tests/test_folder_list.cpp
  - tests/test_launch_args.cpp
  - backlog/docs/GlanceView-Architecture.md
priority: high
type: feature
ordinal: 2500
workflow_history:
  - at: '2026-12-30T23:06:22Z'
    status: To Do
  - at: '2026-12-30T23:38:30Z'
    from: To Do
    status: In Progress
  - at: '2026-12-30T23:42:31Z'
    from: In Progress
    status: Done
    checked: {ac: [1, 2, 3, 4, 5, 6], dod: [1, 2, 3, 4, 5]}
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The viewer needs to know which images surround the opened file, and must react predictably to unusual launches: no arguments, a missing path, an empty folder, an unknown extension. This logic is pure and belongs in glanceview_core. It was split from TASK-2, which mixed five subsystems. The launch cases are listed in doc-1 §3.1.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A file path and a folder path are accepted, including spaces, Cyrillic names and a stray trailing quote; with several arguments the first path is used
- [x] #2 The folder scan uses the static extension list of doc-1 §3.1 case-insensitively, skips hidden and system files and does not enumerate WIC codecs
- [x] #3 Entries are sorted with StrCmpLogicalW and the opened file is found regardless of letter case
- [x] #4 A file opened explicitly is always in the list at its sorted place, even when hidden or with an unlisted extension
- [x] #5 Next, previous, first and last work with looping on and off, including lists of 0 and 1 entries
- [x] #6 Every row of the launch edge case table that concerns arguments or the list has a CTest case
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
1. launch_args: add the target path. The first argument that is not --trace-startup wins; everything from a stray quote on is cut off; "C:\" arrives as C:" and becomes C:\ again.
2. folder_list, pure part: FolderList(folder, names, opened) sorts with StrCmpLogicalW, puts the opened file at its place and navigates (first, last, next, previous with loop flag).
3. folder_list, disk part (for the worker of TASK-22): isFolder, listTarget (file or folder), listOpenedFile (one entry until the scan is ready). Errors reuse DecodeError, ErrorKind and classifyError from wic_loader.
4. Tests first: test_launch_args.cpp and test_folder_list.cpp with a CTest case for every edge case row about arguments or the list.
5. Release and debug build without warnings, all tests, check on a real folder with a throwaway tool outside the repository.
6. Update doc-2, finalize the task.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (Windows 11 build 26300, MSYS2 UCRT64 GCC):
- Release and debug build without warnings (with -Werror); 77 of 77 tests pass in both, 36 of them new.
- Throwaway tool outside the repository, started with raw command lines on a folder with a Cyrillic name, spaces and real pictures: folder with a trailing backslash inside quotes, the same with a second argument, two files, other letter case, unlisted extension, missing file, missing folder, C:\, missing drive, unknown network share.
- Listing takes about 0.35 ms for 15 images and 11 ms for 10000 files on the local SSD.
- GlanceView.exe with an image path and --trace-startup still writes the trace; the size is 268800 bytes.

Behaviour to know:
- The program parses the target but does not use it yet; TASK-22 calls listOpenedFile, isFolder and listTarget.
- After a stray quote everything is cut off: "C:\a\" "C:\b.jpg" reaches the program as one argument. The same swallows --trace-startup, so put that option first.
- Any argument except --trace-startup counts as a path, also an unknown option.
- A missing path with an existing parent stays in the list as an entry, so the index and navigation work; a missing folder is treated the same way.
- Errors reuse DecodeError and classifyError of wic_loader; "a file used as a folder" and "name too long" now count as NotFound.
- An opened short 8.3 name is replaced by the long one, so the file is not listed twice.
- std::stable_sort is used on purpose: std::sort may leave the array if StrCmpLogicalW is inconsistent.
- Long paths: tested above MAX_PATH with the \\?\ prefix, which does not depend on Windows settings; without it the test accepts the image or NotFound.
- README and CHANGELOG are unchanged: users cannot notice anything yet.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
glanceview_core now reads the target path from the command line and builds the list of images around it: static extension list, hidden and system files skipped, order of StrCmpLogicalW, the opened file always at its sorted place, first/last/next/previous with and without looping. Scan errors are typed. 36 new tests cover every launch edge case about arguments or the list. The program does not use the list yet; that comes with TASK-22 and TASK-3.
<!-- SECTION:FINAL_SUMMARY:END -->
