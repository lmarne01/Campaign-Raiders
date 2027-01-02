"""Builds the low-poly models of arrows, fire and other effects as .glb files.

Run it with:  python Tools/MakeEffectModels.py
It writes them into Art/Effects/. The shapes and the .glb writing come from
MakeRaiderModels.py, but effects have a palette of their own.

Sizes are in centimetres. What flies (arrows, fire) points along +X and has its
middle at 0. What appears where an action lands stands on Z = 0.
"""

import math
import os
import sys

sys.dont_write_bytecode = True  # no __pycache__ folder in Tools/
from MakeRaiderModels import Model, use_palette, write_glb

PALETTE = {
    "white": (255, 255, 244), "yellow": (255, 222, 84), "orange": (255, 140, 34), "red": (214, 52, 36),
    "wood": (130, 90, 50), "steel": (150, 156, 168), "green": (110, 230, 110), "green_dk": (52, 160, 72),
    "gold": (255, 200, 60), "blue": (90, 160, 255), "rock": (120, 104, 88), "dust": (206, 186, 150),
}


def forward(m, x, radius, length, colour, sides=6, top_radius=0):
    """A cone or prism lying along X: its wide end at x, its tip length further."""
    pitch = 90 if length > 0 else -90
    m.prism((x, 0, 0), radius, abs(length), colour, sides=sides, top_radius=top_radius, rotate=(0, pitch, 0))


def arrow(shaft="wood", head="steel", feather="white"):
    m = Model()
    m.box((-4, 0, 0), (64, 3, 3), shaft)
    forward(m, 28, 6, 16, head, sides=4)
    m.box((-32, 0, 0), (14, 1.5, 12), feather)
    m.box((-32, 0, 0), (14, 12, 1.5), feather)
    return m


def aimed_arrow():
    m = arrow("gold", "white", "gold")
    forward(m, -40, 5, -130, "yellow", sides=4)   # a streak behind it
    return m


def firebolt():
    m = Model()
    forward(m, 6, 11, 22, "yellow")
    forward(m, 6, 13, -58, "orange")
    forward(m, 0, 16, -34, "red", sides=5)
    m.box((16, 0, 0), (10, 10, 10), "white", rotate=(45, 0, 0))
    return m


def fireball():
    m = Model()
    forward(m, -10, 27, 22, "orange", sides=7, top_radius=19)
    forward(m, 12, 19, 14, "yellow", sides=7, top_radius=8)
    forward(m, -10, 27, -30, "red", sides=7, top_radius=14)
    for k in range(4):                             # flames trailing behind
        a = math.radians(45 + 90 * k)
        y, z = 14 * math.cos(a), 14 * math.sin(a)
        m.prism((-30, y, z), 10, 40 + 12 * (k % 2), "orange" if k % 2 else "red",
                sides=4, top_radius=0, rotate=(0, -90, 0))
    return m


def spikes(m, count, tilt, radius, length, colour, turn=0.0, start=0.0, base=0.0):
    """Cones around the middle, leaning outwards by tilt degrees from upright."""
    for k in range(count):
        yaw = 360.0 * k / count + turn
        a = math.radians(yaw)
        m.prism((start * math.cos(a), start * math.sin(a), base), radius, length, colour,
                sides=4, top_radius=0, rotate=(0, tilt, yaw))


def fire_burst():
    """60 cm from the middle to the tips. The game scales it to an area."""
    m = Model()
    spikes(m, 9, 80, 12, 60, "red")
    spikes(m, 7, 58, 13, 56, "orange", turn=20)
    spikes(m, 5, 30, 12, 54, "yellow", turn=10)
    m.prism((0, 0, 0), 12, 50, "white", sides=5, top_radius=0)
    return m


def ice_burst():
    """Sharp crystals that shoot up from the ground, for one hex."""
    m = Model()
    spikes(m, 7, 62, 9, 54, "blue")
    spikes(m, 5, 32, 10, 62, "white", turn=25)
    m.prism((0, 0, 0), 11, 74, "blue", sides=4, top_radius=0)
    return m


def bolt(m, points):
    """Lightning that jumps from point to point."""
    for (x1, y1, z1), (x2, y2, z2) in zip(points, points[1:]):
        dx, dy, dz = x2 - x1, y2 - y1, z2 - z1
        flat = math.hypot(dx, dy)
        turn = (0, -math.degrees(math.atan2(dz, flat)), math.degrees(math.atan2(dy, dx)))
        middle = ((x1 + x2) / 2, (y1 + y2) / 2, (z1 + z2) / 2)
        length = math.hypot(flat, dz) + 2
        m.box(middle, (length, 5, 5), "white", rotate=turn)
        m.box(middle, (length * 0.9, 9, 2.5), "yellow", rotate=turn)


def lightning():
    """A jagged bolt along +X, 100 cm long. The game stretches it between units."""
    m = Model()
    bolt(m, [(0, 0, 0), (16, 7, 5), (30, -6, -4), (46, 5, -7), (60, -7, 6), (78, 6, 3), (100, 0, 0)])
    return m


def ice_ray():
    """A straight ray with splinters along +X, 100 cm long. Stretched like the lightning."""
    m = Model()
    m.box((50, 0, 0), (100, 5, 5), "white")
    m.box((50, 0, 0), (96, 9, 3), "blue", rotate=(45, 0, 0))
    m.box((50, 0, 0), (96, 3, 9), "blue", rotate=(45, 0, 0))
    for k in range(6):                             # splinters around it
        a = math.radians(140 * k)
        m.box((12 + 15 * k, 8 * math.cos(a), 8 * math.sin(a)), (9, 3, 3), "white" if k % 2 else "blue")
    return m


