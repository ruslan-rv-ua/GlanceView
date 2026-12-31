# GlanceView

Fast, lightweight, open-source image viewer for Windows, inspired by **FastStone MaxView**.

## Highlights
- **Quick start:** no splash screen and no background process. On the developer's PC (Core i5-14500, Windows 11) the window appears in about 40 ms and a 12-megapixel JPEG in about 110 ms.
- **Press-and-hold zoom:** hold the left mouse button to enlarge the photo at the cursor at once, move the mouse to look around, release to see the whole photo again.
- **Nothing in the way:** opens in fullscreen without panels or toolbars, `Esc` closes it at once, `F11` switches to a window.
- **Portable:** one `.exe` of less than 500 KB that needs no other libraries and an optional settings file.

## Installation
GlanceView needs 64-bit Windows. It is developed and tested on Windows 11. It is meant to run on Windows 10 too, but nobody has tried that yet.

### With Scoop
[Scoop](https://scoop.sh) installs programs from the command line and updates them.

```powershell
scoop bucket add ruslan-rv-ua https://github.com/ruslan-rv-ua/scoop-bucket
scoop install ruslan-rv-ua/glanceview
```

This adds the command `glanceview` and a shortcut in the Start menu. Later, `scoop update` followed by `scoop update glanceview` installs a new version. Close GlanceView before that.

Put your settings into `glanceview.ini` in the `config` folder of the program; `scoop prefix glanceview` shows where the program is. Scoop keeps this folder when it updates the program, and also when you uninstall it, unless you add `--purge`.

### As a portable zip
1. Download `GlanceView-<version>-x64.zip` from the [releases page](https://github.com/ruslan-rv-ua/GlanceView/releases/latest).
2. Unpack it into any folder and start `GlanceView.exe` with an image or a folder (see [Usage](#usage)).

To update, replace the files with those of the new version. To remove the program, delete the folder, and also `%APPDATA%\GlanceView` if it exists: your settings may be there (see [Settings](#settings)).

**Windows will probably warn you.** GlanceView is not signed with a paid certificate, so Windows does not know its publisher. At the first start of the downloaded program SmartScreen shows "Windows protected your PC" and names an unknown publisher. The warning concerns the missing signature and the small number of downloads; it does not mean that something harmful was found. If the zip comes from the releases page above and you trust it, choose **More info**, then **Run anyway**. This applies to this one file; leave SmartScreen itself on. Smart App Control in Windows 11, if it is on, can block unsigned programs without offering this choice.

To check that the download is complete and unchanged, compare its SHA-256 with the `.sha256` file on the releases page:

```powershell
Get-FileHash .\GlanceView-0.1.0-x64.zip
```

## Usage
```powershell
GlanceView.exe "C:\Photos\sunset.jpg"
GlanceView.exe "C:\Photos"
```

With Scoop the command is `glanceview`. In Explorer you can drop an image or a folder onto `GlanceView.exe`, or choose the program under **Open with**. Started without a file, it only shows that there are no images.

A folder opens with its first image. An opened file is shown together with the other images of its folder, in the order of Explorer sorted by name.

| Input | Action |
|---|---|
| Wheel up, `←`, `Backspace`, `PgUp` | previous image |
| Wheel down, `→`, `Space`, `PgDn` | next image |
| `Home` / `End` | first / last image |
| hold the left mouse button | enlarge the image at the cursor; move to look around, release to see the whole image again |
| wheel while holding | change the magnification |
| `I` | show or hide the details in the corner; remembered for the next start |
| `F11`, `Alt+Enter` | switch between fullscreen and a window; remembered for the next start |
| `Esc` | close the program |

After the last image comes the first one again, unless `LoopFolder=0` is set. While a key is held, large photos are skipped, and the one where you stop is shown.

**Press-and-hold zoom** starts at three times the size that fits the screen (`ZoomFactor`), or at 100% if that is larger, so a large photo shows its real pixels at once. Moving the cursor across the image reaches all its edges and corners. The wheel changes the magnification between 1.5 and 10 times the fitted size, for very large images up to 100%. The next press starts at `ZoomFactor` again.

**The corner** at the top left shows the file name, the position in the folder and the original size of the image, for example `3 / 24  ·  4000×3000`, and while you zoom also the magnification: `100%` means real pixels. `↓` after the size means that the image is too large for the graphics card and is shown reduced. `I` hides the corner and brings it back.

- **Formats:** JPEG, PNG, BMP, GIF (first frame), TIFF (first page) and ICO. WebP and AVIF work when the Windows codec for them is installed. HEIC and JPEG XL should work the same way, but have not been tested.
- Photos are turned upright by their EXIF orientation. Transparent parts show the background color.
- Small images keep their real size unless `UpscaleSmallImages=1` is set.
- Images with a side above the limit of the graphics card (usually 16384 pixels) are shown reduced.

## Settings
GlanceView works without any settings file and remembers two choices by itself: the details in the corner (`I`) and fullscreen or a window (`F11`). To change anything else, create a text file named `glanceview.ini` in UTF-8 in one of these places. The first file found is used, the others are ignored:

1. next to `GlanceView.exe`
2. in a folder named `config` next to `GlanceView.exe` (the right place with Scoop)
3. in `%APPDATA%\GlanceView\`

What you change in the file applies at the next start.

```ini
[Viewer]
; a comment is a line of its own
Fullscreen=0
BackgroundColor=#202020
```

| Key | Values | Default | Meaning |
|---|---|---|---|
| `ZoomFactor` | `1.5` – `10.0` | `3.0` | magnification at the start of the press-and-hold zoom, relative to the image fitted to the screen |
| `LoopFolder` | `0`, `1` | `1` | after the last image, continue with the first one |
| `ShowHud` | `0`, `1` | `1` | show the file name and other details in the corner; `I` changes it |
| `Fullscreen` | `0`, `1` | `1` | start in fullscreen (`1`) or in a window (`0`); `F11` changes it |
| `BackgroundColor` | `#RRGGBB` | `#101010` | color around the image |
| `UpscaleSmallImages` | `0`, `1` | `0` | enlarge small images to fit the screen |
| `CursorHideSec` | `0` – `60` | `2.5` | seconds until the resting cursor hides in fullscreen; `0` = never |

Decimal numbers use a dot. For a wrong value the default of that key is used. Text after a value, such as `ShowHud=0 ; my note`, makes the value wrong, and it is removed when GlanceView writes that key.

GlanceView itself writes only `ShowHud` and `Fullscreen`, at the moment you press the key. Everything else in the file stays as you wrote it. If there is no file yet, it creates one: in the `config` folder if there is one, otherwise in `%APPDATA%\GlanceView\`. To keep the settings of the portable version together with the program, create an empty folder named `config` next to `GlanceView.exe`.

If GlanceView cannot write the file, it does not remember the choice and shows no message. So you can make the file read-only if every start should be the same.

## Project Documentation
- Product Requirements: [backlog/docs/GlanceView-PRD.md](backlog/docs/GlanceView-PRD.md)
- Architecture: [backlog/docs/GlanceView-Architecture.md](backlog/docs/GlanceView-Architecture.md)
- Build guide: [backlog/docs/GlanceView-Build-Guide.md](backlog/docs/GlanceView-Build-Guide.md)
- Decisions (ADRs): `backlog/decisions/`
- Roadmap & Tasks: `backlog/tasks/` (`backlog browser`)

## License
[MIT](LICENSE)
