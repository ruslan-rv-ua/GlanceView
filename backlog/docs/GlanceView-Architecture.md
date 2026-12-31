---
id: doc-2
title: GlanceView Architecture
created_date: '2026-12-30T19:30:44Z'
updated_date: '2026-12-31T06:36:57Z'
labels:
  - architecture
  - spec
---
# GlanceView — Architecture & Module Layout

## 1. Design Goals
- **Fast start:** the window appears before Direct2D, decoding and the folder scan. Metrics and targets are in doc-1 §2.
- **Strict core / UI separation:** all testable logic, including the interaction state machine, lives in `glanceview_core` (zero `HWND` or Direct2D coupling), enabling fast CTest TDD.
- **RAII everywhere:** `Microsoft::WRL::ComPtr` (`<wrl/client.h>`) for COM interfaces; no own wrappers and no manual `Release()` chains.
- **Single standalone executable:** static runtime via `-static` (this covers libgcc, libstdc++ and winpthread, which `std::thread` uses), linking only DLLs that are part of Windows. The allowed list is in the Build Guide.

## 2. Repository Directory Layout
```text
GlanceView/
├── CMakeLists.txt
├── CMakePresets.json           # release / debug presets for MSYS2 UCRT64
├── AGENTS.md, README.md, CHANGELOG.md, LICENSE, .gitattributes, .gitignore
├── .github/workflows/ci.yml    # build, tests, import and size checks
├── backlog/                    # PRD, Architecture, Build Guide, decisions, milestones, tasks, drafts
├── scripts/
│   ├── check-executable.ps1        # imports and size of GlanceView.exe
│   ├── make-fixtures.py            # regenerates tests/data (Python + Pillow, not needed for a build)
│   ├── make-icon.py                # SVG → glanceview.ico (Python + Pillow + ImageMagick, not needed for a build)
│   ├── make-package.ps1            # release zip and its SHA-256
│   └── measure-startup.ps1         # T_window / T_image, median of 20 launches
├── src/
│   ├── core/                   # glanceview_core static library (TDD via CTest)
│   │   ├── config.h / .cpp             # INI text → Config + warnings; lookup; changing and saving single keys
│   │   ├── config_saver.h / .cpp       # saves changed keys on a background thread
│   │   ├── launch_args.h / .cpp        # command line → target path (first one, stray quote removed), options
│   │   ├── folder_list.h / .cpp        # one-entry list, folder scan, extension list, sort, navigation
│   │   ├── viewport.h / .cpp           # fit and loupe geometry in physical pixels
│   │   ├── hold_zoom_controller.h / .cpp # loupe state machine: events in, view state out
│   │   ├── hud_text.h / .cpp           # what is known about the image → text of the HUD
│   │   ├── wheel_accumulator.h / .cpp  # wheel deltas → whole steps
│   │   ├── command_map.h / .cpp        # virtual key + modifiers → command
│   │   ├── window_geometry.h / .cpp    # initial windowed size, moving a lost window back
│   │   ├── image_data.h                # decoded 32bppPBGRA buffer + original size, format, reduced flag
│   │   ├── orientation.h / .cpp        # pixel mapping for EXIF orientations 1–8
│   │   ├── wic_loader.h / .cpp         # decodeImage: WIC decoding to a requested size, typed errors
│   │   └── decode_worker.h / .cpp      # one worker thread, generation numbers, result callback
│   ├── ui/                     # thin Win32 + Direct2D + DirectWrite shell (GlanceView.exe)
│   │   ├── main.cpp                    # wWinMain, startup order
│   │   ├── app_window.h / .cpp         # WndProc, commands, monitor choice, fullscreen, cursor hiding
│   │   ├── startup_trace.h / .cpp      # --trace-startup: time marks, DPI awareness
│   │   ├── d2d_renderer.h / .cpp       # render target, image, error and empty screens, device loss
│   │   └── hud_renderer.h / .cpp       # panel and text of the corner HUD
│   └── resources/
│       ├── app.manifest                # PerMonitorV2, longPathAware, supportedOS Windows 10/11
│       ├── glanceview.rc               # manifest and version info, icon
│       ├── glanceview.ico              # app icon, 16–256 px, made by scripts/make-icon.py
│       ├── glanceview.svg              # its source from 40 px up
│       └── glanceview_small.svg        # its source for 16–32 px, with fewer details
└── tests/                      # glanceview_tests.exe (CTest, never bundled in release exe)
    ├── test_runner.h, test_main.cpp    # minimal test registry, --run <name>
    ├── temporary_file.h, temporary_folder.h # test file or folder, deleted after the test
    ├── test_*.cpp                      # one file per core module
    └── data/                           # EXIF orientations 1–8, corrupt JPEG, PNG with alpha, GIF with a
                                        # partial first frame, two-size icon, Cyrillic file name
```

