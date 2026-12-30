---
updated_date: '2026-12-30T23:03:01Z'
id: decision-1
title: Use C++20 with Win32, Direct2D, DirectWrite, and WIC
date: '2026-12-30T19:07:00Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
GlanceView needs the shortest possible startup on Windows with zero splash screen, no tray-resident workaround, and a small single executable. The startup budget is defined and measured in doc-1 §2; no figure is assumed here before it is measured.

The toolchain must be the same locally and in CI, so that the C runtime, the DLL imports and the available Windows headers do not differ between the two.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
Implement GlanceView in C++20 using native Win32 APIs: Direct2D for GPU-accelerated image rendering and zoom/pan, DirectWrite for the minimal HUD, and WIC (Windows Imaging Component) for image decoding and EXIF orientation. Build with CMake + Ninja into a single portable executable with a statically linked runtime (`-static`).

**Toolchain: GCC from MSYS2, UCRT64 environment, both locally and in GitHub Actions.** Clang is not a supported compiler.

- Minimum versions: GCC 16.2, CMake 4.5, Ninja 1.13. MSYS2 is a rolling distribution and cannot be pinned exactly, so CI prints the versions it used in every run.
- The C runtime is UCRT: the executable imports `api-ms-win-crt-*` DLLs, which are part of Windows 10 and 11.
- Target: Windows 10 and 11, x64.
- The CMake presets must unset `C_INCLUDE_PATH` and `CPLUS_INCLUDE_PATH`. The Scoop `gcc` package sets both globally to its own older headers, which would otherwise leak into the MSYS2 build.

Setup and commands are in the Build Guide document.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: no managed runtime, a small single executable with no third-party DLLs, and automatic use of the WIC codecs installed in Windows. The current mingw-w64 headers include `d2d1_3.h`, which keeps Direct2D image sources available for large images.

Negative: developers must install MSYS2. A rolling toolchain can introduce new warnings or behaviour without a change in this repository. HEIC and AVIF depend on extensions from Microsoft Store (the HEVC one is paid); without them such files show the error screen. Formats without a WIC codec would need an optional bundled decoder.
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
GCC from the Scoop `gcc` package (nuwen build): already installed on the development machine, but it is based on the older MSVCRT runtime and mingw-w64 v11 and has no `d2d1_2.h` / `d2d1_3.h`. Clang: no advantage that justifies supporting two compilers.

Rust (Win32 + Direct2D + image crates): rich codec ecosystem, but a larger binary (typically a few MB) and more dependencies. C# .NET Native AOT: heavier binary and less ergonomic for minimal Win32 apps.
<!-- SECTION:ALTERNATIVES:END -->

