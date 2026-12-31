---
id: TASK-11
title: User documentation for v0.2
status: To Do
assignee: []
created_date: '2026-12-30T19:07:33Z'
updated_date: '2026-12-31T01:42:51Z'
field_updated_at:
  labels: '2026-12-31T01:42:46.139Z'
  content: '2026-12-31T01:42:51.944Z'
labels:
  - docs
milestone: m-1
dependencies:
  - TASK-7
  - TASK-8
  - TASK-9
  - TASK-12
  - TASK-13
  - TASK-14
  - TASK-15
  - TASK-6
  - TASK-10
  - TASK-19
  - TASK-23
  - TASK-24
  - TASK-25
  - TASK-26
  - TASK-27
  - TASK-28
documentation:
  - doc-1
  - doc-3
decisions:
  - decision-2
priority: low
type: chore
ordinal: 15000
workflow_history:
  - at: '2026-12-30T19:07:33Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Finalize the user documentation for v0.2: README.md (features, hotkeys, glanceview.ini reference, Total Commander setup, known limitations) and CHANGELOG.md. The Scoop manifest and the installation section of the README moved to TASK-28 on 2026-12-31, because Scoop is wanted already in v0.1.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 README.md clearly documents controls, configuration with the key table, Total Commander setup, known limitations and build steps
- [ ] #2 README.md matches the behaviour of the released version
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #2 README.md reviewed against the running program
<!-- DOD:END -->
