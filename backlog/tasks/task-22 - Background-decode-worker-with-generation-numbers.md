---
id: TASK-22
title: Background decode worker with generation numbers
status: To Do
assignee: []
created_date: '2026-12-30T23:06:22Z'
labels:
  - performance
  - threading
milestone: m-0
dependencies:
  - TASK-2
  - TASK-21
documentation:
  - doc-1
  - doc-2
decisions:
  - decision-3
  - decision-5
  - decision-6
  - decision-7
priority: high
type: feature
ordinal: 3500
workflow_history:
  - at: '2026-12-30T23:06:23Z'
    status: To Do
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Decoding on the UI thread would freeze the window: Esc would not respond while a 50 MP file or a file on a slow share is loading, and a held arrow key would queue a full decode for every repeat. One worker thread is therefore part of v0.1 (decision-5). Prefetch of neighbours is not included; TASK-10 adds it on top.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Decoding and the folder scan run on one worker thread; the UI thread never decodes and never waits for the worker
- [ ] #2 A new request replaces the waiting one, and results of an older generation are discarded; both are covered by CTest with a fake decoder
- [ ] #3 The first result is decoded to screen size, the full resolution follows as a separate result (decision-6)
- [ ] #4 When a file is opened, the folder scan starts only after its first image has been delivered
- [ ] #5 An exception in the worker, including std::bad_alloc, becomes a typed error result and the worker keeps running
- [ ] #6 Closing the window during a long decode ends the process immediately without a hang or crash
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [ ] #2 All CTest unit tests pass (ctest --output-on-failure)
- [ ] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [ ] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [ ] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->
