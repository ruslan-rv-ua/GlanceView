---
id: TASK-9
title: Copy image (Ctrl+C) and file path (Ctrl+Shift+C) to clipboard
status: To Do
assignee: []
created_date: '2026-12-30T19:07:31Z'
labels:
  - v0.2
  - clipboard
milestone: m-1
dependencies:
  - TASK-2
documentation:
  - doc-1
priority: medium
type: feature
ordinal: 9000
workflow_history:
  - at: '2026-12-30T19:07:32Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Support copying the currently displayed image bitmap (CF_DIB/CF_DIBV5) with Ctrl+C and full Unicode file path (CF_UNICODETEXT) with Ctrl+Shift+C.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Ctrl+C copies current image to clipboard and pastes cleanly into Paint/Telegram/browsers
- [ ] #2 Ctrl+Shift+C copies full Unicode path of current file to clipboard
<!-- AC:END -->
