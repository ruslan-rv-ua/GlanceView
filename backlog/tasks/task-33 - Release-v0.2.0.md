---
id: TASK-33
title: Release v0.2.0
status: To Do
assignee: []
created_date: '2026-12-31T06:14:50Z'
labels:
  - release
  - scoop
milestone: m-1
dependencies:
  - TASK-11
documentation:
  - doc-3
priority: medium
type: chore
ordinal: 12000
workflow_history:
  - at: '2026-12-31T06:14:52Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Bring v0.2 to the users through the GitHub release and Scoop. The steps are in doc-3 section 6; TASK-28 has the experience of v0.1.0. It is also the first real update of an installed version from the bucket, which could only be simulated for v0.1.0. Pushing and publishing need the user's consent.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 All other tasks of v0.2 are Done or moved out of the milestone
- [ ] #2 v0.2.0 is released with git flow and tag v0.2.0; the GitHub release contains the portable zip and its SHA-256
- [ ] #3 CHANGELOG.md has a dated section for 0.2.0
- [ ] #4 The manifest in the user's Scoop bucket points to 0.2.0
- [ ] #5 scoop update replaces an installed 0.1.0 with 0.2.0 and keeps the settings in config
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release and debug builds have no warnings, all tests and the CI of the tag pass
- [ ] #2 Existing settings and other apps of the user were not touched by the tests
<!-- DOD:END -->
