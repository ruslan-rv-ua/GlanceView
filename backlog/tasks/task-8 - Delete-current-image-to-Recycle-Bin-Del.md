---
id: TASK-8
title: Delete current image to Recycle Bin (Del)
status: To Do
assignee: []
created_date: '2026-12-30T19:07:30Z'
updated_date: '2026-12-30T23:06:59Z'
field_updated_at:
  content: '2026-12-30T23:06:59.837Z'
  labels: '2026-12-30T23:06:59.837Z'
labels:
  - files
milestone: m-1
dependencies:
  - TASK-5
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
  - decision-7
priority: medium
type: feature
ordinal: 8000
workflow_history:
  - at: '2026-12-30T19:07:31Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Sorting out bad shots is easier when they can be deleted while viewing. Deletion must be recoverable: with the older FOF_ALLOWUNDO flag alone, Windows silently deletes files permanently on volumes without a Recycle Bin (network shares, some USB drives).
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Del moves the current file to the Recycle Bin through IFileOperation with FOFX_RECYCLEONDELETE
- [ ] #2 Where the file cannot be recycled, Windows asks for confirmation (FOF_WANTNUKEWARNING); without it nothing is deleted
- [ ] #3 After deletion the next image is shown, or the previous one if it was the last in the list
- [ ] #4 After the last image of the folder is deleted, the empty state is shown
- [ ] #5 If the file is read-only, locked or access is denied, a clear message is shown and the list stays unchanged
- [ ] #6 Del is ignored during a loupe hold
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #3 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
