"""Writes the image fixtures in tests/data. Needs Python 3 and Pillow.

The files are part of the repository; run this only to change them.
"""

import struct
from pathlib import Path

from PIL import Image

DATA = Path(__file__).resolve().parent.parent / "tests" / "data"

RED, GREEN, BLUE, WHITE = (255, 0, 0), (0, 255, 0), (0, 0, 255), (255, 255, 255)

# What has to be done to the upright picture to store it with an EXIF orientation.
STORE = {
    1: None,
    2: Image.Transpose.FLIP_LEFT_RIGHT,
    3: Image.Transpose.ROTATE_180,
    4: Image.Transpose.FLIP_TOP_BOTTOM,
    5: Image.Transpose.TRANSPOSE,
    6: Image.Transpose.ROTATE_90,
    7: Image.Transpose.TRANSVERSE,
    8: Image.Transpose.ROTATE_270,
}


def quarters():
    """96x64: red and green above blue and white."""
    image = Image.new("RGB", (96, 64), RED)
    image.paste(GREEN, (48, 0, 96, 32))
    image.paste(BLUE, (0, 32, 48, 64))
    image.paste(WHITE, (48, 32, 96, 64))
    return image


def save_jpeg(image, name, orientation=None):
    exif = Image.Exif()
    if orientation is not None:
        exif[274] = orientation
    image.save(DATA / name, quality=95, subsampling=0, exif=exif)


def main():
    DATA.mkdir(parents=True, exist_ok=True)

    for orientation, transpose in STORE.items():
        image = quarters()
        if transpose is not None:
            image = image.transpose(transpose)
        save_jpeg(image, f"orientation_{orientation}.jpg", orientation)

    save_jpeg(quarters(), "фото.jpg")

    # Black with a white band on the right and at the bottom. The side is not a multiple of 2, 4 or 8,
    # so a picture reduced by the JPEG codec covers a little more than the image.
    odd = Image.new("RGB", (153, 153), WHITE)
    odd.paste((0, 0, 0), (0, 0, 135, 135))
    save_jpeg(odd, "odd_size.jpg")

    # The header is intact, but the picture data never starts.
    whole = (DATA / "orientation_1.jpg").read_bytes()
    (DATA / "corrupt.jpg").write_bytes(whole[: whole.index(b"\xff\xc4")])

    # Left to right: opaque red, half transparent red, fully transparent.
    alpha = Image.new("RGBA", (12, 4), (255, 0, 0, 255))
    alpha.paste((255, 0, 0, 128), (4, 0, 8, 4))
    alpha.paste((255, 0, 0, 0), (8, 0, 12, 4))
    alpha.save(DATA / "alpha.png")

    # A green 8x6 frame at (10, 4) on a 32x16 screen: patch the header of a plain 8x6 GIF.
    path = DATA / "partial_frame.gif"
    Image.new("RGB", (8, 6), GREEN).quantize(2).save(path)
    gif = bytearray(path.read_bytes())
    gif[6:10] = struct.pack("<HH", 32, 16)
    descriptor = gif.index(b"\x2c" + struct.pack("<HHHH", 0, 0, 8, 6))
    gif[descriptor + 1 : descriptor + 5] = struct.pack("<HH", 10, 4)
    path.write_bytes(gif)

    # The small picture comes first and has another color.
    Image.new("RGBA", (32, 32), BLUE + (255,)).save(
        DATA / "two_sizes.ico",
        sizes=[(16, 16), (32, 32)],
        append_images=[Image.new("RGBA", (16, 16), RED + (255,))],
    )


if __name__ == "__main__":
    main()
