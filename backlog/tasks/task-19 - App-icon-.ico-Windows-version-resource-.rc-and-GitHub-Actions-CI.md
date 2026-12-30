---
id: TASK-19
title: App icon (.ico), Windows version resource (.rc), and GitHub Actions CI
status: To Do
assignee: []
created_date: '2026-12-30T19:30:50Z'
updated_date: '2026-12-30T19:31:08Z'
field_updated_at:
  content: '2026-12-30T19:31:08.842Z'
labels:
  - v0.2
  - ci
  - branding
milestone: m-1
dependencies:
  - TASK-1
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-1
  - decision-3
priority: medium
type: chore
ordinal: 14500
workflow_history:
  - at: '2026-12-30T19:30:51Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Add a clean vector-derived multi-size GlanceView.ico and Windows version resource (glanceview.rc) so the executable displays proper branding/version in Explorer and Total Commander, plus a GitHub Actions workflow building Release, running CTest, checking DLL imports, and uploading release zip on tags.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 GlanceView.exe embeds multi-resolution icon (16..256px) and Windows Version Info metadata
- [ ] #2 GitHub Actions workflow builds Release with MinGW-w64, runs ctest, and verifies no non-system DLL imports
- [ ] #3 Tagging a release produces a clean portable zip artifact suitable for Scoop
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Merged cleanly into develop via git flow
<!-- DOD:END -->
