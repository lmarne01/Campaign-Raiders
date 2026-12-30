"""Builds the low-poly goblin models as .glb files, ready to import into Unreal.

Run it with:  python Tools/MakeGoblinModels.py
It writes them into Art/Goblins/, cut into parts like the raiders. The shapes,
joints and .glb writing come from MakeRaiderModels.py, but the goblins have a
palette of their own.

They are built at the size of a raider. The Scale in their URaiderParts asset
makes them smaller in the game, and the king bigger.
"""

import os
import sys

sys.dont_write_bytecode = True  # no __pycache__ folder in Tools/
from MakeRaiderModels import WEAPON_HAND, Model, arms, legs, split_parts, use_palette, write_glb

PALETTE = {
    "skin": (112, 158, 62), "skin_dk": (78, 116, 44), "dark": (28, 24, 30), "eye": (250, 214, 60),
    "leather": (112, 72, 42), "leather_dk": (70, 45, 28), "wood": (134, 94, 54), "iron": (122, 122, 130),
    "iron_dk": (80, 80, 90), "bone": (226, 216, 184), "red": (170, 46, 38), "purple": (104, 58, 138),
    "poison": (132, 240, 84), "rust": (150, 84, 48), "rope": (186, 156, 104), "teal": (44, 132, 132),
}

HANDS = {"GoblinWarrior": (12, 27, 56), "GoblinAxeThrower": (10, 27, 56), "VoodooGoblin": (10, 27, 56),
         "GoblinKing": (12, 27, 56)}


def goblin(shirt, trousers):
    """What all goblins share: a big head, long ears and nose, bare feet."""
    m = Model()
    legs(m, trousers, boots="skin_dk")
    m.box((0, 0, 70), (22, 32, 42), shirt, top_scale=(0.95, 1.1))
    m.box((0, 0, 50), (23, 34, 6), "leather_dk")
    arms(m, "skin")
    m.box((2, 0, 113), (30, 34, 28), "skin", top_scale=(0.85, 0.8))
    m.box((18, 0, 109), (14, 6, 7), "skin_dk", top_scale=(0.6, 0.7))     # nose
    m.box((16.5, 0, 101), (3, 18, 3), "dark")                            # mouth
    for side in (-1, 1):
        m.box((16.5, 8 * side, 117), (3, 7, 5), "eye")
        m.box((18, 7 * side, 117), (1.5, 2.5, 4), "dark")
        m.box((17, 5 * side, 103), (3, 2.5, 5), "bone")                  # teeth
        m.prism((0, 14 * side, 114), 7, 34, "skin", sides=4, top_radius=0,
                rotate=(-68 * side, 0, 0))                               # ear
    return m


def warrior():
    m = goblin("rust", "leather")
    m.prism((0, 0, 124), 19, 12, "iron", sides=6, top_radius=11)         # dented helmet
    m.prism((0, 0, 135), 4, 10, "iron_dk", sides=4, top_radius=0)
    m.box((0, 24, 97), (16, 14, 8), "iron_dk")                           # one shoulder plate
    # Round shield on the left arm.
    m.part = "ArmL"
    m.prism((9, -30, 68), 21, 4, "wood", sides=8, rotate=(0, 90, 0))
    m.prism((12, -30, 68), 15, 3, "red", sides=8, rotate=(0, 90, 0))
    m.prism((14, -30, 68), 6, 5, "iron", sides=6, rotate=(0, 90, 0), top_radius=3)
    # Short, broad sword in the right hand.
    m.part = "Weapon"
    m.box((12, 27, 54), (4, 4, 14), "leather_dk")
    m.box((12, 27, 62), (6, 18, 4), "iron_dk")
    m.box((12, 27, 84), (4, 12, 40), "iron", top_scale=(1.0, 0.5))
    return m


def axe(m, x, y, z):
    """A throwing axe, held upright at this point."""
    m.box((x, y, z + 8), (4, 4, 44), "wood")
    m.box((x + 9, y, z + 24), (16, 3, 18), "iron", top_scale=(1.0, 1.0))
    m.box((x + 18, y, z + 24), (3, 3.5, 24), "iron_dk")
    m.box((x, y, z + 24), (7, 5, 10), "rope")


