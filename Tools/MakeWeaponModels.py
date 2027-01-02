"""Builds the low-poly weapons that the raiders hold as one .glb file.

Run it with:  python Tools/MakeWeaponModels.py
It writes Art/Weapons/SM_Weapons.glb, with one mesh for each weapon. The shapes
and the .glb writing come from MakeRaiderModels.py, but the weapons have a
palette of their own. The weapons that the raiders start with are not here: they
are the weapon parts of the raiders' own models.

Sizes are in centimetres. The hand that holds the weapon is at 0, Z is up, and
the raider faces +X. So a weapon fits every class that can use it.
"""

import os
import sys

sys.dont_write_bytecode = True  # no __pycache__ folder in Tools/
from MakeRaiderModels import Model, use_palette, write_glb

# 16 colours at most, so that the squares of the palette stay the same size.
PALETTE = {
    "steel": (150, 156, 168), "steel_dark": (96, 100, 112), "white": (232, 232, 226), "dark": (30, 26, 34),
    "wood": (130, 90, 50), "leather": (70, 44, 26), "gold": (222, 178, 60), "pale": (214, 190, 146),
    "red": (190, 44, 36), "orange": (244, 124, 32), "yellow": (255, 214, 84), "blue": (62, 112, 214),
    "ice": (130, 224, 255), "green": (70, 150, 66), "green_dk": (36, 84, 44), "purple": (132, 74, 190),
}


def sword(blade, edge, guard, pommel):
    """The size of the Greatsword."""
    m = Model()
    m.box((0, 0, -2), (4, 4, 16), "leather")
    m.box((0, 0, 8), (7, 30, 5), guard)
    m.box((0, 0, 55), (4, 14, 90), blade, top_scale=(1.0, 0.3))
    m.box((0, 0, 50), (5, 4, 74), edge, top_scale=(1.0, 0.3))            # down the middle
    m.box((0, 0, -12), (6, 6, 6), pommel)
    return m


def serrated_sword():
    m = sword("steel", "red", "steel_dark", "red")
    for k in range(6):                                                   # teeth on both sides
        for side in (-1, 1):
            m.box((0, side * (8.0 - 0.75 * k), 20 + 12 * k), (3, 5, 5), "white", rotate=(45, 0, 0))
    return m


def blazing_greatsword():
    m = sword("orange", "yellow", "dark", "red")
    for k in range(4):                                                   # flames along the blade
        for side in (-1, 1):
            m.prism((0, side * (6.5 - 0.8 * k), 18 + 18 * k + 5 * (side > 0)), 4, 17, "red", sides=4,
                    top_radius=0, rotate=(-24 * side, 0, 0))
    m.prism((0, 0, 94), 4.5, 20, "yellow", sides=4, top_radius=0)
    return m


def lightning_greatsword():
    m = sword("blue", "yellow", "steel_dark", "yellow")
    for side in (-1, 1):                                                 # a bolt down each side of the blade
        for k in range(5):
            m.box((3, side * (8.5 - 0.7 * k), 20 + 14 * k), (3, 2.5, 18), "yellow",
                  rotate=(28 if k % 2 else -28, 0, 0))
        m.prism((0, side * 14, 9), 2.5, 16, "ice", sides=4, top_radius=0, rotate=(-25 * side, 0, 0))
    m.prism((0, 0, 94), 4, 18, "ice", sides=4, top_radius=0)
    return m


def frost_greatsword():
    m = sword("ice", "white", "blue", "ice")
    for side in (-1, 1):
        for k in range(3):                                               # ice grown out of the blade
            m.prism((0, side * (5 - 0.8 * k), 20 + 22 * k + 8 * (side > 0)), 3.5, 15 - 2 * k, "white", sides=4,
                    top_radius=0, rotate=(-58 * side, 0, 0))
        m.prism((0, side * 15, 8), 3.5, 13, "ice", sides=4, top_radius=0, rotate=(-80 * side, 0, 0))
    m.prism((0, 0, 96), 4, 16, "white", sides=6, top_radius=0)
    return m


def battle_axe():
    m = Model()
    m.prism((0, 0, -30), 2.6, 88, "wood", sides=5)
    m.box((0, 0, 0), (6, 6, 14), "leather")
    m.box((0, 0, 47), (9, 7, 16), "steel_dark")
    for side in (-1, 1):                                                 # a blade on both sides, wide at the edge
        m.box((side * 11, 0, 47), (14, 4, 24), "steel")
        m.box((side * 20, 0, 47), (5, 2.5, 38), "white")
    m.prism((0, 0, 58), 3.5, 12, "steel", sides=4, top_radius=0)
    return m


def hammer(head, face, band):
    m = Model()
    m.prism((0, 0, -26), 2.8, 72, "wood", sides=5)
    m.box((0, 0, 0), (6, 6, 14), "leather")
    m.box((0, 0, 42), (30, 17, 19), head)
    for side in (-1, 1):
        m.box((side * 17, 0, 42), (6, 21, 23), face)
    m.box((0, 0, 42), (7, 18.5, 20.5), band)
    return m


