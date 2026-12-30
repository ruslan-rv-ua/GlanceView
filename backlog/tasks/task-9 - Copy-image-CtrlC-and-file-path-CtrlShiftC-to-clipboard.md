---
id: TASK-9
title: Copy image (Ctrl+C) and file path (Ctrl+Shift+C) to clipboard
status: To Do
assignee: []
created_date: '2026-12-30T19:07:31Z'
updated_date: '2026-12-30T23:07:00Z'
field_updated_at:
  content: '2026-12-30T23:07:00.751Z'
  labels: '2026-12-30T23:07:00.751Z'
labels:
  - clipboard
milestone: m-1
dependencies:
  - TASK-3
  - TASK-5
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-6
priority: medium
type: feature
ordinal: 9000
workflow_history:
  - at: '2026-12-30T19:07:32Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Users paste photos into chats and editors and paths into other programs. The program keeps pixels only on the GPU (decision-6) and in premultiplied form, so copying needs a new decode and a conversion; otherwise semi-transparent edges turn dark.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Ctrl+C puts the image at original resolution on the clipboard as CF_DIBV5 and in the registered PNG format; it pastes correctly into Paint, Telegram and a browser
- [ ] #2 Transparency is converted from premultiplied to straight alpha; covered by CTest
- [ ] #3 The image is decoded again on the worker, and the window stays responsive meanwhile
- [ ] #4 Ctrl+Shift+C copies the full Unicode path as CF_UNICODETEXT
- [ ] #5 Both shortcuts work in the Ukrainian layout; when no image is shown, they do nothing
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