The manifest contains nothing else: UTF-8 code page and common controls v6 are not needed, because only wide-character APIs are used and v6 would load another DLL. MinGW does not embed a manifest by itself, so `glanceview.rc` must include it (`1 24 "app.manifest"`).

The window gets its small and large icon in the sizes for the DPI of its monitor (`WM_SETICON`), and new ones when the DPI changes. The icon of the window class is only a fallback.

## 3. Core Data Flow

### 3.1 Startup order
1. `wWinMain` remembers the foreground window (for monitor choice), parses arguments and loads `Config`.
2. Create and show the window, filled with `BackgroundColor`. **`T_window` ends here.**
3. Start the decode worker with the target. Its first result is the opened file at screen size.
4. Initialize Direct2D on the UI thread. If the HUD is on, load DirectWrite and its font right after that, because the worker is still decoding; otherwise they are loaded with the first text.
5. Show the first frame. **`T_image` ends here.**
6. Then: folder scan, full-resolution decode. The scan goes first, because navigation does nothing without the list, while the loupe already works with the screen-size version.

The worker does not wait for Direct2D, so its first request assumes the texture limit of Direct3D 11 (16384). If the GPU allows less, `app_window` repeats the request with the real limit. Later requests always use the real one.

When a folder is opened, its scan runs before step 5. Whether the target is a file or a folder is decided on the worker, because that needs the disk.

`folder_list` offers one function for each stage: `listOpenedFile` gives the list with only the opened file and does not touch the disk, so the UI thread may use it; `isFolder` and `listTarget` access the disk and run on the worker. `listTarget` keeps the opened file in the list even when it is hidden, missing or has an unlisted extension. If the scan fails, it returns the same typed error as the decoder, and the one-entry list stays in use.

### 3.2 Threads (`decision-5`)
| Thread | Does | Never does |
|---|---|---|
| UI | messages, state machine, Direct2D, upload to the GPU | decoding, folder scan, waiting for the worker |
| Worker (one) | WIC decoding, folder scan; own COM initialization and WIC factory | access to the window except `PostMessage` |
| Saver (only while something is being saved) | reading and writing `glanceview.ini` after a key press (§3.5) | access to the window |

`DecodeWorker` takes two kinds of requests and never makes the caller wait:

- `open(target)` replaces everything requested before: the image and the folder scan.
- `show(path)` replaces only the image. It is meant for navigation, so a folder scan stays valid.

A running decode or scan cannot be interrupted. The worker looks for newer requests after each of them, so a request waits for one such call at most.

While a navigation key is held, the worker takes the last requested image each time it becomes free, and the requests in between are never decoded. If a decode takes longer than the key repeat (about 33 ms), its result is already outdated when it is ready. With large photos the picture therefore changes only when the key is released.

Every request has a generation number that grows. An image is current until the next request, a folder list until the next `open`. Outdated results are dropped in two places. The worker checks the generation and calls the callback in one step under its lock. The UI checks `isCurrent` for results that were already in the message queue.

`decode_worker` knows no window handles and hands its results to callbacks. `app_window` posts them as `WM_APP_DECODED` and `WM_APP_FOLDER_READY`. The message carries a pointer that the window owns; if `PostMessage` fails, the worker frees the result itself.

On exit nobody waits for a running decode. Destroying the `DecodeWorker` only tells its detached thread to stop, and no callback runs after that. The process ends with `TerminateProcess`: at a normal exit the thread library frees data that a running thread still needs, which sometimes aborts the process, and the exit code of a DLL can hang on a lock of the stopped thread.

Only a running save of the settings is awaited, after the window has closed and for at most 2 seconds. It normally takes a few milliseconds, so `Esc` right after `I` loses nothing.

