# Changelog

All notable changes to **GlanceView** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.1.0] - 2026-12-31

First release.

### Added
- Opens an image, or the first image of a folder, and shows it centered and fitted to the screen or window. JPEG, PNG, BMP, GIF (first frame), TIFF (first page) and ICO are supported; WebP and AVIF when their Windows codec is installed; HEIC and JPEG XL should work the same way, but have not been tested. Photos are shown upright according to their EXIF orientation.
- Press-and-hold zoom: hold the left mouse button to enlarge the image at the cursor, move the mouse to look around, release it to see the whole image again. It starts at three times the fitted size (`ZoomFactor`), or at 100% if that is larger. The wheel changes the magnification while the button is held.
- Moving through the images of the folder with the mouse wheel or the keyboard: `←`, `Backspace`, `PgUp` for the previous image, `→`, `Space`, `PgDn` for the next one, `Home` and `End` for the first and the last one. It also works when a file cannot be opened. `LoopFolder=0` stops at the ends of the folder.
- File name, position in the folder (`3 / 24`) and original size in the top left corner, and the magnification in percent while zooming. `↓` marks an image that is too large for the graphics card and is shown reduced. The `I` key shows or hides the corner, `ShowHud=0` hides it at the start.
- Program icon in Explorer, the taskbar, `Alt+Tab` and the title bar.
- Small images keep their real size; `UpscaleSmallImages=1` enlarges them to fit.
- Transparent images are drawn over the background color.
- A message when a file or folder cannot be opened, and when there are no images to show.
- Settings file `glanceview.ini`, read from the program folder, from its subfolder `config` or from `%APPDATA%\GlanceView`. It can start the program in a window (`Fullscreen`), change the background color (`BackgroundColor`) and set when the resting cursor hides in fullscreen (`CursorHideSec`).
- Installation with Scoop or as a portable zip for 64-bit Windows. The program is not signed, so Windows may show a warning at the first start of the downloaded zip version; the README explains it.

[Unreleased]: https://github.com/ruslan-rv-ua/GlanceView/compare/v0.1.0...develop
[0.1.0]: https://github.com/ruslan-rv-ua/GlanceView/releases/tag/v0.1.0
