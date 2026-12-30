---
id: TASK-15
title: Open in Explorer (F3) and live folder file watcher
status: To Do
assignee: []
created_date: '2026-12-30T19:11:56Z'
labels:
  - v0.2
  - files
milestone: m-1
dependencies:
  - TASK-5
documentation:
  - doc-1
priority: low
type: enhancement
ordinal: 14000
workflow_history:
  - at: '2026-12-30T19:11:57Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Allow revealing the current file in Windows Explorer (F3) and monitor the open directory via ReadDirectoryChangesW so externally added/deleted files update the navigation list smoothly.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 F3 opens Windows Explorer with the current image selected
- [ ] #2 Externally added or deleted images in the current folder refresh the list without disrupting current view
<!-- AC:END -->
