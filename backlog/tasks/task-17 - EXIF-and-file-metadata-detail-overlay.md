---
id: TASK-17
title: EXIF and file metadata detail overlay
status: To Do
assignee: []
created_date: '2026-12-30T19:11:58Z'
labels:
  - v0.3
  - exif
  - hud
milestone: m-2
dependencies:
  - TASK-6
documentation:
  - doc-1
decisions:
  - decision-1
priority: low
type: feature
ordinal: 17000
workflow_history:
  - at: '2026-12-30T19:11:58Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Read EXIF metadata via WIC (camera model, focal length, ISO, shutter, aperture, date taken) plus file size and color depth, displayed in a clean toggleable overlay card.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Displays file size, modified date, dimensions, and key EXIF fields when present
- [ ] #2 Gracefully omits missing EXIF fields on PNG/screenshots
<!-- AC:END -->
