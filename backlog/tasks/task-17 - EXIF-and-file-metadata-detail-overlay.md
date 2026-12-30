---
id: TASK-17
title: EXIF and file metadata detail overlay
status: To Do
assignee: []
created_date: '2026-12-30T19:11:58Z'
updated_date: '2026-12-30T23:07:08Z'
field_updated_at:
  content: '2026-12-30T23:07:08.196Z'
  labels: '2026-12-30T23:07:08.196Z'
labels:
  - exif
  - hud
milestone: m-2
dependencies:
  - TASK-6
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
priority: low
type: feature
ordinal: 17000
workflow_history:
  - at: '2026-12-30T19:11:58Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Read EXIF metadata via WIC (camera model, focal length, ISO, shutter, aperture, date taken) plus file size and color depth, displayed in a clean overlay card toggled with Tab (keeping I for minimal HUD).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Displays file size, modified date, dimensions, and key EXIF fields when present
- [ ] #2 Gracefully omits missing EXIF fields on PNG/screenshots
- [ ] #3 Tab toggles the EXIF detail overlay cleanly without interfering with I minimal HUD
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
