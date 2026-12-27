#!/usr/bin/env python3
"""Generate the game's 79-by-79 pixel-art VR loading image."""
import struct
import sys
import zlib

SIZE = 79
pixels = bytearray((22, 10, 34, 255)) * (SIZE * SIZE)


def rect(x0, y0, x1, y1, color):
    for y in range(max(0, y0), min(SIZE, y1)):
        for x in range(max(0, x0), min(SIZE, x1)):
            i = (y * SIZE + x) * 4
            pixels[i:i + 4] = bytes((*color, 255))


def circle(cx, cy, radius, color):
    for y in range(cy - radius, cy + radius + 1):
        for x in range(cx - radius, cx + radius + 1):
            if (x - cx) ** 2 + (y - cy) ** 2 <= radius ** 2:
                rect(x, y, x + 1, y + 1, color)


# Blocky dusk sky and distant stars.
for y, color in ((0, (30, 16, 57)), (12, (57, 23, 75)),
                 (24, (101, 34, 86)), (31, (137, 44, 92))):
    rect(0, y, SIZE, min(y + 8, 40), color)
for x, y in ((8, 8), (18, 17), (66, 10), (71, 24), (12, 29), (59, 18)):
    rect(x, y, x + 2, y + 2, (255, 208, 232))
circle(62, 16, 7, (255, 221, 191))
circle(65, 13, 6, (255, 192, 216))

# Manor silhouette, roof, and lit windows.
rect(18, 34, 62, 68, (43, 19, 46))
rect(21, 38, 59, 67, (102, 34, 67))
for step in range(9):
    rect(17 + step, 37 - step, 63 - step, 39 - step, (37, 17, 44))
rect(14, 36, 65, 39, (37, 17, 44))
rect(28, 28, 39, 39, (72, 26, 60))
rect(30, 25, 37, 29, (37, 17, 44))
rect(45, 31, 55, 39, (72, 26, 60))
rect(47, 27, 53, 32, (37, 17, 44))
for x, y in ((25, 44), (49, 44), (25, 55), (49, 55), (33, 33), (48, 34)):
    rect(x, y, x + 5, y + 7, (255, 207, 132))
    rect(x + 2, y, x + 3, y + 7, (255, 235, 184))
rect(35, 54, 44, 68, (39, 18, 42))
rect(38, 57, 40, 68, (255, 93, 143))

# Pink-black lawn, a path, and a little bow-shaped game marker.
rect(0, 68, SIZE, SIZE, (35, 15, 40))
rect(0, 68, SIZE, 71, (115, 35, 69))
for y, width in ((71, 20), (74, 14), (77, 8)):
    left = SIZE // 2 - width // 2
    rect(left, y, left + width, min(SIZE, y + 3), (74, 29, 54))
circle(11, 61, 5, (255, 90, 157))
rect(9, 58, 14, 64, (255, 221, 235))
rect(7, 59, 12, 63, (255, 90, 157))
rect(12, 59, 17, 63, (255, 90, 157))
rect(11, 62, 13, 67, (255, 90, 157))
for x, y in ((5, 73), (70, 72), (11, 76), (65, 77)):
    rect(x, y, x + 2, y + 3, (182, 47, 102))

output = sys.argv[1] if len(sys.argv) > 1 else "app/src/main/assets/loading.z"
raw = struct.pack("<II", SIZE, SIZE) + pixels
with open(output, "wb") as file:
    file.write(struct.pack("<I", len(raw)))
    file.write(zlib.compress(raw, 9))
