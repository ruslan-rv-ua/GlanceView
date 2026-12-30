---
id: decision-2
title: Use portable Win32 INI configuration (glanceview.ini)
date: '2026-12-30T19:07:00Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
GlanceView needs simple, human-editable settings (zoom factor, loop, HUD visibility, background color) compatible with Scoop persist without bloating the binary with JSON/TOML parser dependencies.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
Store configuration in a portable glanceview.ini next to GlanceView.exe, read via Win32 INI APIs (or minimal UTF-8 INI reader), with fallback to %APPDATA%\GlanceView\glanceview.ini when the app directory is read-only. Built-in defaults apply when no file exists.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: zero parser dependencies, trivial manual editing, native Scoop persist compatibility. Negative: flat section/key structure only (sufficient for GlanceView's minimal scope).
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
JSON or TOML file next to exe (adds parser dependency without real benefit for <15 flat settings); hardcoded defaults with no config file.
<!-- SECTION:ALTERNATIVES:END -->

