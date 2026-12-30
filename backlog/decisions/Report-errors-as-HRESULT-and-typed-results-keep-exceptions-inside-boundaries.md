---
id: decision-7
title: Report errors as HRESULT and typed results, keep exceptions inside boundaries
date: '2026-12-30T23:03:08Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
Win32, WIC and Direct2D report failures through `HRESULT`, while the C++ library throws exceptions, for example `std::bad_alloc` when allocating 200 MB. An exception that leaves a window procedure or a thread function terminates the process or is undefined behaviour.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
- COM and Win32 failures are handled as `HRESULT` at the call site. `glanceview_core` returns a typed result: a value or an error with a category (not found, access denied, unsupported, corrupt, out of memory, other) and the original `HRESULT`.
- We do not throw exceptions ourselves. Exceptions from the standard library are caught at the boundaries: the window procedure and the worker thread function. None may leave them.
- A failed image, including out of memory, shows the error screen; navigation and `Esc` keep working.
- If Direct2D cannot be initialized at all, show a message box and exit with a non-zero code.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: one bad file never closes the viewer, and errors are testable in core. Negative: results must be checked explicitly.
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Exceptions for all errors: shorter call chains, but conversion is needed at every COM and callback boundary. Compiling with `-fno-exceptions`: smaller binary, but a failed allocation then terminates the process.
<!-- SECTION:ALTERNATIVES:END -->

