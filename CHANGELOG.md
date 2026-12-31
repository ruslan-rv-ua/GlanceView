# Changelog

All notable changes to **GlanceView** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Opens an image, or the first image of a folder, and shows it centered and fitted to the screen or window. JPEG, PNG, BMP, GIF (first frame), TIFF (first page) and ICO are supported; WebP, HEIC, AVIF and JPEG XL when their Windows codec is installed. Photos are shown upright according to their EXIF orientation.
- Small images keep their real size; `UpscaleSmallImages=1` enlarges them to fit.
- Transparent images are drawn over the background color.
- A message when a file or folder cannot be opened, and when there are no images to show.
- Settings file `glanceview.ini`, read from the program folder or from `%APPDATA%\GlanceView`. It can start the program in a window (`Fullscreen`), change the background color (`BackgroundColor`) and set when the resting cursor hides in fullscreen (`CursorHideSec`).
