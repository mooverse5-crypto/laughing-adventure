#!/usr/bin/env python3
"""Generate the small, baked VR settings panels without third-party packages."""
import struct
import sys
import zlib

WIDTH, HEIGHT = 1024, 384
FONT = {
    "A": ("01110", "10001", "10001", "11111", "10001", "10001", "10001"),
    "B": ("11110", "10001", "10001", "11110", "10001", "10001", "11110"),
    "C": ("01111", "10000", "10000", "10000", "10000", "10000", "01111"),
    "D": ("11110", "10001", "10001", "10001", "10001", "10001", "11110"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "F": ("11111", "10000", "10000", "11110", "10000", "10000", "10000"),
    "G": ("01111", "10000", "10000", "10111", "10001", "10001", "01111"),
    "H": ("10001", "10001", "10001", "11111", "10001", "10001", "10001"),
    "I": ("11111", "00100", "00100", "00100", "00100", "00100", "11111"),
    "J": ("00111", "00010", "00010", "00010", "00010", "10010", "01100"),
    "K": ("10001", "10010", "10100", "11000", "10100", "10010", "10001"),
    "L": ("10000", "10000", "10000", "10000", "10000", "10000", "11111"),
    "M": ("10001", "11011", "10101", "10101", "10001", "10001", "10001"),
    "N": ("10001", "11001", "10101", "10011", "10001", "10001", "10001"),
    "O": ("01110", "10001", "10001", "10001", "10001", "10001", "01110"),
    "P": ("11110", "10001", "10001", "11110", "10000", "10000", "10000"),
    "Q": ("01110", "10001", "10001", "10001", "10101", "10010", "01101"),
    "R": ("11110", "10001", "10001", "11110", "10100", "10010", "10001"),
    "S": ("01111", "10000", "10000", "01110", "00001", "00001", "11110"),
    "T": ("11111", "00100", "00100", "00100", "00100", "00100", "00100"),
    "U": ("10001", "10001", "10001", "10001", "10001", "10001", "01110"),
    "V": ("10001", "10001", "10001", "10001", "10001", "01010", "00100"),
    "W": ("10001", "10001", "10001", "10101", "10101", "10101", "01010"),
    "X": ("10001", "10001", "01010", "00100", "01010", "10001", "10001"),
    "Y": ("10001", "10001", "01010", "00100", "00100", "00100", "00100"),
    "Z": ("11111", "00001", "00010", "00100", "01000", "10000", "11111"),
    "0": ("01110", "10001", "10011", "10101", "11001", "10001", "01110"),
    "1": ("00100", "01100", "00100", "00100", "00100", "00100", "01110"),
    "/": ("00001", "00010", "00010", "00100", "01000", "01000", "10000"),
    ":": ("00000", "00100", "00100", "00000", "00100", "00100", "00000"),
}


def rect(pixels, x, y, w, h, color):
    x0, y0 = max(0, x), max(0, y)
    x1, y1 = min(WIDTH, x + w), min(HEIGHT, y + h)
    for row in range(y0, y1):
        start = (row * WIDTH + x0) * 4
        pixels[start:start + (x1 - x0) * 4] = bytes(color) * (x1 - x0)


def text(pixels, label, center_x, top, scale, color):
    width = len(label) * 6 * scale - scale
    left = center_x - width // 2
    for i, char in enumerate(label):
        glyph = FONT.get(char, ("00000",) * 7)
        for y, row in enumerate(glyph):
            for x, lit in enumerate(row):
                if lit == "1":
                    rect(pixels, left + (i * 6 + x) * scale,
                         top + y * scale, scale, scale, color)


def panel(casual, music):
    pixels = bytearray((22, 7, 20, 255)) * (WIDTH * HEIGHT)
    rect(pixels, 24, 24, WIDTH - 48, HEIGHT - 48, (53, 13, 43, 255))
    rect(pixels, 32, 32, WIDTH - 64, HEIGHT - 64, (28, 9, 28, 255))
    for y in range(45, HEIGHT - 45, 34):
        rect(pixels, 48, y, WIDTH - 96, 1, (65, 24, 52, 255))
    for x, y in ((70, 62), (920, 62), (70, 292), (920, 292)):
        rect(pixels, x, y, 13, 13, (255, 79, 158, 255))
        rect(pixels, x + 4, y + 4, 5, 5, (255, 196, 225, 255))
    text(pixels, "SETTINGS", WIDTH // 2, 52, 8, (255, 216, 236, 255))
    text(pixels, "CASUAL MODE: " + ("ON" if casual else "OFF"),
         WIDTH // 2, 143, 6, (255, 126, 187, 255))
    text(pixels, "PIANO MUSIC: " + ("ON" if music else "OFF"),
         WIDTH // 2, 223, 6, (239, 206, 227, 255))
    text(pixels, "STICK SELECT   TRIGGER TOGGLE   B/Y CLOSE",
         WIDTH // 2, 309, 3, (232, 187, 215, 255))
    return pixels


def hint():
    pixels = bytearray((22, 7, 20, 255)) * (WIDTH * HEIGHT)
    rect(pixels, 190, 110, WIDTH - 380, 164, (53, 13, 43, 255))
    rect(pixels, 198, 118, WIDTH - 396, 148, (28, 9, 28, 255))
    text(pixels, "B / Y SETTINGS", WIDTH // 2, 142, 7,
         (255, 216, 236, 255))
    text(pixels, "CASUAL MODE AND PIANO MUSIC", WIDTH // 2, 205, 4,
         (255, 126, 187, 255))
    return pixels


def main():
    output = sys.argv[1] if len(sys.argv) > 1 else "app/src/main/assets/settings.z"
    images = [panel(casual, music) for casual, music in
              ((False, False), (False, True), (True, False), (True, True))]
    images.append(hint())
    raw = bytearray(struct.pack("<i", len(images)))
    for pixels in images:
        raw.extend(struct.pack("<ii", WIDTH, HEIGHT))
        raw.extend(pixels)
    with open(output, "wb") as file:
        file.write(struct.pack("<I", len(raw)))
        file.write(zlib.compress(raw, 9))


if __name__ == "__main__":
    main()
