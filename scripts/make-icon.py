"""Writes src/resources/glanceview.ico from the two SVG files next to it. Needs Python 3, Pillow and
ImageMagick (magick on PATH).

The icon is part of the repository; run this only after changing the SVG files.
"""

import io
import struct
import subprocess
from pathlib import Path

from PIL import Image

RESOURCES = Path(__file__).resolve().parent.parent / "src" / "resources"
DETAILED = (RESOURCES / "glanceview.svg", 256)  # file and side of its viewBox
SIMPLE = (RESOURCES / "glanceview_small.svg", 16)

SIZES = (16, 20, 24, 32, 40, 48, 64, 256)
LARGEST_SIMPLE = 32
SMALLEST_PNG = 64  # smaller ones are plain bitmaps, which every program can read


def render(size):
    source, side = SIMPLE if size <= LARGEST_SIMPLE else DETAILED
    # 96 dpi is one pixel per SVG unit. Drawn four times larger, then reduced for smooth edges.
    command = ["magick", "-background", "none", "-density", str(96 * 4 * size / side), str(source),
               "-filter", "Box", "-resize", f"{size}x{size}!", "-depth", "8", "PNG32:-"]
    png = subprocess.run(command, check=True, capture_output=True).stdout
    return Image.open(io.BytesIO(png)).convert("RGBA")


def as_png(image):
    data = io.BytesIO()
    image.save(data, "PNG", optimize=True)
    return data.getvalue()


def as_bitmap(image):
    width, height = image.size
    # The height counts twice: the colors and the 1-bit mask, which 32-bit icons leave empty.
    header = struct.pack("<IiiHHIIiiII", 40, width, height * 2, 1, 32, 0, 0, 0, 0, 0, 0)
    colors = image.transpose(Image.Transpose.FLIP_TOP_BOTTOM).tobytes("raw", "BGRA")
    mask = bytes((width + 31) // 32 * 4 * height)
    return header + colors + mask


def main():
    entries, contents = b"", b""
    offset = 6 + 16 * len(SIZES)
    for size in SIZES:
        image = render(size)
        data = as_png(image) if size >= SMALLEST_PNG else as_bitmap(image)
        side = size % 256  # 0 stands for 256
        entries += struct.pack("<BBBBHHII", side, side, 0, 0, 1, 32, len(data),
                               offset + len(contents))
        contents += data
    icon = struct.pack("<HHH", 0, 1, len(SIZES)) + entries + contents
    (RESOURCES / "glanceview.ico").write_bytes(icon)
    print(f"glanceview.ico: {len(icon)} bytes")


if __name__ == "__main__":
    main()
