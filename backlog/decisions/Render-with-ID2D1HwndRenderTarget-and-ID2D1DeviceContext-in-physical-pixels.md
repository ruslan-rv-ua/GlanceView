---
id: decision-4
title: Render with ID2D1HwndRenderTarget and ID2D1DeviceContext in physical pixels
date: '2026-12-30T23:03:04Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
`ID2D1RenderTarget::DrawBitmap` offers only nearest-neighbour and linear interpolation. Linear reduction of a 6000 px photo to a 1920 px screen produces visible aliasing and moire. The choice of render target also affects startup time, resize and DPI handling.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
- Render with `ID2D1HwndRenderTarget` and obtain `ID2D1DeviceContext` from it with `QueryInterface`.
- Draw with `D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC` when the scale is below 100% and with `D2D1_INTERPOLATION_MODE_LINEAR` at 100% and above.
- Fix the render target DPI at 96, so that one Direct2D unit is one physical pixel. All geometry in the program is in physical pixels; only text sizes are scaled by the monitor DPI.
- Show the window with `BackgroundColor` before Direct2D is initialized.
- On `D2DERR_RECREATE_TARGET` drop all device resources, recreate them and decode the current image again.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: little code, fast first window, high-quality reduction, no DIP/pixel ambiguity. Negative: less control over presentation than a swap chain. If measurements show stutter or a missing capability, this decision is superseded by a swap chain based one.
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
`ID2D1DeviceContext` on a Direct3D 11 device with a flip-model swap chain: more control, but more code and explicit device creation during startup. Prescaled WIC Fant copy for the fit view: works everywhere, but must be recomputed on every resize.
<!-- SECTION:ALTERNATIVES:END -->

