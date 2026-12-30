---
id: TASK-2
title: WIC image decoder, EXIF orientation, and folder scanner
status: To Do
assignee: []
created_date: '2026-12-30T19:07:25Z'
updated_date: '2026-12-30T19:18:31Z'
field_updated_at:
  content: '2026-12-30T19:18:31.030Z'
labels:
  - mvp
  - wic
  - files
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-1
decisions:
  - decision-1
priority: high
type: feature
ordinal: 3000
workflow_history:
  - at: '2026-12-30T19:07:26Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Parse CLI file or folder path (full Unicode/Cyrillic support), enumerate supported WIC image extensions in the folder with Windows natural sorting (StrCmpLogicalW), and decode images to 32bppPBGRA with automatic EXIF orientation.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Accepts both a single image path and a folder path from CLI (including spaces and Cyrillic)
- [ ] #2 Enumerates system-supported WIC image formats sorted naturally via StrCmpLogicalW
- [ ] #3 Automatically corrects EXIF orientation (rotations and flips)
- [ ] #4 Handles corrupt or unreadable files gracefully without crashing
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
<!-- DOD:END -->
