---
id: TASK-22
title: Background decode worker with generation numbers
status: Done
assignee:
  - '@claude'
created_date: '2026-12-30T23:06:22Z'
updated_date: '2026-12-31T00:48:19Z'
field_updated_at:
  status: '2026-12-31T00:48:19.089Z'
  assignee: '2026-12-30T23:52:58.435Z'
  content: '2026-12-31T00:48:18.213Z'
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
modified_files:
  - CMakeLists.txt
  - backlog/docs/GlanceView-Architecture.md
  - src/core/decode_worker.cpp
  - src/core/decode_worker.h
  - src/ui/app_window.cpp
  - src/ui/app_window.h
  - src/ui/main.cpp
  - tests/test_decode_worker.cpp
  - tests/test_main.cpp
priority: high
type: feature
ordinal: 3500
workflow_history:
  - at: '2026-12-30T23:06:23Z'
    status: To Do
  - at: '2026-12-30T23:52:58Z'
    from: To Do
    status: In Progress
  - at: '2026-12-31T00:48:18Z'
    checked: {ac: [1, 2, 3, 4, 5, 6], dod: [1, 2, 3, 4, 5]}
  - at: '2026-12-31T00:48:19Z'
    from: In Progress
    status: Done
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Decoding on the UI thread would freeze the window: Esc would not respond while a 50 MP file or a file on a slow share is loading, and a held arrow key would queue a full decode for every repeat. One worker thread is therefore part of v0.1 (decision-5). Prefetch of neighbours is not included; TASK-10 adds it on top.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 Decoding and the folder scan run on one worker thread; the UI thread never decodes and never waits for the worker
- [x] #2 A new request replaces the waiting one, and results of an older generation are discarded; both are covered by CTest with a fake decoder
- [x] #3 The first result is decoded to screen size, the full resolution follows as a separate result (decision-6)
- [x] #4 When a file is opened, the folder scan starts only after its first image has been delivered
- [x] #5 An exception in the worker, including std::bad_alloc, becomes a typed error result and the worker keeps running
- [x] #6 Closing the window during a long decode ends the process immediately without a hang or crash
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 Release build (CMake + Ninja) succeeds cleanly with zero warnings
- [x] #2 All CTest unit tests pass (ctest --output-on-failure)
- [x] #3 Manually verified on real images (including Unicode/Cyrillic paths)
- [x] #4 Branch is rebased on develop without conflicts and ready for git flow feature finish
- [x] #5 README.md and CHANGELOG.md updated where users are affected: user-visible changes only (no tooling, test, CI or build details)
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Tests first: tests/test_decode_worker.cpp with a fake backend that stops the worker inside every call until the test answers. No sleeps; every wait has a limit, so a deadlock fails instead of hanging.
2. src/core/decode_worker.h/.cpp: one thread, its state shared with the thread, results handed over through callbacks (no window handles in core).
   - open(target): decides on the worker whether it is a file or a folder. File: screen size -> folder scan -> full resolution. Folder: scan -> first image at screen size -> full resolution.
   - show(path): replaces only the image part of the waiting work, so a waiting folder scan is not lost.
   - The scan goes before the full resolution: without the list navigation does nothing, while the loupe already works on the screen-size version.
   - The generation check and the callback happen in one step under the lock; results already on their way are recognized by isCurrent() on the UI thread.
   - A result that fits the window at its original size is complete, no second decode follows.
   - Exceptions become DecodeError; the message object is allocated before decoding, so an error can be reported when memory runs out.
   - The backend (COM, WIC factory) is created, used and destroyed on the worker thread.
3. src/ui: AppWindow opens the target after the window is shown, receives WM_APP_DECODED and WM_APP_FOLDER_READY, drops outdated results. Drawing is TASK-3.
4. Exit: the destructor never waits; the program ends with TerminateProcess, because ExitProcess runs the exit code of DLLs after killing a thread that may hold their locks.
5. Verify: release and debug build with -Werror, all tests, many repetitions, ThreadSanitizer on Linux with stub headers (throwaway), real pictures including Cyrillic paths, Esc during a long decode and during a blocked read, imports, size, T_window.
6. Update doc-2, finalize the task.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verified on 2026-12-31 (Windows 11 build 26300, MSYS2 UCRT64 GCC 16.2, i5-14500):
- Release and debug build without warnings; 106 of 106 tests pass in both, 29 of them new.
- The worker tests notice deliberate defects in the worker. ThreadSanitizer (throwaway build on Linux with stub headers) found nothing in 1040 runs of 26 worker tests.
- Repeated runs found two faults in the tests, not in the worker. Both are fixed. The test process rarely aborted at its exit (1 of 1500 runs) while a worker thread was still running: the thread library frees its data at a normal exit. The test runner now ends with TerminateProcess like the program; 20000 runs in debug without a failure. worker_destructor_waits_for_a_running_callback sometimes waited 20 s for a second callback.
- Real GlanceView.exe with a 14000x14000 PNG that takes 4.5 s to load: closed 10 times with Esc or Alt+F4 at different moments; the process ended within 17-44 ms, exit code 0.
- Real pictures (3840x2400, JPEG and PNG) in a folder with a Cyrillic name: the worker delivered screen size, folder list, full resolution in this order; for an opened folder the list came first. GlanceView.exe opened the same files, freed the results (3 MB in use afterwards) and also survived a missing file.
- T_window median 30-32 ms, not slower than before (target 50 ms). GlanceView.exe has 305152 bytes (limit 500 KB). New imports: ole32.dll and SHLWAPI.dll.

Not verified:
- Closing the real program while it waits for a file that does not answer, for example on a network share. Only core tests cover a call that is stuck.
- The error message when the worker thread cannot be started.
- The whole set of worker tests was not repeated many times after the last corrections in the tests; in release the two corrected tests ran 40 times each.
- CI has not run, because nothing is pushed yet.

For TASK-3:
- Continue in AppWindow::onDecoded and AppWindow::onFolderReady. Outdated results are already dropped there.
- Replace kSideLimit (16384) with the real texture limit of the GPU.
- open() is not called without an argument, so the empty screen must not wait for a result.
- An error with DecodeStage::FullResolution leaves the first image usable.
- Until the scan is ready, listOpenedFile gives the list with one entry.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
GlanceView now loads the opened file or folder on one background thread. The new decode_worker in glanceview_core decodes the image at screen size first, then lists the folder, then decodes the full resolution (a folder is listed first). A newer request replaces the waiting one, outdated results are dropped, and exceptions become typed errors while the thread keeps running. The window starts the worker after it is shown and receives the results, but does not draw them yet; that is TASK-3. The process ends with TerminateProcess, so closing never waits for a decode: 10 closings during a 4.5 s decode ended within 44 ms. 29 new tests; startup time is unchanged. doc-2 describes the threads, the order of loading and the exit. README and CHANGELOG are unchanged, because users cannot notice anything yet. The list of what was not verified is in the notes.
<!-- SECTION:FINAL_SUMMARY:END -->