def sparks():
    """Where lightning hits: sparks around the unit."""
    m = Model()
    spikes(m, 7, 70, 5, 52, "yellow", base=30)
    spikes(m, 5, 40, 5, 56, "white", turn=30, base=30)
    spikes(m, 5, 110, 4, 36, "blue", turn=12, base=44)
    return m


def shock():
    """Rocks and dust thrown up around a heavy hit."""
    m = Model()
    spikes(m, 8, 50, 8, 34, "rock", start=26)
    spikes(m, 8, 74, 7, 40, "dust", turn=22, start=30)
    return m


def heal():
    """Plus signs around the unit, facing the battle camera, which looks along -Y."""
    m = Model()
    for x, y, z, size in ((-44, 10, 30, 24), (40, 22, 48, 28), (-34, 30, 88, 20), (44, 4, 100, 20), (0, 44, 14, 24)):
        m.box((x, y, z), (size, 4, size / 3), "white")
        m.box((x, y, z), (size / 3, 4.4, size), "white")
        m.box((x, y - 2, z), (size * 1.3, 3, size / 1.6), "green_dk")
        m.box((x, y - 2, z), (size / 1.6, 3.4, size * 1.3), "green_dk")
    return m


def shield():
    """A low ring of six shield plates around the unit."""
    m = Model()
    for k in range(6):
        yaw = 60 * k + 30
        a = math.radians(yaw)
        centre = lambda r, z: (r * math.cos(a), r * math.sin(a), z)
        m.box(centre(50, 24), (4, 34, 40), "blue", rotate=(0, 0, yaw))
        m.box(centre(50, 46), (6, 38, 5), "gold", rotate=(0, 0, yaw))
        m.box(centre(50, 26), (6.5, 5, 36), "gold", rotate=(0, 0, yaw))
    return m


def barrier():
    """A cage of lightning around the unit, with spikes that point outwards."""
    m = Model()

    def around(yaw, radius, z):
        a = math.radians(yaw)
        return (radius * math.cos(a), radius * math.sin(a), z)

    ring = [around(30 * k, 54 if k % 2 else 46, 20 if k % 2 else 10) for k in range(12)]
    bolt(m, ring + ring[:1])
    for k in range(6):                             # arcs that lean in towards the top
        yaw = 60 * k
        bolt(m, [around(yaw, 46, 10), around(yaw + 20, 53, 34), around(yaw - 2, 52, 44), around(yaw + 20, 48, 68),
                 around(yaw - 4, 42, 78), around(yaw + 14, 32, 104)])
    for k in range(6):
        yaw = 60 * k + 30
        m.prism(around(yaw, 50, 24), 7, 30, "blue", sides=4, top_radius=0, rotate=(0, 78, yaw))
    return m


def frost_armour():
    """Plates of ice around the unit, with crystals that point outwards."""
    m = Model()
    for k in range(6):
        yaw = 60 * k + 30
        a = math.radians(yaw)
        centre = lambda r, z: (r * math.cos(a), r * math.sin(a), z)
        m.prism(centre(44, 4), 16, 80, "blue", sides=4, top_radius=0, rotate=(0, 8, yaw))
        m.prism(centre(54, 4), 9, 44, "white", sides=4, top_radius=0, rotate=(0, 14, yaw + 14))
    spikes(m, 6, 62, 8, 40, "white", start=40, base=14)
    return m


def axe():
    """A goblin's throwing axe."""
    m = Model()
    m.box((0, 0, 0), (46, 4, 4), "wood")
    m.box((16, 0, -10), (18, 3.5, 18), "steel")
    m.box((16, 0, -19), (24, 4, 3), "white")
    return m


def flask():
    """A goblin's flask of poison."""
    m = Model()
    m.prism((0, 0, -12), 11, 16, "green", sides=6, top_radius=8)
    m.prism((0, 0, 4), 4, 8, "green_dk", sides=6)
    m.box((0, 0, 14), (6, 6, 5), "wood")
    return m


def poison():
    """The flask breaks: green splashes and bubbles."""
    m = Model()
    spikes(m, 9, 74, 10, 44, "green_dk")
    spikes(m, 6, 42, 9, 42, "green", turn=15)
    for x, y, z, size in ((20, 14, 44, 12), (-22, 10, 58, 9), (8, -20, 70, 8), (-10, -14, 40, 13)):
        m.box((x, y, z), (size, size, size), "green", rotate=(45, 0, 45))
    return m


EFFECTS = {"Arrow": arrow, "AimedArrow": aimed_arrow, "Firebolt": firebolt, "Fireball": fireball,
           "FireBurst": fire_burst, "IceBurst": ice_burst, "Lightning": lightning, "IceRay": ice_ray, "Sparks": sparks, "Shock": shock, "Heal": heal, "Shield": shield, "Barrier": barrier, "FrostArmour": frost_armour, "Axe": axe, "Flask": flask, "Poison": poison}

if __name__ == "__main__":
    use_palette(PALETTE)
    out = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Effects"))
    os.makedirs(out, exist_ok=True)
    for name, build in EFFECTS.items():
        path = os.path.join(out, f"SM_FX_{name}.glb")
        print(f"{path}: {write_glb([(f'SM_FX_{name}', build().faces)], 'Effects', path)} triangles")
