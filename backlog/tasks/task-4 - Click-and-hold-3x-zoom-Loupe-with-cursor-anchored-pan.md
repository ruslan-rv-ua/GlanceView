---
id: TASK-4
title: Click-and-hold 3x zoom (Loupe) with cursor-anchored pan
status: To Do
assignee: []
created_date: '2026-12-30T19:07:27Z'
updated_date: '2026-12-30T19:18:32Z'
field_updated_at:
  content: '2026-12-30T19:18:32.289Z'
labels:
  - mvp
  - zoom
  - ux
milestone: m-0
dependencies:
  - TASK-3
documentation:
  - doc-1
decisions:
  - decision-1
priority: high
type: feature
ordinal: 5000
workflow_history:
  - at: '2026-12-30T19:07:27Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Implement GlanceView's signature FastStone-style interaction: LMB press immediately zooms 3x anchored at cursor, mouse move pans smoothly within image bounds, wheel while holding LMB adjusts zoom level, LMB release snaps back to fit-to-screen.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 WM_LBUTTONDOWN immediately zooms to configured ZoomFactor (default 3.0x) anchored under cursor
- [ ] #2 Moving mouse while holding LMB pans smoothly and stays clamped to image bounds
- [ ] #3 Mouse wheel while holding LMB dynamically adjusts zoom multiplier (1.5x to 10.0x)
- [ ] #4 WM_LBUTTONUP (or WM_CAPTURECHANGED) immediately resets to fit-to-screen; next hold restarts at default ZoomFactor
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
<!-- DOD:END -->
