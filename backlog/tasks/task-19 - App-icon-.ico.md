---
id: TASK-19
title: App icon (.ico)
status: To Do
assignee: []
created_date: '2026-12-30T19:30:50Z'
updated_date: '2026-12-31T04:34:15Z'
field_updated_at:
  labels: '2026-12-30T23:06:51.398Z'
  content: '2026-12-31T04:34:15.141Z'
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
priority: medium
type: chore
ordinal: 7650
workflow_history:
  - at: '2026-12-30T19:30:51Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Without an icon GlanceView is hard to recognize in Explorer, Total Commander and the taskbar. The manifest and version info are already in glanceview.rc from TASK-1, and CI is TASK-23.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 GlanceView.exe contains an icon with sizes from 16 to 256 px, made from a vector source kept in the repository
- [ ] #2 The icon is recognizable at 16 px on light and dark backgrounds
- [ ] #3 Explorer, the taskbar and Alt+Tab show the icon
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #4 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Moved from v0.2 to v0.1 on 2026-12-31 by the user's decision: Scoop creates a Start menu shortcut (TASK-28), which should have its own icon.
<!-- SECTION:NOTES:END -->