def axe_thrower():
    m = goblin("leather", "leather_dk")
    m.box((2, 0, 122), (29, 32, 5), "red")                               # headband
    m.box((-15, 6, 116), (3, 5, 18), "red", rotate=(12, 0, 0))
    m.box((0, 0, 131), (24, 5, 14), "dark", top_scale=(0.6, 0.6))        # crest of hair
    m.box((11.5, 0, 72), (2, 6, 46), "rope", rotate=(35, 0, 0))          # strap
    for side in (-1, 1):                                                 # spare axes on the back
        m.box((-14, 8 * side, 78), (3, 4, 46), "wood", rotate=(24 * side, 0, 0))
        m.box((-14, -4 * side, 100), (3, 16, 14), "iron", rotate=(24 * side, 0, 0))
    m.part = "Weapon"
    axe(m, 10, 27, 52)
    return m


def voodoo():
    m = goblin("skin", "purple")
    m.box((0, 0, 56), (25, 37, 16), "purple", top_scale=(0.9, 0.9))      # skirt
    for k in range(-2, 3):                                               # necklace of bones
        m.box((12, 6 * k, 86 - 5 + 2 * abs(k)), (3, 3, 8), "bone")
    m.box((19, 0, 116), (4, 30, 32), "bone", top_scale=(1.0, 0.8))       # mask
    for side in (-1, 1):
        m.box((21.3, 7 * side, 119), (1.5, 7, 7), "dark", rotate=(20 * side, 0, 0))
        m.box((21.3, 11 * side, 108), (1.5, 3, 9), "red")
    m.box((21.3, 0, 105), (1.5, 14, 3), "dark")
    for k, colour in ((-2, "teal"), (-1, "red"), (0, "poison"), (1, "red"), (2, "teal")):
        m.box((4, 6 * k, 142 - 2 * abs(k)), (3, 6, 32), colour, top_scale=(1.0, 0.4),
              rotate=(-14 * k, 0, 0), pivot=(4, 6 * k, 124))             # feathers
    # A flask of poison in the right hand.
    m.part = "Weapon"
    m.prism((10, 27, 56), 9, 12, "poison", sides=6, top_radius=7)
    m.prism((10, 27, 68), 3.5, 7, "poison", sides=6)
    m.box((10, 27, 77), (5, 5, 4), "wood")
    return m


def king():
    m = goblin("leather", "leather_dk")
    m.box((5, 0, 63), (30, 40, 34), "skin", top_scale=(0.8, 0.85))       # belly
    m.box((1, 0, 49), (32, 43, 8), "leather_dk")                         # belt
    m.box((17.5, 0, 49), (2, 10, 9), "eye")                              # gold buckle
    m.box((-14, 0, 56), (4, 44, 84), "red", top_scale=(1.0, 0.75))       # cape
    m.box((-6, 0, 96), (24, 50, 9), "bone", top_scale=(0.8, 0.8))        # fur collar
    m.prism((1, 0, 125), 18, 7, "eye", sides=8, top_radius=19)           # crown
    for k in range(8):
        m.prism((19 - 2, 0, 131), 4, 13, "eye", sides=4, top_radius=0, rotate=(0, 0, 45 * k), pivot=(1, 0, 131))
    for k in (-1, 0, 1):
        m.box((19, 0, 128.5), (2, 4, 4), "red", rotate=(0, 0, 45 * k), pivot=(1, 0, 128.5))
    for side in (-1, 1):
        m.prism((18, 9 * side, 98), 2.5, 11, "bone", sides=4, top_radius=0)   # tusks
    # A huge club in the right hand.
    m.part = "Weapon"
    m.prism((12, 27, 42), 3.5, 30, "leather_dk", sides=6)
    m.prism((12, 27, 70), 5, 58, "wood", sides=6, top_radius=14)
    m.prism((12, 27, 84), 9, 5, "iron", sides=6, top_radius=10)
    m.prism((12, 27, 112), 14, 6, "iron", sides=6, top_radius=14.5)
    for k in range(6):                                                   # spikes
        m.prism((12, 27, 102), 4, 22, "bone", sides=4, top_radius=0, rotate=(0, 90, 60 * k + 30))
    return m


GOBLINS = {"GoblinWarrior": warrior, "GoblinAxeThrower": axe_thrower, "VoodooGoblin": voodoo,
           "GoblinKing": king}

if __name__ == "__main__":
    use_palette(PALETTE)
    WEAPON_HAND.update(HANDS)
    out = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Goblins"))
    os.makedirs(out, exist_ok=True)
    for name, build in GOBLINS.items():
        path = os.path.join(out, f"SM_{name}_Parts.glb")
        print(f"{path}: {write_glb(split_parts(build(), name), name, path)} triangles")
