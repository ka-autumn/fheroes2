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
"""Draw placeholder images of the Shogun heroes and captain as 32-bit BMP files with an alpha channel.

The figures consist of simple shapes so that the direction and the movement can be told apart.
The portraits differ by color and by the number of gold marks in the corner (1 - Genjuro, 2 - Ryuzo, 3 - Tomoe, 4 - Shiranui).
Running this script overwrites the image files, so do not run it after replacing them with real artwork.
"""

import math
from pathlib import Path

from make_samurai_placeholder_images import (BLADE, CLEAR, GOLD, LEGS, OUTLINE, SHADOW, SKIN, Canvas)

OUTPUT_DIR = Path(__file__).resolve().parents[2] / "files" / "extension" / "shogun_hero"

ARMOR = (40, 84, 168, 255)
ARMOR_DARK = (24, 52, 112, 255)
HELMET = (176, 32, 32, 255)
HAIR = (32, 24, 24, 255)
CAPTAIN_ARMOR = (96, 104, 112, 255)
CAPTAIN_ARMOR_DARK = (64, 72, 80, 255)
CAPTAIN_HELMET = (48, 56, 64, 255)

# The number of images of the original resources which the engine expects.
MAP_FRAME_COUNT = 56
BATTLE_HERO_FRAME_COUNT = 20
BATTLE_CAPTAIN_FRAME_COUNT = 11

FACINGS = ["up", "up_right", "right", "down_right", "down"]

# Each hero has the color of the background of the portrait, the armor, the hair and the length of the hair.
HEROES = [
    {"name": "genjuro", "background": (96, 120, 80, 255), "armor": (40, 84, 168, 255), "hair": (32, 24, 24, 255), "long_hair": False},
    {"name": "ryuzo", "background": (120, 96, 72, 255), "armor": (40, 120, 88, 255), "hair": (96, 64, 32, 255), "long_hair": False},
    {"name": "tomoe", "background": (112, 88, 128, 255), "armor": (168, 56, 88, 255), "hair": (24, 24, 40, 255), "long_hair": True},
    {"name": "shiranui", "background": (72, 96, 128, 255), "armor": (200, 200, 208, 255), "hair": (200, 200, 216, 255), "long_hair": True},
]


