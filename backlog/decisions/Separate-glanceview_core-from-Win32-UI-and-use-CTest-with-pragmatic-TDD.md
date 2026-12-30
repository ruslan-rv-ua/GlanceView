---
updated_date: '2026-12-30T23:03:03Z'
id: decision-3
title: Separate glanceview_core from Win32 UI and use CTest with pragmatic TDD
date: '2026-12-30T19:27:10Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
GlanceView has subtle non-visual logic (zoom anchor math, panning, clamping, INI parsing, natural folder sorting, navigation wrap-around, WIC EXIF decoding) alongside a thin Win32/Direct2D GUI layer. The interaction logic (press, move, wheel, release, lost capture, keys during a hold) is where most bugs are expected, so it must not live in `WndProc`. Heavy test frameworks or COM mocking would slow down MVP delivery.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
Split the codebase into a `glanceview_core` static library (pure logic + WIC decoding, no `HWND` or Direct2D coupling) and a thin GlanceView.exe Win32/Direct2D/DirectWrite shell.

The core also contains the interaction logic as pure modules: `hold_zoom_controller` (state machine: events in, view state out), `wheel_accumulator` (wheel deltas to steps) and `command_map` (virtual key + modifiers to command). The window procedure only translates messages into these calls.

Use CMake CTest with a lightweight zero-dependency C++ test executable (`glanceview_tests`) and TDD (red-green-refactor) for `glanceview_core`:

- Every test case is registered separately (`glanceview_tests --run <name>`).
- CTest always runs with `--no-tests=error`, because by default it reports success when no tests exist.
- WIC tests use small fixture files in `tests/data/`.

Verify the thin UI shell via clean builds, binary dependency smoke checks, and manual testing.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: fast unit test suite, catches zoom/pan/input/INI/navigation bugs early, zero impact on GlanceView.exe size or startup time. Negative: requires keeping UI state decoupled from Win32 handles (which is also good architecture); fixture files must be maintained.
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Full TDD including mocked Win32/Direct2D COM interfaces (high boilerplate, low ROI); no automated tests at all (high regression risk in zoom/pan math and INI/file handling).
<!-- SECTION:ALTERNATIVES:END -->

