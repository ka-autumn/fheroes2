#!/usr/bin/env python3

###########################################################################
#   fheroes2: https://github.com/ihhub/fheroes2                           #
#   Copyright (C) 2026                                                    #
#                                                                         #
#   This program is free software; you can redistribute it and/or modify  #
#   it under the terms of the GNU General Public License as published by  #
#   the Free Software Foundation; either version 2 of the License, or     #
#   (at your option) any later version.                                   #
#                                                                         #
#   This program is distributed in the hope that it will be useful,       #
#   but WITHOUT ANY WARRANTY; without even the implied warranty of        #
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         #
#   GNU General Public License for more details.                          #
#                                                                         #
#   You should have received a copy of the GNU General Public License     #
#   along with this program; if not, write to the                         #
#   Free Software Foundation, Inc.,                                       #
#   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             #
###########################################################################
"""Draw placeholder images of the Samurai as 32-bit BMP files with an alpha channel.

The figures consist of simple shapes so that the direction and the movement can be told apart.
Running this script overwrites the image files, so do not run it after replacing them with real artwork.
"""

import struct
from pathlib import Path

OUTPUT_DIR = Path(__file__).resolve().parents[2] / "files" / "extension" / "samurai"

CLEAR = (0, 0, 0, 0)
# A translucent black pixel is treated as a shadow by the image loader.
SHADOW = (0, 0, 0, 128)
OUTLINE = (24, 24, 24, 255)
ARMOR = (168, 36, 36, 255)
ARMOR_DARK = (112, 24, 24, 255)
SKIN = (228, 176, 128, 255)
HELMET = (40, 48, 104, 255)
GOLD = (224, 184, 48, 255)
BLADE = (224, 232, 240, 255)
LEGS = (72, 72, 80, 255)
BACKGROUND = (120, 144, 88, 255)