### 3.3 Image lifecycle (`decision-6`)
1. Decode to the fit size of the current window, apply EXIF orientation, premultiply → `ImageData`.
2. Upload to `ID2D1Bitmap`, release the CPU buffer, draw. The graphics driver may keep a second copy of its own.
3. Decode the full resolution, or the largest size the GPU accepts (`reduced = true`, HUD shows `↓`), upload, replace the first bitmap. This step is left out when the first result already has that size (`complete = true`). If it fails, the error result names the stage, so the first image can stay on screen.
4. The geometry always uses the **original image size after orientation**, so replacing the bitmap does not move anything on screen.

Two rules keep the picture in place when the bitmap is replaced:

- `targetSize` (decoder) and `fitView` (place on screen) share one rounding rule, `fitInto`. The screen-size version therefore has exactly the size of its place and is copied pixel by pixel.
- The JPEG codec reduces by 2, 4 or 8 and rounds the size up, so its picture covers slightly more than the image. The decoder accepts such a picture only if this moves the far edge by at most 0.25 pixels on screen; otherwise it takes the next larger one.

`d2d_renderer` chooses the interpolation by the scale of the bitmap it draws, not of the original: `HIGH_QUALITY_CUBIC` when the bitmap is reduced, `LINEAR` at 1:1 and above.

During navigation the previous image or message stays on screen until the first result of the new image arrives, so there is no dark flash. The current image of the list and the picture on screen can therefore differ for a moment. `app_window` remembers the path and the position of what it shows, and the HUD and the error message use these.

After a resize the fit view is drawn from the full-resolution bitmap; nothing is decoded again.

### 3.4 Input
`app_window` translates messages into core calls and draws the resulting state:

- `WM_KEYDOWN` / `WM_SYSKEYDOWN` → `command_map` (virtual key codes, never `WM_CHAR`). The `WM_SYSCHAR` that follows `Alt+Enter` (it would beep) and the `WM_SYSKEYDOWN` of `F10` (it would open the menu loop) are consumed.
- `WM_MOUSEWHEEL` → `wheel_accumulator`: deltas are summed to 120 units per step; the remainder is reset when the direction changes. `WM_MOUSEHWHEEL` is ignored. The wheel with `Ctrl` is ignored too: it is reserved for zoom (doc-1 §6), and touchpads send it for a pinch.
- Navigation commands from keys and wheel meet in `AppWindow::navigate`. It moves in `FolderList` and sends one `show` request, however many steps were made, and none if the current image stays the same. Until the folder has been scanned, the list has only the opened file, so navigation does nothing; the input is not remembered.
- `WM_LBUTTONDOWN` → `SetCapture` and `hold_zoom_controller.press`. `WM_LBUTTONUP`, `WM_CAPTURECHANGED`, `WM_CANCELMODE` and `WM_KILLFOCUS` end the hold; repeated end events are harmless. The window class has no `CS_DBLCLKS`, so a quick second press is an ordinary press.
- During a hold every key goes through `hold_zoom_controller.filter`, `WM_MOUSEWHEEL` changes the scale, and the right button is not passed on to Windows, so it opens no context menu. The wheel remainder is reset when a hold starts and when it ends. If the cursor leaves the window in windowed mode, Windows sends the wheel to the window under it, although the mouse is captured.
- Press, move and wheel draw at once instead of waiting for an empty message queue. Each frame waits for the next refresh of the monitor, and Windows merges the mouse moves that arrive meanwhile, so they do not pile up.
- The cursor is hidden through `WM_SETCURSOR` with `SetCursor(nullptr)`, not through the `ShowCursor` counter. Windows sends no `WM_SETCURSOR` while the mouse is captured, so the press also calls `SetCursor` itself. The end of a hold shows the cursor and starts the inactivity timer again.

### 3.5 Configuration (`decision-2`)
`main.cpp` collects the two folders, `config` does the rest: `configCandidates` builds the paths, `loadConfig` reads the first existing file, `parseConfig` turns the text into `Config` and warnings.

- The places, in this order: the folder of the program, its subfolder `config`, `%APPDATA%\GlanceView`. A missing or empty `config` folder changes nothing.
- `%APPDATA%` is read from the environment variable, because the shell function for it would load shell32 at startup.
- A comment is a whole line that starts with `;` or `#`. Text after a value belongs to the value.
- When a key is repeated, only its last line counts, even if its value is invalid.
- Keys outside `[Viewer]` and keys of later versions are unknown keys.
- A file that exists but cannot be read, or is larger than 64 KB, means defaults and a warning; the next path is not tried. A folder with that name is skipped.
- `main.cpp` writes the warnings to the debug output as `<path>(<line>): <problem>: <key>`.

