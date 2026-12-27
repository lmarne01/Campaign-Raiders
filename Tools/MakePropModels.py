"""Builds the low-poly rocks and trees that block hexes, as one .glb file.

Run it with:  python Tools/MakePropModels.py
It writes Art/Props/SM_Grassland_Props.glb, with one mesh for each prop. The
shapes and the .glb writing come from MakeRaiderModels.py.

Sizes are in centimetres. A prop stands on Z = 0 and must fit in a hex, which
reaches 86 cm from its middle. Higher than 130 cm would hide the hex behind it.

There are two types. Arrows fly at 78 cm, so low props are lower than 75 cm, and
tall props, which stop shots, are higher than 110 cm.
"""

import math
import os
import sys

sys.dont_write_bytecode = True  # no __pycache__ folder in Tools/
from MakeRaiderModels import Model, use_palette, write_glb

PALETTE = {
    "rock": (128, 128, 134), "rock_lt": (158, 158, 160), "rock_dk": (94, 94, 104), "moss": (92, 132, 66),
    "bark": (96, 66, 44), "bark_dk": (72, 48, 34), "wood": (196, 152, 98),
    "pine": (38, 92, 58), "pine_lt": (54, 118, 68), "leaf": (74, 128, 50), "leaf_lt": (100, 154, 62),
}


def rock():
    m = Model()
    m.prism((0, 0, -4), 58, 44, "rock", sides=7, top_radius=40, rotate=(6, -5, 0))
    m.prism((4, -4, 34), 41, 26, "rock_lt", sides=6, top_radius=20, rotate=(-8, 6, 20))
    m.prism((46, 30, -3), 20, 24, "rock_dk", sides=5, top_radius=11)
    m.prism((-10, 6, 58), 17, 5, "moss", sides=5, top_radius=13, rotate=(-8, 6, 0))
    return m


def rocks():
    m = Model()
    m.prism((-24, -14, -4), 34, 72, "rock_dk", sides=5, top_radius=14, rotate=(8, -10, 0))
    m.prism((26, 8, -4), 32, 48, "rock", sides=6, top_radius=17, rotate=(-6, 10, 30))
    m.prism((-12, 38, -3), 22, 28, "rock_lt", sides=5, top_radius=12)
    m.prism((34, -36, -2), 14, 16, "rock_dk", sides=5, top_radius=8)
    return m


def pine():
    m = Model()
    m.prism((0, 0, -2), 9, 30, "bark", sides=6, top_radius=7)
    m.prism((0, 0, 22), 46, 46, "pine", sides=7, top_radius=14)
    m.prism((0, 0, 54), 35, 40, "pine_lt", sides=7, top_radius=9, rotate=(0, 0, 25))
    m.prism((0, 0, 84), 24, 44, "pine", sides=7, top_radius=0, rotate=(0, 0, 10))
    return m


def tree():
    m = Model()
    m.prism((0, 0, -2), 12, 52, "bark", sides=6, top_radius=8, rotate=(3, 4, 0))
    m.prism((0, 0, 44), 30, 24, "leaf", sides=7, top_radius=48)
    m.prism((0, 0, 68), 48, 34, "leaf", sides=7, top_radius=30)
    m.prism((3, -3, 102), 30, 18, "leaf_lt", sides=6, top_radius=12)
    m.prism((36, 26, 48), 18, 26, "leaf_lt", sides=6, top_radius=12)
    return m


def stump():
    m = Model()
    m.prism((0, 0, -2), 34, 36, "bark", sides=8, top_radius=27)
    m.prism((0, 0, 34), 24, 1.5, "wood", sides=8)
    for k in range(4):                              # roots
        a = math.radians(90 * k + 20)
        m.box((34 * math.cos(a), 34 * math.sin(a), 4), (30, 14, 12), "bark_dk", top_scale=(0.6, 0.5), rotate=(0, 0, 90 * k + 20))
    m.prism((40, -34, -2), 15, 22, "leaf", sides=6, top_radius=8)
    return m


def pillar():
    """A standing stone, for a tall obstacle that is not a tree."""
    m = Model()
    m.prism((0, 0, -4), 40, 72, "rock_dk", sides=6, top_radius=31, rotate=(3, -3, 0))
    m.prism((3, 2, 64), 33, 54, "rock", sides=6, top_radius=17, rotate=(-5, 5, 25))
    m.prism((36, -30, -3), 20, 26, "rock_lt", sides=5, top_radius=11)
    m.prism((-34, 28, -3), 16, 18, "rock", sides=5, top_radius=9)
    m.prism((3, 2, 114), 14, 5, "moss", sides=5, top_radius=10, rotate=(-5, 5, 0))
    return m


PROPS = {"Rock": rock, "Rocks": rocks, "Stump": stump,          # low
         "Pine": pine, "Tree": tree, "Pillar": pillar}          # tall

if __name__ == "__main__":
    use_palette(PALETTE)
    out = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Props"))
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "SM_Grassland_Props.glb")
    parts = [(f"SM_Prop_{name}", build().faces) for name, build in PROPS.items()]
    print(f"{path}: {write_glb(parts, 'Props', path)} triangles")
