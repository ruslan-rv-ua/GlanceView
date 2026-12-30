---
id: decision-1
title: Use C++20 with Win32, Direct2D, DirectWrite, and WIC
date: '2026-12-30T19:07:00Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
GlanceView targets <50ms cold startup on Windows with zero splash screen, no tray-resident workaround, and minimal binary size. Local environment already has GCC 15.2.0 (MinGW-w64), Clang, CMake 4.5.2, and Ninja.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
Implement GlanceView in C++20 using native Win32 APIs: Direct2D for GPU-accelerated image rendering and zoom/pan, DirectWrite for the minimal HUD, and WIC (Windows Imaging Component) for image decoding and EXIF orientation. Build with CMake + Ninja + MinGW-w64 (statically linked runtime) into a single portable executable.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: ~20-40ms cold start, ~200-400 KB single executable, zero external runtime dependencies, automatic support for Windows-installed WIC codecs (WebP/HEIC/AVIF). Negative: animated formats or uncommon formats without WIC codecs require future optional decoders if ever added.
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Rust (Win32 + Direct2D + image crates): easy codec ecosystem but larger binary (~5-10 MB) and heavier build. C# .NET Native AOT: heavier binary and less ergonomic for minimal Win32 apps.
<!-- SECTION:ALTERNATIVES:END -->

