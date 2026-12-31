---
id: TASK-23
title: 'GitHub Actions CI: build, tests, import and size checks'
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T23:06:24Z'
updated_date: '2026-12-31T04:46:35Z'
field_updated_at:
  status: '2026-12-31T04:46:35.941Z'
  assignee: '2026-12-31T04:36:37.788Z'
  content: '2026-12-31T04:46:35.073Z'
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
modified_files:
  - .github/workflows/ci.yml
  - scripts/check-executable.ps1
  - scripts/make-package.ps1
  - backlog/docs/GlanceView-Build-Guide.md
priority: high
type: chore
ordinal: 7500
workflow_history:
  - at: '2026-12-30T23:06:25Z'
    status: To Do
  - at: '2026-12-31T04:36:37Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T04:46:35Z'
    checked: {ac: [1, 2, 3, 4, 5], dod: [1, 2, 3]}
  - at: '2026-12-31T04:46:35Z'
    from: In Progress
    status: Done
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Static linking, zero warnings and tests should be guarded from the first commits, not only in v0.2. CI uses the same MSYS2 UCRT64 toolchain as local builds (decision-1), so that a release built by CI behaves like a local one. Split from TASK-19.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Every push and pull request to develop and main builds Release with MSYS2 UCRT64 and -Werror and prints the versions of GCC, CMake and Ninja
- [x] #2 CTest runs with --output-on-failure --no-tests=error
- [x] #3 The build fails if GlanceView.exe imports a DLL outside the list in doc-3 §4
- [x] #4 The build fails if GlanceView.exe exceeds the size limit in doc-3 §4
- [x] #5 A tag of the form v* produces a portable zip suitable for Scoop, together with its SHA-256
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 The workflow has passed on GitHub for the feature branch
- [x] #2 Each check was seen to fail once on a deliberate violation
- [x] #3 Branch is rebased on develop without conflicts and ready for git flow feature finish
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. scripts/check-executable.ps1: imports (list of doc-3 §4, any letter case) and size (500 KB = 512000 bytes); all problems are reported at once. Runs locally and in CI.
2. scripts/make-package.ps1: portable zip with GlanceView.exe, LICENSE and README.md at its root, plus a .sha256 file; refuses a tag that does not match the version in CMakeLists.txt (a suffix such as -rc.1 is allowed).
3. .github/workflows/ci.yml: job "build" (read-only token) with MSYS2 UCRT64, the release preset and -Werror, CTest and the checks; for v* tags the zip. Separate job "release" (contents: write, tags only) creates a DRAFT release that the user publishes by hand.
4. Prove on the feature branch: one green run, one failing run per check (compiler warning, test, import, size), then a temporary tag v0.0.0-test.1 for the zip. Clean everything up.
5. Describe CI and the local check in doc-3, the release steps in TASK-28.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Moved to the end of v0.1 on 2026-12-31 by the user's decision: solo development, and the same checks run locally. Do it after TASK-6 and before the v0.1 release.

Results (2026-12-31), GCC 16.2.0, CMake 4.5.2, Ninja 1.13.2 on GitHub, the same 379392 bytes and 210 passing tests as locally:
- First green run: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52902595507 ; green run of the final workflow: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52903377322 (1 min 39 s). The only difference from the merged file is the temporary branch name in the push trigger.
- Compiler warning (unused function) stops the build: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52902906673
- Failing test: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52902918697 ; no tests at all: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52902930974
- Import of WINMM.dll: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52902942963
- Size of 579584 bytes: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52902953452
- An outdated run is cancelled: https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52903357405
- Tag v0.0.0-test.1 (a temporary commit with version 0.0.0): https://github.com/ruslan-rv-ua/GlanceView/actions/runs/52902964886 made a draft release with the zip and its .sha256. Downloaded, SHA-256 966ef7a478e89d9461373716b131f97639fe3f8771c287d06e9d8e1190ad75cb matched, the program from the zip opened tests/data/фото.jpg (exit code 0). Without signing in the API listed no release.
- Tags that do not match the version (v0.2.0, v0.1.01, V0.1.0 for 0.1.0) are refused; tried locally with scripts/make-package.ps1.
- The test tag, draft release, artifact and remote branch were deleted. The runs stay as evidence.
Not seen yet: a run started by a push to develop or main, or by a pull request. They use the same job; only the trigger line differs. The first push of develop will show it.
Decision: CI creates only a draft release. Publishing stays a manual step, so a tag pushed by mistake makes no program public.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
CI on GitHub builds Release with MSYS2 UCRT64 and -Werror, runs the tests and checks imports and size in about two minutes; outdated runs are cancelled. The import and size checks are in scripts/check-executable.ps1 and also run locally. A v* tag that matches the version in CMakeLists.txt gives a draft release with a portable zip and its SHA-256 (scripts/make-package.ps1); the user publishes it by hand. Each check was seen to fail on a deliberate violation, and the zip was downloaded, compared and started. The token is read-only except in the draft release job, and actions are pinned to commit hashes. doc-3 §6 describes CI, TASK-28 has the release steps.
<!-- SECTION:FINAL_SUMMARY:END -->
