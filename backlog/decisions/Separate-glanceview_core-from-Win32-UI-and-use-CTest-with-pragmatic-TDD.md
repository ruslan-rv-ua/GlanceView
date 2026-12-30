---
id: decision-3
title: Separate glanceview_core from Win32 UI and use CTest with pragmatic TDD
date: '2026-12-30T19:27:10Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
GlanceView has subtle non-visual logic (zoom anchor math, proportional panning, clamping, INI parsing, natural folder sorting, navigation wrap-around, WIC EXIF decoding) alongside a thin Win32/Direct2D GUI layer. Heavy test frameworks or COM mocking would slow down MVP delivery and add unnecessary complexity.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
Split the codebase into a glanceview_core static library (pure logic + WIC decoding, no HWND/Direct2D coupling) and a thin GlanceView.exe Win32/Direct2D/DirectWrite shell. Use CMake CTest with a lightweight zero-dependency C++ test executable (glanceview_tests) and follow TDD (red-green-refactor) for glanceview_core logic. Verify the thin Win32/Direct2D UI shell via clean builds, binary dependency smoke checks, and manual testing.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: sub-second unit test suite via ctest, catches zoom/pan/INI/navigation bugs early, zero impact on GlanceView.exe size or startup time. Negative: requires keeping UI state decoupled from Win32 handles (which is also good architecture).
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Full TDD including mocked Win32/Direct2D COM interfaces (high boilerplate, low ROI); no automated tests at all (high regression risk in zoom/pan math and INI/file handling).
<!-- SECTION:ALTERNATIVES:END -->

