---
id: TASK-20
title: ICC color profile management via native WIC
status: To Do
assignee: []
created_date: '2026-12-30T19:30:58Z'
labels:
  - v0.3
  - wic
  - color
milestone: m-2
dependencies:
  - TASK-2
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
priority: low
type: enhancement
ordinal: 19000
workflow_history:
  - at: '2026-12-30T19:30:59Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Apply embedded image ICC color profiles (e.g. Display-P3, AdobeRGB) to sRGB/monitor profile using native WIC IWICColorTransform so wide-gamut photos display accurate colors without external libraries.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Embedded ICC profiles are converted via IWICColorTransform to sRGB/display profile when present
- [ ] #2 Images without embedded ICC profiles decode with zero overhead
- [ ] #3 Unit tests verify ICC detection and fallback behavior
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Merged cleanly into develop via git flow
<!-- DOD:END -->
