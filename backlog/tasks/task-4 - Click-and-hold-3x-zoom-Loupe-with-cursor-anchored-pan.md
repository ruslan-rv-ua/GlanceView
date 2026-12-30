---
id: TASK-4
title: Click-and-hold 3x zoom (Loupe) with cursor-anchored pan
status: To Do
assignee: []
created_date: '2026-12-30T19:07:27Z'
updated_date: '2026-12-30T19:30:49Z'
field_updated_at:
  content: '2026-12-30T19:30:49.809Z'
labels:
  - mvp
  - zoom
  - ux
milestone: m-0
dependencies:
  - TASK-3
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
priority: high
type: feature
ordinal: 5000
workflow_history:
  - at: '2026-12-30T19:07:27Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Implement GlanceView's signature FastStone MaxView interaction: LMB press immediately zooms 3x anchored at cursor; moving the mouse pans proportionally across the full zoomed image in one screen sweep (with optional 1:1 Direct grab-and-drag via PanMode in glanceview.ini); wheel while holding LMB adjusts zoom level; LMB release snaps back to fit-to-screen.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 WM_LBUTTONDOWN immediately zooms to configured ZoomFactor (default 3.0x) anchored under cursor
- [ ] #2 Moving mouse while holding LMB pans smoothly and stays clamped to image bounds
- [ ] #3 Mouse wheel while holding LMB dynamically adjusts zoom multiplier (1.5x to 10.0x)
- [ ] #4 WM_LBUTTONUP (or WM_CAPTURECHANGED) immediately resets to fit-to-screen; next hold restarts at default ZoomFactor
- [ ] #5 Default proportional panning lets one screen sweep reach all edges of the zoomed image (optional Direct 1:1 mode via PanMode)
- [ ] #6 Cursor auto-hides in fullscreen after CursorHideSec inactivity and hides/stays unobtrusive while holding LMB
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
