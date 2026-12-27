"""Draws the campaign map: ink on an old, torn parchment.

Run it with:  python Tools/MakeCampaignMap.py
It writes Art/Campaign/T_CampaignMap.png, 320 x 180 pixels. It only needs plain
Python 3. The drawing is always the same, because the random numbers have a seed.

The game cuts the map along its folds, three down and one across, and puts the
battle's button on the clearing at CLEARING. Both are also in
Campaign/CampaignMapWidget.cpp, so change them together.
"""

import math
import os
import random
import sys

sys.dont_write_bytecode = True  # no __pycache__ folder in Tools/
from MakeIcons import write_png

WIDTH, HEIGHT = 320, 180
FOLDS_X, FOLD_Y = (80, 160, 240), 90
CLEARING = (124, 62)
INK, RED = (62, 40, 28), (142, 42, 30)
# From burnt to clean, so that the paper has few colours.
PAPER = [(74, 48, 30), (112, 78, 46), (146, 108, 66), (172, 134, 86), (190, 154, 102), (204, 170, 118), (214, 184, 134)]

rng = random.Random(7)


def make_noise(cell):
    """Smooth random values from 0 to 1. A bigger cell gives bigger blotches."""
    grid = [[rng.random() for _ in range(WIDTH // cell + 3)] for _ in range(HEIGHT // cell + 3)]

    def value(x, y):
        gx, gy = x / cell, y / cell
        i, j = int(gx), int(gy)
        u, v = (t * t * (3 - 2 * t) for t in (gx - i, gy - j))
        top = grid[j][i] * (1 - u) + grid[j][i + 1] * u
        low = grid[j + 1][i] * (1 - u) + grid[j + 1][i + 1] * u
        return top * (1 - v) + low * v
    return value


def paper():
    """The colour of every pixel, or None where the paper is torn away."""
    big, middle, small, tear = make_noise(40), make_noise(13), make_noise(4), make_noise(7)
    picture = []
    for y in range(HEIGHT):
        row = []
        for x in range(WIDTH):
            edge = min(x, y, WIDTH - 1 - x, HEIGHT - 1 - y) - 9 * tear(x, y) - 2 * small(x, y)
            if edge < 0:
                row.append(None)
                continue
            light = 2.6 + 2.6 * big(x, y) + 1.4 * middle(x, y) + 0.8 * small(x, y)
            light -= max(0.0, 3.4 - edge * 0.42)                     # darker near the edges
            ring = abs(math.hypot(x - 262, y - 136) - 17)            # a cup stood here
            light -= 1.1 if ring < 1.3 and small(x, y) > 0.3 else 0
            fold = min([abs(x - f) for f in FOLDS_X] + [abs(y - FOLD_Y)])
            light += (-1.4 if fold < 1 else 0.7 if fold < 2 else 0)  # worn creases
            level = int(light + (0.25 if (x + y) % 2 else -0.25))    # a dotted step between two colours
            row.append(PAPER[max(0, min(len(PAPER) - 1, level))])
        picture.append(row)
    for fx in FOLDS_X:                                               # small holes where folds cross
        for dx, dy in ((0, 0), (1, 0), (0, 1), (-1, 0), (0, -1), (1, 1)):
            if rng.random() < 0.75:
                picture[FOLD_Y + dy][fx + dx] = None
    return picture


class Pen:
    def __init__(self, picture):
        self.picture = picture

    def dot(self, x, y, colour=INK):
        x, y = int(round(x)), int(round(y))
        if 0 <= x < WIDTH and 0 <= y < HEIGHT and self.picture[y][x]:
            old = self.picture[y][x]
            fade = 0.18 + 0.22 * rng.random()                        # old ink is uneven
            self.picture[y][x] = tuple(int(c * (1 - fade) + o * fade) for c, o in zip(colour, old))

    def line(self, points, colour=INK, dash=None):
        step = 0
        for (x0, y0), (x1, y1) in zip(points, points[1:]):
            n = max(1, int(max(abs(x1 - x0), abs(y1 - y0))))
            for k in range(n):
                if not dash or step % (dash[0] + dash[1]) < dash[0]:
                    self.dot(x0 + (x1 - x0) * k / n, y0 + (y1 - y0) * k / n, colour)
                step += 1

    def mountain(self, x, y, size):
        self.line([(x - size, y), (x - size * 0.3, y - size * 0.8), (x, y - size * 1.2), (x + size * 0.4, y - size * 0.6), (x + size, y)])
        for k in range(1, 4):                                        # shade on its right side
            self.line([(x + size * 0.22 * k, y - size * (1.1 - 0.3 * k)), (x + size * 0.22 * k - 1, y - size * 0.1)])

    def tree(self, x, y):
        self.line([(x, y), (x, y - 3)])
        for dy, half in ((-3, 3), (-4, 2), (-5, 2), (-6, 1), (-7, 1), (-8, 0)):
            self.dot(x - half, y + dy), self.dot(x + half, y + dy)
        self.line([(x - 3, y - 3), (x + 4, y - 3)])

    def wave(self, x, y):
        for dx, dy in ((0, 0), (1, -1), (2, -1), (3, 0), (4, 0), (5, -1), (6, -1), (7, 0)):
            self.dot(x + dx, y + dy)


def coast():
    """The shore, from the top edge to the bottom edge."""
    return [(232 + 16 * math.sin(y / 23) + 7 * math.sin(y / 8 + 1) + 3 * math.sin(y / 3.1), y) for y in range(12, 170, 2)]


def draw(pen):
    # Border
    for inset in (14, 17):
        pen.line([(inset, inset), (WIDTH - 1 - inset, inset), (WIDTH - 1 - inset, HEIGHT - 1 - inset), (inset, HEIGHT - 1 - inset), (inset, inset)])

    # The sea on the right
    shore = [p for p in coast() if 18 < p[1] < HEIGHT - 18]
    pen.line(shore)
    pen.line([(x + 4, y) for x, y in shore], dash=(3, 3))
    for x, y in ((262, 40), (280, 52), (266, 66), (286, 82), (262, 100), (284, 112), (290, 34), (274, 90)):
        pen.wave(x, y)

    # Mountains in the north west, forests, hills in the south
    for x, y, size in ((40, 50, 11), (56, 44, 13), (74, 50, 10), (48, 62, 9), (66, 63, 11), (34, 70, 8)):
        pen.mountain(x, y, size)
    for x, y in ((170, 40), (178, 36), (186, 42), (174, 50), (183, 53), (193, 48), (199, 38), (168, 58), (191, 60),
                 (44, 118), (52, 124), (60, 116), (50, 134), (64, 130), (72, 122), (40, 130)):
        pen.tree(x, y)
    for x, y in ((120, 142), (134, 146), (148, 140), (108, 150), (190, 146), (204, 150)):
        pen.line([(x - 7, y), (x - 4, y - 4), (x, y - 5), (x + 4, y - 4), (x + 7, y)])

    # A river from the mountains to the sea
    river = [(76, 56), (86, 72), (100, 84), (118, 96), (138, 102), (156, 112), (176, 112), (196, 122), (215, 122)]
    pen.line(river)
    pen.line([(x + 1, y + 3) for x, y in river])

    # The way there, in red
    pen.line([(28, 148), (44, 146), (62, 142), (82, 130), (90, 112), (98, 98), (106, 84), (112, 74)], RED, dash=(4, 3))

    # A compass
    cx, cy = 196, 88
    for k in range(8):
        a = math.radians(45 * k)
        long = 11 if k % 2 == 0 else 5
        pen.line([(cx, cy), (cx + long * math.sin(a), cy - long * math.cos(a))], RED if k == 0 else INK)
    for k in range(40):
        a = 2 * math.pi * k / 40
        pen.dot(cx + 7 * math.cos(a), cy + 7 * math.sin(a))
    pen.line([(cx - 2, cy - 14), (cx - 2, cy - 19)]), pen.line([(cx + 2, cy - 14), (cx + 2, cy - 19)])
    pen.line([(cx - 2, cy - 18), (cx + 2, cy - 14)])

    # A ring around the battle
    for k in range(90):
        a = 2 * math.pi * k / 90
        if k % 9 < 7:
            pen.dot(CLEARING[0] + 15 * math.cos(a), CLEARING[1] + 14 * math.sin(a), RED)


if __name__ == "__main__":
    picture = paper()
    draw(Pen(picture))
    rows = [b"".join(bytes(c + (255,)) if c else bytes(4) for c in row) for row in picture]
    out = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Campaign"))
    os.makedirs(out, exist_ok=True)
    write_png(rows, os.path.join(out, "T_CampaignMap.png"))
    print(os.path.join(out, "T_CampaignMap.png"))