def guardian_hammer():
    m = hammer("white", "gold", "blue")
    m.box((0, 0, 54), (5, 5, 5), "gold")
    for side in (-1, 1):                                                 # a small cross on each side
        m.box((0, side * 9.6, 42), (3, 1, 13), "gold")
        m.box((0, side * 9.6, 44), (9, 1, 3), "gold")
    return m


def storm_hammer():
    m = hammer("blue", "steel", "yellow")
    for side in (-1, 1):                                                 # a bolt on each side
        m.box((3, side * 9.8, 47), (3.5, 1.5, 11), "yellow", rotate=(0, 30, 0))
        m.box((-3, side * 9.8, 38), (3.5, 1.5, 11), "yellow", rotate=(0, 30, 0))
    m.prism((0, 0, 52), 4, 18, "yellow", sides=4, top_radius=0)
    m.prism((6, 0, 50), 3, 13, "ice", sides=4, top_radius=0, rotate=(0, 30, 0))
    m.prism((-6, 0, 50), 3, 13, "ice", sides=4, top_radius=0, rotate=(0, -30, 0))
    return m


def bow(limb, grip, string, length=40, thick=3.0):
    """The shape of the Longbow: a grip, two bent limbs and a string."""
    m = Model()
    m.box((0, 0, 0), (thick + 1.5, thick + 1.5, 14), grip)
    middle, joint = 6 + length / 2, 6
    for side in (-1, 1):
        m.box((0, 0, side * middle), (thick, thick, length), limb, rotate=(0, -12 * side, 0), pivot=(0, 0, side * joint))
    m.box((-0.2 * length - 1, 0, 0), (0.8, 0.8, 2 * length + 12), string)
    return m


def hunting_bow():
    m = bow("leather", "pale", "white", thick=4.5)
    for side in (-1, 1):                                                 # wrapped with cord
        m.box((-1.5, 0, side * 14), (6, 6, 4), "pale", rotate=(0, -12 * side, 0))
    return m


def farsight_bow():
    m = bow("blue", "white", "ice", length=52)
    m.box((4, 0, 10), (4, 5, 5), "ice", rotate=(0, 45, 0))              # a gem to aim with
    for side in (-1, 1):
        m.box((-11, 0, side * 57), (7, 3.5, 4), "white")
    return m


def venom_bow():
    m = bow("green_dk", "purple", "green", thick=3.6)
    for side in (-1, 1):                                                 # fangs that point forward
        for k in range(3):
            m.prism((1.0 - 2.3 * k, 0, side * (14 + 11 * k)), 2.4, 10, "green", sides=4, top_radius=0,
                    rotate=(0, 90 - 25 * side, 0))
    return m


def staff(wood, ring):
    """The size of the Staff, without its top."""
    m = Model()
    m.prism((0, 0, -56), 2.5, 160, wood, sides=5)
    m.box((0, 0, 102), (7, 7, 5), ring)
    return m


def ember_staff():
    m = staff("wood", "steel_dark")
    for side in (-1, 1):                                                 # a cage for the ember
        m.box((0, side * 6, 111), (2.5, 2.5, 18), "steel_dark")
        m.box((side * 6, 0, 111), (2.5, 2.5, 18), "steel_dark")
    m.box((0, 0, 111), (8, 8, 9), "orange", rotate=(0, 0, 45))
    m.prism((0, 0, 115), 4, 13, "yellow", sides=4, top_radius=0)
    return m


def crystal_staff():
    m = staff("pale", "white")
    m.prism((0, 0, 104), 6, 12, "ice", sides=6, top_radius=8)
    m.prism((0, 0, 116), 8, 22, "ice", sides=6, top_radius=0)
    for k in range(3):
        m.prism((0, 0, 103), 3, 20, "white", sides=4, top_radius=0, rotate=(0, 42, 120 * k))
    return m


def dragon_staff():
    m = staff("dark", "gold")
    m.box((2, 0, 113), (18, 14, 14), "red")                              # the dragon's head, looking forward
    m.box((15, 0, 110), (12, 10, 7), "red", top_scale=(0.8, 0.8))
    m.box((15, 0, 104.5), (10, 8, 3), "orange")
    for side in (-1, 1):
        m.box((8, side * 7, 116), (4, 1.5, 3), "yellow")                 # eyes
        m.prism((-4, side * 5, 118), 3, 20, "gold", sides=4, top_radius=0, rotate=(0, -40, 0))   # horns
    return m


WEAPONS = {
    "BattleAxe": battle_axe, "SerratedSword": serrated_sword, "BlazingGreatsword": blazing_greatsword,
    "LightningGreatsword": lightning_greatsword, "FrostGreatsword": frost_greatsword,
    "GuardianHammer": guardian_hammer, "StormHammer": storm_hammer,
    "HuntingBow": hunting_bow, "FarsightBow": farsight_bow, "VenomBow": venom_bow,
    "EmberStaff": ember_staff, "CrystalStaff": crystal_staff, "DragonStaff": dragon_staff,
}

if __name__ == "__main__":
    use_palette(PALETTE)
    out = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Weapons"))
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "SM_Weapons.glb")
    meshes = [(f"SM_Weapon_{name}", build().faces) for name, build in WEAPONS.items()]
    print(f"{path}: {len(meshes)} weapons, {write_glb(meshes, 'Weapons', path)} triangles")
