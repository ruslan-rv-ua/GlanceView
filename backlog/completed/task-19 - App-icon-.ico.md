---
id: TASK-19
title: App icon (.ico)
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T19:30:50Z'
updated_date: '2026-12-31T05:06:09Z'
field_updated_at:
  status: '2026-12-31T05:06:09.796Z'
  assignee: '2026-12-31T05:00:48.926Z'
  labels: '2026-12-30T23:06:51.398Z'
  content: '2026-12-31T05:06:09.796Z'
labels:
  - branding
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
modified_files:
  - CMakeLists.txt
  - CHANGELOG.md
  - scripts/make-icon.py
  - src/resources/glanceview.rc
  - src/resources/glanceview.ico
  - src/resources/glanceview.svg
  - src/resources/glanceview_small.svg
  - src/ui/app_window.cpp
  - src/ui/app_window.h
  - backlog/docs/GlanceView-Architecture.md
  - backlog/docs/GlanceView-Build-Guide.md
priority: medium
type: chore
ordinal: 7650
workflow_history:
  - at: '2026-12-30T19:30:51Z'
    status: To Do
  - at: '2026-12-31T05:00:48Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T05:06:09Z'
    from: In Progress
    status: Done
    checked: {ac: [1, 2, 3], dod: [1, 2, 3, 4]}
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Without an icon GlanceView is hard to recognize in Explorer, Total Commander and the taskbar. The manifest and version info are already in glanceview.rc from TASK-1, and CI is TASK-23.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 GlanceView.exe contains an icon with sizes from 16 to 256 px, made from a vector source kept in the repository
- [x] #2 The icon is recognizable at 16 px on light and dark backgrounds
- [x] #3 Explorer, the taskbar and Alt+Tab show the icon
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [x] #2 All CTest unit tests pass (ctest --output-on-failure)
- [x] #3 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [x] #4 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Draw two vector sources (detailed and simplified for 16-32 px) from the variant chosen by the user.
2. scripts/make-icon.py renders them with ImageMagick and writes src/resources/glanceview.ico.
3. Add the icon to glanceview.rc, CMake dependency, window class; per-window icons in the size for the monitor DPI, renewed on a DPI change.
4. Verify: resource sizes, Explorer, taskbar, Alt+Tab, title bar, tests, check-executable, startup time compared with develop.
5. Update doc-2, README, CHANGELOG.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Moved from v0.2 to v0.1 on 2026-12-31 by the user's decision: Scoop creates a Start menu shortcut (TASK-28), which should have its own icon.

Design: four ideas were shown at 256/48/32/16 px on light and dark backgrounds; on 2026-12-31 the user chose the photo at sunset with a round enlarged part.

Two vector sources: glanceview.svg (40 px and up) and glanceview_small.svg (16-32 px, fewer details, aligned to the 16 px grid). scripts/make-icon.py writes glanceview.ico (43834 bytes): 16, 20, 24, 32, 40, 48 px as bitmaps, 64 and 256 px as PNG.
The window class has the icon as a fallback. The window itself gets both icons by WM_SETICON in the sizes for its DPI: the DPI of a monitor is not known before the window exists without shcore.dll, which is not on the allowed list.
Measured on 2026-12-31, 3 alternating series of 15 launches each, 12 MP JPEG: before 32.4-35.5 / 77.7-81.9 ms (T_window / T_image, medians), with the icon 33.9-34.2 / 78.4-79.7 ms.
Not tested: display scaling other than 100% and a change of the DPI at run time (the machine has one monitor at 96 DPI).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
GlanceView.exe has its own icon: a photo at sunset with a round enlarged part, chosen by the user from four ideas.

Evidence: the executable contains 16, 20, 24, 32, 40, 48, 64 and 256 px; all sizes were viewed on light and dark backgrounds; screenshots of the running program show the icon in Explorer (list and large icons), the taskbar, Alt+Tab and the title bar. Release and debug builds with warnings as errors pass, 210 of 210 tests pass in both, check-executable.ps1 passes with 424448 bytes. Changing the .ico rebuilds the resources. The startup time has not changed noticeably. README needs no change; CHANGELOG mentions the icon.

Not tested: display scaling other than 100%.
<!-- SECTION:FINAL_SUMMARY:END -->
