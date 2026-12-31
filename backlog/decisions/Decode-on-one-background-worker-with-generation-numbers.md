---
updated_date: '2026-12-31T06:37:13Z'
id: decision-5
title: Decode on one background worker with generation numbers
date: '2026-12-30T23:03:05Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
Decoding a large photo or reading from a slow network share can take from hundreds of milliseconds to seconds. On the UI thread this would freeze the window: `Esc` would not respond and a held arrow key would queue a full decode for every repeat. Scanning a large folder before the first frame would also delay startup.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
- Decoding runs on **one** background worker thread from v0.1 on. The UI thread never decodes and never waits for the worker.
- Every request carries a generation number. A new request replaces the pending one, and results with an outdated generation are discarded.
- Finished frames are handed over with `PostMessage(WM_APP_DECODED)`; ownership of the buffer passes to the UI thread.
- The worker initializes COM for itself and creates its own WIC factory.
- The folder is scanned on the worker **after** the first image has been delivered. Until then the list contains only the opened file. When a folder is opened, the scan has to come first.
- Supported extensions are a static list. Installed WIC codecs are not enumerated at startup.
- On exit the window closes immediately; the process does not wait for a running decode.
- Saving settings (decision-2, since v0.2) does not use this worker, because a decode in progress would delay it for seconds. `ConfigSaver` starts its own thread for it, only while there is something to save. After the window has closed, the process waits for a running save for at most 2 seconds.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: `Esc` and navigation always respond, rapid navigation decodes only the last requested image, prefetch in v0.2 only adds requests to the same worker. Negative: the view needs a "loading" state, the index in the HUD appears slightly later than the image, and a codec stuck in a system call delays the next image.
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Synchronous decoding in v0.1 with a worker added in v0.2: simpler at first, but contradicts the responsiveness requirement and forces a rewrite of the loading path. Thread pool: no benefit while only one image is shown.
<!-- SECTION:ALTERNATIVES:END -->

