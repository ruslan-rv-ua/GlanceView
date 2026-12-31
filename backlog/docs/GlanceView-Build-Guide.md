---
id: doc-3
title: GlanceView Build Guide
created_date: '2026-12-30T23:04:49Z'
updated_date: '2026-12-31T05:19:47Z'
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
`scripts/check-executable.ps1` checks the imports and the size of the Release build; CI runs the same script. It prints what it found and exits with code 1 if something is wrong. The list and the limit stand in the script too: change both places together.

**Imports:** `objdump -p GlanceView.exe` may list only DLLs that are part of Windows:
`kernel32`, `user32`, `gdi32`, `ole32`, `shell32`, `shlwapi`, `advapi32`, `d2d1`, `dwrite`, `windowscodecs`, `api-ms-win-crt-*`.
Letter case does not matter. Another Windows DLL may be added here deliberately. `libgcc`, `libstdc++`, `libwinpthread` or `msvcrt` mean a broken build.

**Size:** up to 500 KB (512000 bytes). The empty window of TASK-1 takes 260 KB, most of it the static C++ runtime. With settings, decoding and Direct2D it is 370 KB, with the app icon 415 KB.

**Import cost:** importing `d2d1.dll` and `dwrite.dll` does not delay the window measurably (TASK-3), so they are linked normally and not loaded at run time.

**DPI:** `--trace-startup` reports the DPI awareness of the running process; it must be PerMonitorV2.

## 5. Measuring startup
`GlanceView.exe --trace-startup <file> [<image>]` writes `key=value` lines and exits:

- `T_window_us` and, with an image, `T_image_us`: the metrics of doc-1 §2 in whole microseconds. `T_image` ends when Direct2D has handed over the first frame with the image (`EndDraw` has returned);
- `dpi_awareness`.

Without an image the program exits as soon as the window is shown. If the image cannot be shown, it writes nothing and exits with code 1.

`scripts/measure-startup.ps1` makes one launch that is not counted, then launches the Release build 20 times and prints median, minimum and maximum in milliseconds. `T_image` needs an image, normally a 12 MP JPEG on a local SSD:

```powershell
scripts/measure-startup.ps1 -Image C:\photos\12mp.jpg
```

With `-Cold` it makes a single launch; run it so as the first launch after a reboot. Other busy programs change the results by 10 ms and more, so compare two versions by measuring them alternately (`-Exe`). Record the results, the machine and the date in the notes of the task that measured them.

## 6. CI on GitHub
`.github/workflows/ci.yml` runs for every push and pull request to `develop` and `main`. It installs the MSYS2 UCRT64 toolchain, prints the versions of GCC, CMake and Ninja, builds Release with warnings as errors, runs the tests and checks the executable (§4). A run takes about two minutes, most of it the toolchain. A newer push cancels the run of the older one. Nobody has to wait for it in daily work; GitHub sends an e-mail when a run fails.

The same checks without GitHub, from PowerShell in the repository root:

```powershell
cmake --preset release -DCMAKE_COMPILE_WARNING_AS_ERROR=ON
cmake --build --preset release --clean-first
ctest --preset release --output-on-failure --no-tests=error
scripts/check-executable.ps1
```

`--clean-first` matters: files that are already built do not show their warnings again. The setting stays in `build/release` until it is configured with `OFF`.

**Rules for the workflow:** the token may only read the repository, except in the job that creates the draft release. Actions are pinned to a commit hash, with the version in a comment; to update one, replace both. Downloaded MSYS2 packages are cached, build results are not.

### Release tags
A tag `v<version>` runs the same checks and then `scripts/make-package.ps1`, which packs `GlanceView-<version>-x64.zip` (`GlanceView.exe`, `LICENSE` and `README.md` without a folder) and `GlanceView-<version>-x64.zip.sha256`. The tag must match the version in `CMakeLists.txt`; a suffix such as `v0.1.0-rc.1` is allowed and marks a pre-release. Any other tag fails.

CI attaches both files to a **draft** release. Only people who can write to the repository see a draft; it becomes public when it is published by hand on GitHub. If a release for the tag already exists, the job fails instead of changing it.

`scripts/make-package.ps1` without parameters makes the zip locally in `dist/`. Its SHA-256 differs from that of CI, because a zip contains file times: a Scoop manifest must use the hash of the published file.

### Scoop
The manifest is `bucket/glanceview.json` in https://github.com/ruslan-rv-ua/scoop-bucket. After a release is published, start **Actions > Excavator > Run workflow** there, or wait for its daily run: it reads the newest published release and writes the new version and hash into the manifest. Drafts and pre-releases are not seen. Other changes to the manifest are made by hand in the bucket.

README and CHANGELOG are part of the tag, and README also of the zip. So try changes in installation or settings before the tag: `scripts/make-package.ps1`, a copy of the manifest whose `url` points to the zip on a local web server, then `scoop install -u <path to the copy>`. To try an update, change version, URL and hash in the copy and run `scoop update glanceview`.
