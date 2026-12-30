---
id: TASK-11
title: README and Scoop packaging
status: To Do
assignee: []
created_date: '2026-12-30T19:07:33Z'
updated_date: '2026-12-30T23:07:02Z'
field_updated_at:
  content: '2026-12-30T23:07:02.632Z'
  labels: '2026-12-30T23:07:02.632Z'
labels:
  - docs
  - scoop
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
Finalize user-facing README.md (features, hotkeys, glanceview.ini reference, Total Commander setup, MIT license), update CHANGELOG.md, and prepare Scoop manifest with MIT license and persist for glanceview.ini.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 README.md clearly documents controls, configuration with the key table, Total Commander setup, known limitations and build steps
- [ ] #2 README.md matches the behaviour of the released version
- [ ] #3 Scoop manifest installs GlanceView cleanly with shim and persisted glanceview.ini; an empty persisted file works as defaults
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 README and Scoop manifest reviewed and tested locally
- [ ] #2 Branch is rebased on develop without conflicts and ready for git flow feature finish
<!-- DOD:END -->