**Saving.** `I` saves `ShowHud`, and `F11` or `Alt+Enter` saves `Fullscreen`. `app_window` first shows the change and then calls `ConfigSaver::save`, which returns at once. `ConfigSaver` starts a thread that lives only while there is something to save; of several quick changes of a key it writes the last one. The decode worker is not used, because it may be busy with a large photo for seconds. Nothing is added to the start of the program.

`saveConfig` does the work on that thread:

- It changes the file that was read at the start. If there was none or it is gone, the lookup is repeated, because another window may have created one. Otherwise `newConfigPath` gives the place of a new file.
- The file is read again just before the change, under a named mutex shared by all windows. So a change of another key, made in another window or by hand, is not lost. If a window keeps the mutex for more than a second, saving goes on without it.
- `changeConfigText` changes the text. It uses the same line reader as `parseConfig`, so both agree on what belongs to `[Viewer]`. Only the value of the last line with the key is replaced. A missing key is added after the last key of the section, a missing section at the end of the file, with the line ending that the file already uses.
- Text after a value belongs to the value, so it is replaced too.
- The new text goes into `glanceview.ini.tmp` and then takes the place of the old file in one step (`MoveFileExW`). If anything fails, the old file stays as it was. A symbolic link stays a link; a hard link is separated from its other names.
- Windows refuses to replace a file that somebody has open, for example another GlanceView that is just starting. Therefore a failed save is tried again for half a second. After that the change is dropped, with a line in the debug output.
- Read-only files, UTF-16 files and files that would exceed 64 KB are not changed.

### 3.6 HUD
`hud_text` builds the text, `d2d_renderer` draws it through `hud_renderer` as the last step of a frame, and `app_window` decides what is known:

| Screen | HUD |
|---|---|
| image | name; position, original size, `↓`, and the scale during a hold |
| error | only the position, because the message has the name |
| no images, still loading | nothing |

- The position is left out until the folder has been scanned, and also when the scan fails.
- The previous image keeps its own name and position until the next one is on the screen.
- A dark panel with 60% opacity lies under the light text, so it can be read on every image (contrast at least 5:1). Sizes follow the monitor DPI.
- Every line stays a single line. If it is wider than the window, it is shortened in front of the file extension.
- Nothing is drawn when the window leaves less than 120 pixels (at 100% scaling) for the text or when the panel would reach below the middle of the window.
- Text layout and brushes are created for every frame. This takes less than 1 ms, so nothing is cached and nothing has to be recreated after a lost device.
- If the text cannot be drawn, the image is shown without it.

## 4. Loupe Geometry

All values are in **physical pixels**; the render target DPI is fixed at 96 (`decision-4`). A scale of `1.0` means one image pixel per device pixel.

### 4.1 Formulas
```text
fit    = min(W / imageW, H / imageH);  if UpscaleSmallImages=0: fit = min(fit, 1.0)
         // the fit view is then rounded: size to the nearest pixel (at least 1), x0 and y0 down
s      = max(fit * ZoomFactor, 1.0)                       // scale at the start of a hold
s'     = clamp(s * 1.25, 1.5*fit, max(10*fit, 1.0))       // after each wheel step up; down: s / 1.25
```
For each axis separately (shown for x):
```text
w   = fit * imageW;   x0 = (W - w) / 2                    // image rectangle in the fit view
S   = round(s * imageW)                                   // enlarged size, at least 1
c   = clamp(cursor position in the client area, x0, x0 + w - 1)
f   = c == x0 + w - 1 ? 1 : (c - x0) / w                  // part of the image under the cursor
off = S <= W ? (S - W) / 2                                // centered, no pan; rounded up
             : clamp(round(f * S - c), 0, S - W)
```
The enlarged image is drawn from `-off` to `-off + S`.

All sizes and positions are whole pixels, in the fit view and in the loupe. An image shown at 100% would be blurred if it started between two pixels. The point under the cursor therefore moves by up to half a pixel, which cannot be seen.

Two details of `c` and `f`:

- The cursor is first moved to the nearest pixel of the image. Without that, a cursor outside the window (the mouse is captured) would push the picture back from the edge it has reached.
- The last pixel of the image counts as its edge. A cursor stops at the last pixel of the screen, so with `f = (c - x0) / w` alone the last pixels of a large photo could never be shown in fullscreen.