def resample(canvas, width, height):
    """Resize with the nearest neighbor method. The result can be larger or smaller."""
    result = Canvas(width, height)
    for y in range(height):
        for x in range(width):
            result.pixels[y][x] = canvas.pixels[y * canvas.height // height][x * canvas.width // width]
    return result


def draw_figure(canvas, foot, facing="right", legs=(0, 0), bob=0, sword=None, lean=0, armor=ARMOR, armor_dark=ARMOR_DARK, helmet=HELMET, shadow=False):
    """Draw a standing figure. 'foot' is the bottom center of the figure and 'sword' is the position of the sword tip
    relative to the foot. The sword is not drawn if 'sword' is None."""
    foot_x, foot_y = foot
    is_profile = facing in ("up_right", "right", "down_right")
    body_x = -10 if not is_profile else -8
    body_width = 18 if not is_profile else 14

    if shadow:
        canvas.ellipse(foot_x, foot_y - 2, 14, 3, SHADOW)

    leg_x = (-8, 3) if not is_profile else (-5, 1)
    for index, leg in enumerate(legs[:2] if len(legs) > 1 else (legs[0], legs[0])):
        canvas.rect(foot_x + leg_x[index] + leg, foot_y - 18, 5, 17, LEGS)

    canvas.rect(foot_x + body_x + lean, foot_y - 40 + bob, body_width, 23, armor)
    canvas.rect(foot_x + body_x + lean, foot_y - 29 + bob, body_width, 3, GOLD)
    if not is_profile:
        canvas.rect(foot_x - 13 + lean, foot_y - 39 + bob, 5, 14, armor_dark)
        canvas.rect(foot_x + 8 + lean, foot_y - 39 + bob, 5, 14, armor_dark)
    else:
        canvas.rect(foot_x - 2 + lean, foot_y - 38 + bob, 6, 13, armor_dark)

    head_x = foot_x - 6 + lean + (2 if is_profile else 0)
    canvas.rect(head_x, foot_y - 52 + bob, 11, 10, HAIR if facing == "up" else SKIN)
    canvas.rect(head_x - 2, foot_y - 56 + bob, 15, 5, helmet)
    canvas.rect(head_x + 4, foot_y - 62 + bob, 2, 5, GOLD)

    if facing == "down":
        canvas.rect(head_x + 2, foot_y - 49 + bob, 2, 2, OUTLINE)
        canvas.rect(head_x + 7, foot_y - 49 + bob, 2, 2, OUTLINE)
    elif facing == "down_right":
        canvas.rect(head_x + 5, foot_y - 49 + bob, 2, 2, OUTLINE)
        canvas.rect(head_x + 9, foot_y - 49 + bob, 2, 2, OUTLINE)
    elif facing == "right":
        canvas.rect(head_x + 8, foot_y - 49 + bob, 2, 2, OUTLINE)
    elif facing == "up_right":
        canvas.rect(head_x + 9, foot_y - 49 + bob, 2, 2, OUTLINE)

    if sword is None:
        return

    if facing == "down":
        hand = (foot_x - 14 + lean, foot_y - 28 + bob)
        tip = (foot_x - 14 + sword[0] // 3, foot_y + sword[1])
    elif facing == "up":
        hand = (foot_x + 12 + lean, foot_y - 28 + bob)
        tip = (foot_x + 12 + sword[0] // 3, foot_y + sword[1])
    else:
        hand = (foot_x + 6 + lean, foot_y - 28 + bob)
        tip = (foot_x + sword[0], foot_y + sword[1])

    canvas.line((foot_x + lean, foot_y - 36 + bob), hand, armor_dark, 4)
    canvas.line(hand, tip, BLADE, 2)
    canvas.rect(hand[0] - 1, hand[1] - 1, 4, 4, SKIN)


def save_map_images():
    ready = (22, -46)
    number = 0
    for facing in FACINGS:
        for phase in range(9):
            swing = round(5 * math.sin(2 * math.pi * phase / 9))
            canvas = Canvas(48, 66)
            draw_figure(canvas, (24, 64), facing, legs=(swing, -swing), bob=-1 if phase in (2, 3, 6, 7) else 0, sword=ready)
            resample(canvas, 40, 55).save(OUTPUT_DIR / f"shogun_hero_map_{number:03d}.bmp")
            number += 1

    # The frames of turning around.
    for index in range(MAP_FRAME_COUNT - number):
        canvas = Canvas(48, 66)
        draw_figure(canvas, (24, 64), FACINGS[index % len(FACINGS)], sword=ready)
        resample(canvas, 40, 55).save(OUTPUT_DIR / f"shogun_hero_map_{number:03d}.bmp")
        number += 1


def save_battle_hero_images():
    ready = (22, -46)
    # The indices of the frames correspond to the ones in the original resources: 1 is standing, 2-5 are sorrow,
    # 6-9 are joy, 10-11 are the spell on all units, 12-13 are the spell on a unit above, 14 is the spell on a unit below,
    # 15-17 and 18-19 are idle animations.
    poses = {
        1: {"sword": ready},
        2: {"sword": (16, -30), "lean": -1, "bob": 1},
        3: {"sword": (12, -16), "lean": -2, "bob": 2},
        4: {"sword": (8, -4), "lean": -3, "bob": 3},
        5: {"sword": (12, -16), "lean": -2, "bob": 2},
        6: {"sword": (18, -56)},
        7: {"sword": (14, -62)},
        8: {"sword": (8, -66)},
        9: {"sword": (14, -62)},
        10: {"sword": (26, -42), "lean": 2},
        11: {"sword": (30, -48), "lean": 3},
        12: {"sword": (18, -62), "lean": 1},
        13: {"sword": (14, -70), "lean": 1},
        14: {"sword": (26, -14), "lean": 2, "bob": 2},
        15: {"sword": (22, -44), "bob": -1},
        16: {"sword": (21, -42), "bob": -1, "lean": 1},
        17: {"sword": (22, -44)},
        18: {"sword": (16, -54)},
        19: {"sword": (6, -58)},
    }

    for index, pose in poses.items():
        canvas = Canvas(37, 70)
        draw_figure(canvas, (18, 69), "right", shadow=True, **pose)
        resample(canvas, 59, 112).save(OUTPUT_DIR / f"shogun_hero_battle_{index:03d}.bmp")


def save_battle_captain_images():
    colors = {"armor": CAPTAIN_ARMOR, "armor_dark": CAPTAIN_ARMOR_DARK, "helmet": CAPTAIN_HELMET}
    # 1 is standing and joy, 2-4 are the spell on all units, 5-6 are the spell on a unit above, 7 is the spell on a unit below,
    # 8-9 and 10 are idle animations.
    poses = {
        1: {"sword": (14, -50)},
        2: {"sword": (16, -40), "lean": 1},
        3: {"sword": (18, -58), "lean": 1},
        4: {"sword": (14, -30), "lean": 2},
        5: {"sword": (12, -44), "bob": 1},
        6: {"sword": (14, -34), "bob": 1},
        7: {"sword": (14, -24), "bob": 2},
        8: {"sword": (12, -60)},
        9: {"sword": (10, -64), "lean": 1},
        10: {"sword": (14, -50), "bob": -1},
    }

    for index, pose in poses.items():
        canvas = Canvas(24, 64)
        draw_figure(canvas, (12, 63), "down_right", legs=(0, 0), shadow=True, **colors, **pose)
        resample(canvas, 38, 102).save(OUTPUT_DIR / f"shogun_captain_battle_{index:03d}.bmp")


def draw_bust(canvas, hero, mark_count):
    width, height = canvas.width, canvas.height
    for y in range(height):
        shade = 1 - 0.25 * y / height
        for x in range(width):
            red, green, blue, alpha = hero["background"]
            canvas.set(x, y, (int(red * shade), int(green * shade), int(blue * shade), alpha))

    center = width // 2
    if hero["long_hair"]:
        canvas.rect(center - 22, 30, 44, 56, hero["hair"], outline=False)
    canvas.rect(center - 26, height - 36, 52, 36, hero["armor"], outline=False)
    canvas.rect(center - 26, height - 36, 52, 4, GOLD, outline=False)
    canvas.ellipse(center, 36, 15, 19, SKIN)
    canvas.rect(center - 18, 8, 36, 12, HELMET, outline=False)
    canvas.rect(center - 2, 0, 4, 10, GOLD, outline=False)
    canvas.rect(center - 20, 18, 40, 6, hero["hair"], outline=False)
    canvas.rect(center - 8, 34, 4, 3, OUTLINE, outline=False)
    canvas.rect(center + 4, 34, 4, 3, OUTLINE, outline=False)
    canvas.rect(center - 4, 46, 8, 2, (160, 64, 56, 255), outline=False)

    for mark in range(mark_count):
        canvas.rect(4 + mark * 7, 4, 5, 5, GOLD)


def save_portraits():
    for number, hero in enumerate(HEROES, start=1):
        portrait = Canvas(101, 93)
        draw_bust(portrait, hero, number)
        portrait.save(OUTPUT_DIR / f"shogun_hero_portrait_{hero['name']}.bmp")

        small = Canvas(101, 93)
        draw_bust(small, hero, number)
        resample(small, 30, 22).save(OUTPUT_DIR / f"shogun_hero_icon_{hero['name']}.bmp")


def save_captain_portraits():
    captain = {"name": "captain", "background": (88, 96, 104, 255), "armor": CAPTAIN_ARMOR, "hair": CAPTAIN_HELMET, "long_hair": False}

    portrait = Canvas(101, 93)
    draw_bust(portrait, captain, 0)
    portrait.save(OUTPUT_DIR / "shogun_captain_portrait.bmp")

    small = Canvas(101, 93)
    draw_bust(small, captain, 0)
    resample(small, 30, 22).save(OUTPUT_DIR / "shogun_captain_icon.bmp")


def save_layout():
    # The foot positions are the pixel positions inside the images, at which the bottom center of a figure is located.
    text = """# The positions inside the images, at which the feet of the figures are located.
# The engine places the images so that these positions match the origin used by the renderer.
map_foot 20 53
battle_hero_foot 29 110
battle_captain_foot 19 100
"""
    (OUTPUT_DIR / "shogun_hero_layout.txt").write_text(text, encoding="utf-8", newline="\n")


def main():
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    save_map_images()
    save_battle_hero_images()
    save_battle_captain_images()
    save_portraits()
    save_captain_portraits()
    save_layout()
    print(f"Images are saved into {OUTPUT_DIR}")


if __name__ == "__main__":
    main()
