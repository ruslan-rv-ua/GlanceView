---
id: TASK-11
title: README and Scoop packaging
status: To Do
assignee: []
created_date: '2026-12-30T19:07:33Z'
updated_date: '2026-12-30T19:30:51Z'
field_updated_at:
  content: '2026-12-30T19:30:51.841Z'
labels:
  - v0.2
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
documentation:
  - doc-1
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
- [ ] #1 README.md clearly documents controls, configuration, and build steps
- [ ] #2 Scoop manifest installs GlanceView cleanly with shim and persisted glanceview.ini
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 README and Scoop manifest reviewed and tested locally
- [ ] #2 Merged cleanly into develop via git flow
<!-- DOD:END -->
