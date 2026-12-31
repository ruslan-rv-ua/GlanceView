---
updated_date: '2026-12-31T04:54:03Z'
title: Use portable INI configuration with our own UTF-8 parser (glanceview.ini)
id: decision-2
date: '2026-12-30T19:07:00Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
GlanceView needs simple, human-editable settings compatible with Scoop persist, without a JSON/TOML dependency. `GetPrivateProfileString` does not read UTF-8 and can only be tested through real files. GlanceView never writes its configuration.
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
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: zero parser dependencies, unit tests without files, predictable behaviour under any locale, native Scoop persist compatibility. Negative: we own a small parser; flat section/key structure only (sufficient for the minimal scope).
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Win32 INI API: no UTF-8 support, hard to test. JSON or TOML next to the exe: adds a parser dependency without real benefit for fewer than 15 flat settings. Hardcoded defaults with no config file.
<!-- SECTION:ALTERNATIVES:END -->

