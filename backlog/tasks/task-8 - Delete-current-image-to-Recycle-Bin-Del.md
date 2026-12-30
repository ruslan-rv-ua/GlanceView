---
id: TASK-8
title: Delete current image to Recycle Bin (Del)
status: To Do
assignee: []
created_date: '2026-12-30T19:07:30Z'
updated_date: '2026-12-30T19:27:20Z'
field_updated_at:
  content: '2026-12-30T19:27:20.633Z'
labels:
  - v0.2
  - files
milestone: m-1
dependencies:
  - TASK-5
documentation:
  - doc-1
decisions:
  - decision-1
  - decision-3
priority: medium
type: feature
ordinal: 8000
workflow_history:
  - at: '2026-12-30T19:07:31Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Allow pressing Delete to send the current image to Windows Recycle Bin and seamlessly advance to the next image (or exit cleanly if the folder becomes empty).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Del sends current file to Windows Recycle Bin (never permanent delete)
- [ ] #2 Updates folder list and displays next/previous image automatically
- [ ] #3 Closes or shows clean empty state if last image in folder is deleted
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 Merged cleanly into develop via git flow
- [ ] #4 All CTest unit tests pass (ctest --output-on-failure)
<!-- DOD:END -->
