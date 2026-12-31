---
id: TASK-7
title: Portable glanceview.ini configuration support
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T19:07:29Z'
updated_date: '2026-12-31T01:04:38Z'
field_updated_at:
  status: '2026-12-31T01:04:38.432Z'
  assignee: '2026-12-31T01:00:47.054Z'
  labels: '2026-12-30T23:06:58.903Z'
  content: '2026-12-31T01:04:38.432Z'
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
modified_files:
  - CHANGELOG.md
  - CMakeLists.txt
  - README.md
  - backlog/docs/GlanceView-Architecture.md
  - src/core/config.cpp
  - src/core/config.h
  - src/ui/main.cpp
  - tests/temporary_file.h
  - tests/test_config.cpp
  - tests/test_wic_loader.cpp
priority: high
type: feature
ordinal: 2000
workflow_history:
  - at: '2026-12-30T19:07:30Z'
    status: To Do
  - at: '2026-12-31T01:00:47Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T01:04:38Z'
    from: In Progress
    status: Done
    checked: {ac: [1, 2, 3, 4, 5, 6, 7], dod: [1, 2, 3, 4, 5]}
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Users need a few settings that survive updates through Scoop persist. GlanceView reads glanceview.ini and never writes it. Keys, types, ranges and defaults are in doc-1 §3.6, the parser rules in decision-2. Keys marked v0.2 are added by their own tasks.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 All v0.1 keys of doc-1 §3.6 are read from [Viewer]; section and key names are case-insensitive
- [x] #2 An invalid or out-of-range value uses the default of that key only and produces a warning; unknown keys produce a warning and are ignored
- [x] #3 UTF-8 with and without BOM, CRLF and LF, comments, blank lines and an empty file are handled
- [x] #4 Numbers use a dot as decimal separator whatever the locale
- [x] #5 The first existing file is used: next to the exe, then %APPDATA%\GlanceView, then built-in defaults; the lookup takes the candidate paths as input
- [x] #6 Fullscreen, BackgroundColor and CursorHideSec take effect in the window from TASK-1
- [x] #7 Every rule above except the last has CTest cases that need no real user folders
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [x] #2 Manually verified portable glanceview.ini loading, built-in defaults, and %APPDATA% fallback
- [x] #3 All CTest unit tests pass (ctest --output-on-failure)
- [x] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [x] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Tests first: tests/test_config.cpp (parser rules, value ranges, candidate paths, lookup with files in the temporary folder). The TemporaryFile helper moves from test_wic_loader.cpp to its own header.
2. src/core/config.h/.cpp: parseConfig (text -> Config + warnings), configCandidates (exe path and AppData folder -> paths), loadConfig (first existing file), describeWarning.
3. src/ui/main.cpp: load the config before the window is created. %APPDATA% comes from the environment variable, so shell32 stays unloaded. Warnings go to OutputDebugString. Fullscreen, BackgroundColor and CursorHideSec go into WindowOptions.
4. Keys marked v0.2 are unknown keys until their own tasks add them: warning, no effect.
5. Verify: release and debug with -Werror, all tests, the real program with a portable file, with defaults and with the %APPDATA% file; size, imports, T_window.
6. Update doc-2, README, CHANGELOG; finalize the task.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (Windows 11 build 26300, MSYS2 UCRT64, i5-14500):
- Clean release and debug builds with -Werror; 136 of 136 tests pass in both, 30 of them new.
- Real GlanceView.exe (release) in a folder with a Cyrillic name: no file -> fullscreen, #101010; only %APPDATA%\GlanceView\glanceview.ini -> its color #204060 and cursor hidden after 0.5 s; both files -> the portable one wins (window at 80% of the work area, #802010); an empty portable file -> defaults, %APPDATA% file not used. The test file and folder in %APPDATA% were removed; nothing existed there before.
- Cursor hidden 2.5 s after the last move by default, 1.0 s with CursorHideSec=1; still visible after 4 s with CursorHideSec=0 and in windowed mode.
- Warnings for a value out of range, a v0.2 key and a Cyrillic key were captured from the debug output with path, line and key.
- T_window median 32.6 ms without a file, 36.0 ms with a file that contains one unknown key (target 50 ms). GlanceView.exe 362496 bytes, 57 KB more than before (std::from_chars for floating point brings most of it by estimate, not measured); limit 500 KB. No new DLL outside the list of doc-3; shell32 is not imported.

Choices where decision-2 is silent (described in doc-2 §3.5): comments are whole lines starting with ; or #; the last line of a repeated key counts; an existing file that cannot be read or is larger than 64 KB means defaults with a warning, without trying the next path.

Not verified: CI, because nothing is pushed.

For TASK-3 and later: main.cpp turns Config into WindowOptions. ZoomFactor, LoopFolder, ShowHud and UpscaleSmallImages are parsed but not used yet; BackgroundColor is already in WindowOptions. The v0.2 tasks add a line to kKeys in config.cpp and change the test config_keys_of_later_versions_are_unknown.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
GlanceView reads glanceview.ini from the folder of the program, otherwise from %APPDATA%\GlanceView, otherwise it uses built-in defaults; it never writes the file. The new core module config parses all v0.1 keys by the rules of decision-2, and wrong values or unknown keys only produce a warning in the debug output. Fullscreen, BackgroundColor and CursorHideSec take effect in the window; the other keys are stored for later tasks. 30 new tests, a manual check of all three sources with the real program, T_window about 33-36 ms, executable 362 KB. README describes the settings, CHANGELOG has an entry, doc-2 has a new section 3.5.
<!-- SECTION:FINAL_SUMMARY:END -->
