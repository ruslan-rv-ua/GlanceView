---
id: TASK-30
title: Remember the I and F11 choices in glanceview.ini
status: Done
assignee:
  - '@claude'
created_date: '2026-12-31T05:58:30Z'
updated_date: '2026-12-31T06:38:57Z'
field_updated_at:
  status: '2026-12-31T06:38:57.376Z'
  assignee: '2026-12-31T06:25:59.153Z'
  content: '2026-12-31T06:38:57.376Z'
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
  - decision-5
modified_files:
  - AGENTS.md
  - CHANGELOG.md
  - CMakeLists.txt
  - README.md
  - backlog/decisions/Decode-on-one-background-worker-with-generation-numbers.md
  - backlog/decisions/Use-portable-Win32-INI-configuration-glanceview.ini.md
  - backlog/docs/GlanceView-Architecture.md
  - backlog/docs/GlanceView-PRD.md
  - src/core/config.cpp
  - src/core/config.h
  - src/core/config_saver.cpp
  - src/core/config_saver.h
  - src/ui/app_window.cpp
  - src/ui/app_window.h
  - src/ui/main.cpp
  - tests/temporary_folder.h
  - tests/test_config.cpp
  - tests/test_config_saver.cpp
  - tests/test_folder_list.cpp
priority: high
type: feature
ordinal: 1000
workflow_history:
  - at: '2026-12-31T05:58:31Z'
    status: To Do
  - at: '2026-12-31T06:25:59Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T06:38:57Z'
    from: In Progress
    status: Done
    checked: {ac: [1, 2, 3, 4, 5, 6, 7, 8], dod: [1, 2, 3, 4, 5]}
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A user who hides the details in the corner (I) or prefers a window (F11) has to do it again at every start, or has to know about glanceview.ini and edit it by hand. The program should remember these two choices by itself.

Agreed with the user on 2026-12-31: the choice is written into glanceview.ini itself, not into a separate file, and at once, not when the program closes. This changes decision-2 and doc-1 §3.6, which say that GlanceView never writes the file. Other settings are not remembered here: window size and position are in DRAFT-6, settings in the menu in DRAFT-7.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Pressing I saves ShowHud and pressing F11 or Alt+Enter saves Fullscreen at once; the next start uses the saved values
- [x] #2 The file that was read at the start is changed; only the value concerned changes or is added, while comments, other keys, unknown lines, BOM and line endings stay as they were
- [x] #3 Without a settings file one is created with only the changed key: in the folder config next to the program if that folder exists, otherwise in %APPDATA%\GlanceView
- [x] #4 If the file cannot be written, viewing continues without an error message and the existing file stays intact
- [x] #5 With several open windows the last key press wins, and a change of the other key made in another window is not lost
- [x] #6 Saving does not delay the reaction to the key or the start of the program
- [x] #7 CTest covers the change of the file text and the choice of the place for a new file
- [x] #8 decision-2, doc-1, doc-2 and README describe that GlanceView writes these two keys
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
Approved by the user on 2026-12-31.

1. Text change (`src/core/config.*`, tests first in `tests/test_config.cpp`)
   - `changeConfigText(text, key, value)` replaces only the value of the last line with that key in `[Viewer]`. A missing key is added after the last key line of the section, or after its header; a missing section is added at the end of the file. BOM, line endings, comments and unknown lines stay byte for byte.
   - Parser and change share one line scanner, so they cannot disagree about sections and keys.
   - UTF-16 text (BOM or zero bytes) is not changed.
2. Which file (`src/core/config.*`)
   - The file read at the start; if there was none or it is gone, the lookup is repeated, because another window may have created one.
   - `newConfigPath(exePath, appDataFolder)`: folder `config` next to the program if it exists, otherwise `%APPDATA%\GlanceView`.
3. Safe write (`saveConfig` in `src/core/config.*`)
   - Under a named mutex shared by all windows: read the file again, change the text, write a temporary file next to it, flush, replace with `MoveFileExW`. A symbolic link is followed to its target.
   - Replacing fails while another process reads the file (checked), so there are a few short retries. Read-only files and files above 64 KB are left alone.
4. Background thread (new `src/core/config_saver.*`, `tests/test_config_saver.cpp`, `CMakeLists.txt`)
   - `ConfigSaver::save` returns at once; a short-lived thread writes the newest value of every key. The decode worker is not used, because it may be busy for seconds. The end of the program waits for a running save, at most 2 seconds, after the window has closed.
5. UI (`src/ui/app_window.*`, `src/ui/main.cpp`): save after the toggle has been drawn; nothing is added to the start.
6. Documents: decision-2, decision-5, doc-1, doc-2, AGENTS.md, README, CHANGELOG.
7. Checks: Release build with warnings as errors, CTest, imports and size, startup before and after, manual test with real images, Cyrillic paths, two windows and Esc right after I.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Checked on 2026-12-31 with the Release build (i5-14500, Windows 11), a separate %APPDATA% and image paths in Cyrillic:

- `I` without a settings file: the file was complete 8 ms after the key. The next start had no corner. `F11` and `Alt+Enter` (real key presses): the next start used the saved mode.
- `Esc` in the same moment as `I`, 20 times: nothing lost, the process ended after 87 ms at most.
- Two windows, `I` in one and `F11` in the other, without a file at first: both keys were in the file; the last press of `I` won.
- `config` as a junction, as Scoop makes it: the file went into the persisted folder, and the junction stayed.
- Read-only file: no message, the file unchanged, no file elsewhere.
- File with BOM, mixed line endings, Cyrillic comments and unknown lines: exactly one byte changed.
- `I` and `F11` during a loupe hold are saved too.
- Handling of `I`: median 0.77 ms before, 0.89 ms after (60 presses each).
- Startup, 3 x 20 launches of each version in turn: T_window 32.5 / 32.7 / 33.2 ms before, 31.8 / 30.9 / 31.5 ms after; T_image 102.9 / 102.7 / 103.2 ms before, 101.5 / 100.7 / 101.1 ms after.
- Size 435712 bytes of 512000 (before: 424448).

Not checked here: `config_save_follows_a_symbolic_link` skips itself, because this account may not create symbolic links.

Also checked with real photos (3840x2400) under a Cyrillic path: moving to the next one, I, F11 and the next start.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
GlanceView remembers the corner (`I`) and fullscreen or window (`F11`, `Alt+Enter`) for the next start.

- `config`: `changeConfigText` replaces or adds one key and leaves every other byte alone; `newConfigPath` chooses the place of a new file; `saveConfig` reads the file again under a named mutex and replaces it in one step.
- `config_saver`: a short-lived thread writes the changes. The end of the program waits for it after the window has closed, at most 2 seconds.
- `app_window` saves after the change is on the screen; the start of the program does nothing new.
- decision-2, decision-5, doc-1, doc-2, AGENTS.md, README and CHANGELOG are updated.

Evidence: clean Release build with warnings as errors, 241 CTest tests in Release and Debug (31 new), manual checks and measurements in the notes.

Limits: text after a value on the same line is replaced together with it. Where the file cannot be written, the choice is silently not remembered. The test for symbolic links has not run locally yet.
<!-- SECTION:FINAL_SUMMARY:END -->
