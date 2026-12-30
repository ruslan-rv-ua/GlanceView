---
id: TASK-20
title: ICC color profile management via native WIC
status: To Do
assignee: []
created_date: '2026-12-30T19:30:58Z'
updated_date: '2026-12-30T23:07:10Z'
field_updated_at:
  content: '2026-12-30T23:07:10.972Z'
  labels: '2026-12-30T23:07:10.972Z'
labels:
  - wic
  - color
milestone: m-2
dependencies:
  - TASK-2
  - TASK-3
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
- [ ] #1 An embedded profile is converted with IWICColorTransform to the profile of the monitor showing the window, or to sRGB if the monitor has none
- [ ] #2 Moving the window to a monitor with another profile updates the colors
- [ ] #3 Images without an embedded profile are treated as sRGB; when source and target are both sRGB, no conversion runs
- [ ] #4 A broken or unsupported profile does not prevent the image from being shown
- [ ] #5 tests/data contains Display P3 and AdobeRGB fixtures; CTest checks detection, conversion of known colors to sRGB and the fallback
- [ ] #6 The color limitation is removed from the known limitations in doc-1 and README
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
