---
updated_date: '2026-12-31T06:37:12Z'
title: Use portable INI configuration with our own UTF-8 parser (glanceview.ini)
id: decision-2
date: '2026-12-30T19:07:00Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
GlanceView needs simple, human-editable settings compatible with Scoop persist, without a JSON/TOML dependency. `GetPrivateProfileString` does not read UTF-8 and can only be tested through real files. In v0.1 GlanceView never wrote its configuration. A user who prefers a window or no details in the corner then had to press the key at every start or edit the file, so since v0.2 the program remembers these two choices (agreed on 2026-12-31).
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
Store configuration in a portable `glanceview.ini`, encoded in UTF-8 (with or without BOM), and read it with our own small parser in `glanceview_core`. The Win32 INI functions are not used.

- Interface: a pure function `parse(std::string_view) -> Config + warnings`. File reading and path lookup are separate, and the candidate paths are passed in, so both are testable.
- Lookup order, first existing file wins: `<exe folder>\glanceview.ini`, then `<exe folder>\config\glanceview.ini`, then `%APPDATA%\GlanceView\glanceview.ini`, then built-in defaults. Files are not merged. Write access to the folder is never checked.
- The `config` folder was added on 2026-12-31 for Scoop, which persists it as a whole. A single persisted file is a hard link: editors that save by replacing the file break it, and the empty file that Scoop creates would hide the one in `%APPDATA%`.
- An empty file means defaults.
- Section and key names are case-insensitive. Unknown keys produce a warning and are ignored.
- An invalid or out-of-range value produces a warning and falls back to the default of that key only. The key table is in doc-1 §3.6.
- Numbers are parsed with `std::from_chars`, so the decimal separator is always a dot whatever the locale.
- Warnings go to `OutputDebugString`; they never block startup.
- GlanceView writes only the keys `ShowHud` and `Fullscreen`, into this same file and at once when their keys are pressed, not when the program closes. Only the value changes; comments, other keys, unknown lines, BOM and line endings stay byte for byte.
- It changes the file that was read at the start. If no file exists, it creates one with only the changed key: in the `config` folder next to the program if that folder exists, otherwise in `%APPDATA%\GlanceView`. It never creates a file right next to the program, because Scoop would not keep it.
- The file is replaced as a whole by a finished temporary file, so a failure leaves the old one intact. Several windows take turns with a named mutex and read the file again before each change.
- A failed save is not reported to the user. There is no second place to write to, so it stays clear which file counts.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: zero parser dependencies, unit tests without files, predictable behaviour under any locale, native Scoop persist compatibility. The remembered choices are visible in the same file that the user edits, and a read-only file keeps its values. Negative: we own a small parser and the code that changes the text; replacing the file separates a hard link from its other names; where the file cannot be written, the choices are silently not remembered; flat section/key structure only (sufficient for the minimal scope).
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Win32 INI API: no UTF-8 support, hard to test. JSON or TOML next to the exe: adds a parser dependency without real benefit for fewer than 15 flat settings. Hardcoded defaults with no config file. A separate file for the remembered choices: the user's file stays untouched, but two files can contradict each other, and it is hard to see which one counts. Saving when the program closes: fewer writes, but the last window to close would win instead of the last key press.
<!-- SECTION:ALTERNATIVES:END -->

