---
id: doc-3
title: GlanceView Build Guide
created_date: '2026-12-30T23:04:49Z'
updated_date: '2026-12-30T23:20:59Z'
labels:
  - build guide
---
# GlanceView — Build Guide

## 1. Toolchain (`decision-1`)
GCC from **MSYS2, UCRT64 environment**, locally and in CI. Minimum: GCC 16.2, CMake 4.5, Ninja 1.13.

Install MSYS2 (for example `scoop install msys2`, then run `msys2` once to complete its setup). In the MSYS2 shell:

```bash
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

Then set the user environment variable `GLANCEVIEW_UCRT64` to the UCRT64 folder, for example `C:\scoop\apps\msys2\current\ucrt64`.

### Conflict with the Scoop `gcc` package
Scoop `gcc` puts another compiler on `PATH` and sets `C_INCLUDE_PATH` and `CPLUS_INCLUDE_PATH` globally to its own headers. The CMake presets therefore must:

- name the tools by full path, `$env{GLANCEVIEW_UCRT64}/bin/g++.exe` (same for `windres.exe` and `ninja.exe`), with the type `FILEPATH`: the variable usually holds backslashes, and without the type CMake reads them as escape characters and stops. The project has no C sources, so no C compiler is set;
- put `$env{GLANCEVIEW_UCRT64}/bin` first in `PATH`;
- set `C_INCLUDE_PATH` and `CPLUS_INCLUDE_PATH` to `null` (unset). An empty string is not enough: GCC reads it as the current directory.

This applies to configure and build presets alike.

## 2. Commands
From PowerShell in the repository root:

```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release --output-on-failure --no-tests=error
```

Use `debug` instead of `release` for a debug build. Output goes to `build/<preset>/`.

## 3. Compiler and linker settings
| Purpose | Settings |
|---|---|
| Language | C++20, no compiler extensions |
| Definitions | `UNICODE`, `_UNICODE`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `_WIN32_WINNT=0x0A00`, `WINVER=0x0A00` |
| Warnings | `-Wall -Wextra -Wshadow -Wconversion`; Windows headers are system headers and do not count |
| Warnings as errors | only in CI: configure with `-DCMAKE_COMPILE_WARNING_AS_ERROR=ON` (adds `-Werror`) |
| Entry point | `-municode -mwindows` for GlanceView.exe (`wWinMain` does not link without `-municode`) |
| Runtime | `-static` |
| Size (Release) | `-Os -ffunction-sections -fdata-sections -Wl,--gc-sections -s` |

"Zero warnings" in the Definition of Done means this set of flags.

`<iostream>`, `<format>`, `<regex>` and `<locale>` are not used in `src/`: with a static runtime they add a large amount of code.

Converting a floating-point number to text with `std::to_chars` adds about 200 KB of tables. Write whole numbers instead (for example microseconds or percent).

`.rc` files are ASCII only, or start with `#pragma code_page(65001)`.

## 4. Checks on the finished executable
**Imports:** `objdump -p GlanceView.exe` may list only DLLs that are part of Windows:
`kernel32`, `user32`, `gdi32`, `ole32`, `shell32`, `shlwapi`, `advapi32`, `d2d1`, `dwrite`, `windowscodecs`, `api-ms-win-crt-*`.
Another Windows DLL may be added here deliberately. `libgcc`, `libstdc++`, `libwinpthread` or `msvcrt` mean a broken build.

**Size:** up to 500 KB; CI fails above the limit. The empty window of TASK-1 takes 260 KB, most of it the static C++ runtime.

**DPI:** `--trace-startup` reports the DPI awareness of the running process; it must be PerMonitorV2.

## 5. Measuring startup
`GlanceView.exe --trace-startup <file>` writes `key=value` lines and exits after the first frame: `T_window_us` (doc-1 §2, in whole microseconds) and `dpi_awareness`. `T_image` is added together with image display. `scripts/measure-startup.ps1` makes one launch that is not counted, then launches the Release build 20 times and prints the median in milliseconds. With `-Cold` it makes a single launch; run it so as the first launch after a reboot. Record the results, the machine and the date in the notes of the task that measured them.
