"""Draws the placeholder background of the events: a big, dark question mark.

Run it with:  python Tools/MakeEventPicture.py
It writes Art/Events/T_Event_Placeholder.png. It only needs plain Python 3.
"""

import os

from MakeIcons import ICONS, write_png

WIDTH, HEIGHT = 320, 180
SCALE = 7            # pixels per pixel of the icon
LEFT, TOP = 104, 4   # the corner of the question mark

mark = ICONS["Event"].strip("\n").split("\n")


def colour(x, y):
    column, row = (x - LEFT) // SCALE, (y - TOP) // SCALE
    if 0 <= column < 16 and 0 <= row < 16 and mark[row][column] != ".":
        return (92, 82, 112)
    # Darker towards the bottom, in steps, with a checked edge between them.
    step = (y + (6 if (x + y) % 2 else 0)) // 30
    return (56 - 6 * step, 50 - 6 * step, 72 - 7 * step)


if __name__ == "__main__":
    out = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Events"))
    os.makedirs(out, exist_ok=True)
    write_png([b"".join(bytes(colour(x, y) + (255,)) for x in range(WIDTH)) for y in range(HEIGHT)],
              os.path.join(out, "T_Event_Placeholder.png"))
    print("T_Event_Placeholder.png")