Properties:
- The image point under the cursor stays there, unless clamping to the image bounds prevents it.
- Moving the cursor across the image in the fit view reaches both edges of the enlarged image.
- A click in the empty margin behaves like a click on the nearest image edge.
- `off` depends only on the current cursor position and scale, so there is no accumulated error and the wheel keeps the anchor.
- The limits of the scale apply after every wheel step, so at a limit the first step back already has an effect. Going up and back by the same number of steps gives exactly 100% again, unless a limit was reached.

### 4.2 Test cases
Window 1920×1080, `ZoomFactor=3`, `UpscaleSmallImages=0`.

| # | Image | Input | Expected |
|---|---|---|---|
| 1 | 8000×4500 | press at x = 960 | `fit` 0.24, `s` 1.0 (not 0.72), `off.x` 3040 |
| 2 | 8000×4500 | cursor at x = 0 / x = 1920 | `off.x` 0 / 6080 |
| 3 | 800×600 | press at x = 960 | `fit` 1.0, `s` 3.0, `off.x` 240 |
| 4 | 800×600 | cursor at image edges x = 560 / x = 1360 | `off.x` 0 / 480 |
| 5 | 800×600 | press in the margin, x = 100 | `off.x` 0 |
| 6 | 1000×4000 | press at (960, 540) | `fit` 0.27, `s` 1.0, `off.x` −460 (centered), `off.y` 1460 |
| 7 | 8000×4500 | press, 1 wheel step up | `s` 1.25, point under the cursor unchanged |
| 8 | 8000×4500 | press, 20 steps up / 20 steps down | `s` 2.4 / 0.36 |
| 9 | 40000×1000 | press, wheel up | `fit` 0.048, `s` stays 1.0 (upper limit) |
| 10 | any | release, then press again | back to fit, then `s` at its start value |
| 11 | any | lost capture without release | back to fit |
| 12 | any | navigation command while holding | ignored |
| 13 | 8000×4500 | cursor at the last pixel of the screen, x = 1919 | `off.x` 6080 |
| 14 | 8000×4500 | captured cursor outside the window, x = −500 / x = 30000 | `off.x` 0 / 6080 |

### 4.3 Rules of a hold
`hold_zoom_controller` keeps only the scale and the cursor position; `viewport` turns them into a place on screen with every frame.

- A hold starts only when an image is on the screen. A press on the empty background, on the error screen or on the empty screen does nothing, and an image that arrives afterwards appears in the fit view.
- A hold may start on the screen-size version. All geometry uses the original size, so the full resolution takes exactly the same place and only the sharpness changes.
- After a navigation key the previous image is still shown, and a hold starts on it. When the new image arrives during the hold, it is shown enlarged as well, with its own start scale and the current cursor position. The user still holds the button, so ending the loupe would feel like a fault.
- If the new file cannot be opened, the hold ends and the error screen appears.
- `F11` and `Alt+Enter` end the hold; a new press is needed afterwards. A repeated `F11` of a held key does nothing.
- If the window changes its size during a hold in another way, the scale stays and the place is computed again.
- After the loss of the graphics device the image is decoded again and the hold continues at the start scale.

## 5. Error Handling & Resilience (`decision-7`)
- **Decode failure:** `decodeImage` returns a typed error; the renderer shows `Cannot open: <filename>` on the background; navigation and `Esc` keep working. Out of memory is handled the same way.
- **No images:** the renderer shows `No images — Esc to exit`.
- **Folder that cannot be read:** when a folder was opened, no image follows, so the window shows `Cannot open: <folder name>` at once. When a file was opened, its image stays on screen.
- **Full resolution fails** (decoding or upload): the screen-size version stays.
- **Direct2D device lost (`D2DERR_RECREATE_TARGET`):** drop device resources, recreate them and decode the current image again, because the CPU buffer is no longer kept. After more than three losses in a row, or if the resources cannot be recreated, a message box is shown and the program exits with a non-zero code.
- **Resize / DPI / display change (`WM_SIZE`, `WM_DPICHANGED`, `WM_DISPLAYCHANGE`):** resize the render target and recompute the geometry; the render target DPI stays 96, only text sizes follow the monitor DPI.
- No exception leaves the window procedure or the worker thread function. In the worker it becomes a typed error result (`std::bad_alloc` → out of memory), and the thread goes on with the next request.
