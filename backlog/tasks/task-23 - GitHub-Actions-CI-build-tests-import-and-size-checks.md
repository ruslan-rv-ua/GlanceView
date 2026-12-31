---
id: TASK-23
title: 'GitHub Actions CI: build, tests, import and size checks'
status: To Do
assignee: []
created_date: '2026-12-30T23:06:24Z'
updated_date: '2026-12-31T01:39:58Z'
field_updated_at:
  content: '2026-12-31T01:39:58.068Z'
labels:
  - ci
  - build
milestone: m-0
dependencies:
  - TASK-1
documentation:
  - doc-3
decisions:
  - decision-1
  - decision-3
priority: high
type: chore
ordinal: 7500
workflow_history:
  - at: '2026-12-30T23:06:25Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Static linking, zero warnings and tests should be guarded from the first commits, not only in v0.2. CI uses the same MSYS2 UCRT64 toolchain as local builds (decision-1), so that a release built by CI behaves like a local one. Split from TASK-19.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Every push and pull request to develop and main builds Release with MSYS2 UCRT64 and -Werror and prints the versions of GCC, CMake and Ninja
- [ ] #2 CTest runs with --output-on-failure --no-tests=error
- [ ] #3 The build fails if GlanceView.exe imports a DLL outside the list in doc-3 §4
- [ ] #4 The build fails if GlanceView.exe exceeds the size limit in doc-3 §4
- [ ] #5 A tag of the form v* produces a portable zip suitable for Scoop, together with its SHA-256
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 The workflow has passed on GitHub for the feature branch
- [ ] #2 Each check was seen to fail once on a deliberate violation
- [ ] #3 Branch is rebased on develop without conflicts and ready for git flow feature finish
<!-- DOD:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Moved to the end of v0.1 on 2026-12-31 by the user's decision: solo development, and the same checks run locally. Do it after TASK-6 and before the v0.1 release.
<!-- SECTION:NOTES:END -->