class Canvas:
    def __init__(self, width, height, color=CLEAR):
        self.width = width
        self.height = height
        self.pixels = [[color] * width for _ in range(height)]

    def set(self, x, y, color):
        if 0 <= x < self.width and 0 <= y < self.height:
            self.pixels[y][x] = color

    def rect(self, left, top, width, height, color, outline=True):
        for y in range(top - outline, top + height + outline):
            for x in range(left - outline, left + width + outline):
                inside = left <= x < left + width and top <= y < top + height
                self.set(x, y, color if inside else OUTLINE)

    def ellipse(self, center_x, center_y, radius_x, radius_y, color):
        for y in range(center_y - radius_y, center_y + radius_y + 1):
            for x in range(center_x - radius_x, center_x + radius_x + 1):
                if ((x - center_x) / (radius_x + 0.5)) ** 2 + ((y - center_y) / (radius_y + 0.5)) ** 2 <= 1:
                    self.set(x, y, color)

    def line(self, start, end, color, thickness=2):
        steps = max(abs(end[0] - start[0]), abs(end[1] - start[1]), 1)
        for step in range(steps + 1):
            x = round(start[0] + (end[0] - start[0]) * step / steps)
            y = round(start[1] + (end[1] - start[1]) * step / steps)
            for dx in range(thickness):
                for dy in range(thickness):
                    self.set(x + dx, y + dy, color)

    def save(self, path):
        """Write a BITMAPV4HEADER file, which is able to describe an alpha channel."""
        data = bytearray()
        for row in reversed(self.pixels):
            for red, green, blue, alpha in row:
                data += bytes((blue, green, red, alpha))

        header_size = 108
        offset = 14 + header_size
        header = struct.pack("<IiiHHIIiiII", header_size, self.width, self.height, 1, 32, 3, len(data), 2835, 2835, 0, 0)
        header += struct.pack("<IIII", 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
        header += struct.pack("<I", 0x73524742) + bytes(48)

        path.write_bytes(b"BM" + struct.pack("<IHHI", offset + len(data), 0, 0, offset) + header + data)


def draw_figure(canvas, foot, sword, legs=(-8, 4), lean=0, bob=0, mirrored=False, shadow=True, body=True, weapon=True):
    """Draw a standing figure facing right. 'sword' is the position of the sword tip relative to the feet.
    'body' and 'weapon' (the arm with the sword) can be drawn separately."""
    foot_x, foot_y = foot
    direction = -1 if mirrored else 1

    def rect(left, top, width, height, color):
        x = foot_x + left if not mirrored else foot_x - left - width
        canvas.rect(x, foot_y + top, width, height, color)

    if body:
        if shadow:
            canvas.ellipse(foot_x + 3 * direction, foot_y - 2, 17, 4, SHADOW)

        for leg in legs:
            rect(leg, -18, 5, 17, LEGS)

        rect(-10 + lean, -40 + bob, 18, 23, ARMOR)
        rect(-10 + lean, -29 + bob, 18, 3, GOLD)
        rect(-13 + lean, -39 + bob, 5, 14, ARMOR_DARK)
        rect(-6 + lean, -52 + bob, 11, 10, SKIN)
        rect(-8 + lean, -56 + bob, 15, 5, HELMET)
        rect(lean, -61 + bob, 2, 4, GOLD)
        rect(2 + lean, -49 + bob, 2, 2, OUTLINE)

    if not weapon:
        return

    hand = (foot_x + (9 + lean) * direction, foot_y - 28 + bob)
    tip = (foot_x + sword[0] * direction, foot_y + sword[1])
    canvas.line((foot_x + (4 + lean) * direction, foot_y - 36 + bob), hand, ARMOR_DARK, 4)
    canvas.line(hand, tip, BLADE, 2)
    canvas.rect(hand[0] - 1, hand[1] - 1, 4, 4, SKIN)


def draw_fallen(canvas, foot, stage):
    foot_x, foot_y = foot

    if stage == 0:
        draw_figure(canvas, foot, (22, -6), lean=-8, bob=6)
        return

    if stage == 1:
        draw_figure(canvas, foot, (24, -2), legs=(-4, 8), lean=-12, bob=14)
        return

    flat = stage == 3
    canvas.ellipse(foot_x - 6, foot_y - 2, 26, 4, SHADOW)
    height = 6 if flat else 10
    canvas.rect(foot_x - 22, foot_y - height - 2, 22, height, ARMOR)
    canvas.rect(foot_x, foot_y - 7, 16, 5, LEGS)
    canvas.rect(foot_x - 32, foot_y - height - 1, 9, height - 1, SKIN)
    canvas.rect(foot_x - 36, foot_y - height - 2, 4, height + 1, HELMET)
    canvas.line((foot_x - 8, foot_y), (foot_x + 24, foot_y - 1), BLADE, 2)


def save_battle_images():
    foot = (50, 85)
    ready = (24, -50)

    poses = {
        # Standing.
        0: {"sword": ready},
        # Walking in place. The game moves these images forward.
        1: {"sword": ready, "legs": (-12, 8)},
        2: {"sword": ready, "legs": (-9, 5), "bob": -1},
        3: {"sword": ready, "legs": (-4, 0), "bob": -2},
        4: {"sword": ready, "legs": (7, -11)},
        5: {"sword": ready, "legs": (4, -8), "bob": -1},
        6: {"sword": ready, "legs": (-1, -3), "bob": -2},
        # Attack upwards: wind up, then strike.
        7: {"sword": (-18, -62), "lean": -3},
        8: {"sword": (30, -74), "lean": 6, "legs": (-10, 8)},
        # Attack forward.
        9: {"sword": (-24, -48), "lean": -4},
        10: {"sword": (45, -28), "lean": 7, "legs": (-11, 9)},
        # Attack downwards.
        11: {"sword": (-6, -68), "lean": -2},
        12: {"sword": (34, -1), "lean": 7, "legs": (-11, 9), "bob": 4},
        # Taking damage.
        13: {"sword": (18, -8), "lean": -7, "bob": 3},
        # Idle: raising the sword.
        18: {"sword": (14, -66)},
        19: {"sword": (2, -70), "bob": -1},
    }

    for frame_id, pose in poses.items():
        canvas = Canvas(100, 90)
        draw_figure(canvas, foot, **pose)
        canvas.save(OUTPUT_DIR / f"samurai_battle_{frame_id:03d}.bmp")

    for stage in range(4):
        canvas = Canvas(100, 90)
        draw_fallen(canvas, foot, stage)
        canvas.save(OUTPUT_DIR / f"samurai_battle_{14 + stage:03d}.bmp")


def shrink(canvas, numerator=1, denominator=2):
    result = Canvas(canvas.width * numerator // denominator, canvas.height * numerator // denominator)
    for y in range(result.height):
        for x in range(result.width):
            result.pixels[y][x] = canvas.pixels[y * denominator // numerator][x * denominator // numerator]
    return result


def save_map_images():
    sword_positions = [(24, -50), (24, -50), (22, -54), (18, -60), (14, -64), (18, -60), (22, -54), (44, -30), (44, -30)]

    for frame_id, sword in enumerate(sword_positions):
        canvas = Canvas(100, 80)
        # The first image holds the parts which don't move. The following six images hold only the moving parts, which are
        # drawn over the first one. The last two images are complete figures. The very last one is used when the attacker
        # stands on the left side.
        is_overlay = 1 <= frame_id <= 6
        draw_figure(canvas, (50, 76), sword, mirrored=frame_id == 8, body=not is_overlay, weapon=frame_id != 0)
        shrink(canvas).save(OUTPUT_DIR / f"samurai_map_{frame_id:03d}.bmp")


def save_icon_and_portrait():
    canvas = Canvas(80, 68)
    draw_figure(canvas, (30, 64), (24, -50), shadow=False)
    shrink(canvas).save(OUTPUT_DIR / "samurai_icon.bmp")

    portrait = Canvas(70, 74)
    draw_figure(portrait, (30, 70), (32, -62))
    portrait.save(OUTPUT_DIR / "samurai_portrait.bmp")


def main():
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    save_battle_images()
    save_map_images()
    save_icon_and_portrait()
    print(f"Images are saved into {OUTPUT_DIR}")


if __name__ == "__main__":
    main()
