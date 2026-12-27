"""Builds the low-poly raider models as .glb files, ready to import into Unreal.

Run it with:  python Tools/MakeRaiderModels.py
It writes two files per class into Art/Raiders/: SM_<Class>.glb is the whole
figure, and SM_<Class>_Parts.glb is the same figure cut into parts that the game
moves to animate it (body, arms, legs, weapon). It only needs plain Python 3.

Each model is put together from simple shapes (boxes and prisms) with flat
colours, for a retro, PS1-like look. Sizes are in centimetres, using Unreal's
axes: X is forward, Y is right, Z is up. The feet stand on Z = 0, and every
model faces +X.

All colours come from one small palette texture (PALETTE below). Every face
points at the middle of one palette square, so each face has a single flat
colour.
"""

import json
import math
import os
import struct
import zlib

# --- Palette -----------------------------------------------------------------

PALETTE = {
    "skin":       (224, 172, 128),
    "dark":       (30, 26, 34),      # eyes, visor slits, boots
    "steel":      (150, 156, 168),
    "steel_dark": (96, 100, 112),
    "leather":    (110, 70, 40),
    "leather_dk": (70, 44, 26),
    "wood":       (130, 90, 50),
    "purple":     (88, 52, 140),
    "purple_dk":  (58, 34, 96),
    "gold":       (222, 178, 60),
    "white":      (232, 232, 226),
    "green":      (64, 112, 56),
    "green_dk":   (40, 72, 38),
    "gem":        (120, 220, 255),
    "plate":      (214, 216, 222),   # Paladin's light armour
    "beard":      (200, 200, 196),
}

CELL = 8                             # pixels per palette square
COLUMNS = 4
ROWS = math.ceil(len(PALETTE) / COLUMNS)
NAMES = list(PALETTE)


def use_palette(colours):
    """Uses other colours for everything made after this call."""
    global PALETTE, NAMES, ROWS
    PALETTE, NAMES, ROWS = colours, list(colours), math.ceil(len(colours) / COLUMNS)


def palette_uv(colour):
    """UV coordinate of the middle of a colour's palette square."""
    i = NAMES.index(colour)
    return ((i % COLUMNS + 0.5) / COLUMNS, (i // COLUMNS + 0.5) / ROWS)


# --- Parts -------------------------------------------------------------------

# The joint each part turns around: hips and shoulders. The game has the same
# numbers in Battle/RaiderRig.cpp, so change both together. The weapon's joint is
# the hand holding it, which differs per class: see WEAPON_HAND.
JOINTS = {
    "Body": (0, 0, 44),
    "ArmL": (0, -23, 99), "ArmR": (0, 23, 99),
    "LegL": (0, -10, 44), "LegR": (0, 10, 44),
}
# Saved as WeaponHand in each class's URaiderParts asset.
WEAPON_HAND = {
    "Warrior": (12, 27, 56), "Wizard": (5, 25, 56),
    "Ranger": (8, -27, 56), "Paladin": (10, 27, 56),
}


# --- Shapes ------------------------------------------------------------------

class Model:
    def __init__(self):
        self.faces = []  # (corner points, colour, centre of the shape it belongs to)
        self.part = "Body"  # the part that new shapes belong to
        self.parts = {}     # part name -> its faces

    def add_face(self, corners, colour, centre):
        self.faces.append((corners, colour, centre))
        self.parts.setdefault(self.part, []).append((corners, colour, centre))

    def box(self, centre, size, colour, top_scale=(1.0, 1.0), rotate=(0, 0, 0), pivot=None):
        """A box. top_scale narrows the top face, which makes a tapered block.
        rotate is (roll, pitch, yaw) in degrees, around pivot (default: centre)."""
        cx, cy, cz = centre
        hx, hy, hz = size[0] / 2, size[1] / 2, size[2] / 2
        tx, ty = top_scale
        bottom = [(cx - hx, cy - hy, cz - hz), (cx + hx, cy - hy, cz - hz),
                  (cx + hx, cy + hy, cz - hz), (cx - hx, cy + hy, cz - hz)]
        top = [(cx - hx * tx, cy - hy * ty, cz + hz), (cx + hx * tx, cy - hy * ty, cz + hz),
               (cx + hx * tx, cy + hy * ty, cz + hz), (cx - hx * tx, cy + hy * ty, cz + hz)]
        corners = [rotate_point(p, rotate, pivot or centre) for p in bottom + top]
        middle = rotate_point(centre, rotate, pivot or centre)
        b, t = corners[:4], corners[4:]
        self.add_face(b, colour, middle)                         # bottom
        self.add_face(t, colour, middle)                         # top
        for i in range(4):
            j = (i + 1) % 4
            self.add_face([b[i], b[j], t[j], t[i]], colour, middle)  # sides

    def prism(self, base, radius, height, colour, sides=6, top_radius=None,
              rotate=(0, 0, 0), pivot=None):
        """An upright prism with a few sides. top_radius = 0 makes a cone."""
        top_radius = radius if top_radius is None else top_radius
        bx, by, bz = base
        ring = lambda r, z: [(bx + r * math.cos(2 * math.pi * k / sides),
                              by + r * math.sin(2 * math.pi * k / sides), z) for k in range(sides)]
        low = [rotate_point(p, rotate, pivot or base) for p in ring(radius, bz)]
        high = [rotate_point(p, rotate, pivot or base) for p in ring(top_radius, bz + height)]
        middle = rotate_point((bx, by, bz + height / 2), rotate, pivot or base)
        self.add_face(low, colour, middle)
        if top_radius > 0:
            self.add_face(high, colour, middle)
        for k in range(sides):
            n = (k + 1) % sides
            if top_radius > 0:
                self.add_face([low[k], low[n], high[n], high[k]], colour, middle)
            else:
                # A cone: all top corners are the tip, so the side is a triangle.
                self.add_face([low[k], low[n], high[0]], colour, middle)


def rotate_point(p, rotate, pivot):
    roll, pitch, yaw = (math.radians(a) for a in rotate)
    x, y, z = (p[i] - pivot[i] for i in range(3))
    # Roll around X, then pitch around Y, then yaw around Z.
    y, z = y * math.cos(roll) - z * math.sin(roll), y * math.sin(roll) + z * math.cos(roll)
    x, z = x * math.cos(pitch) + z * math.sin(pitch), -x * math.sin(pitch) + z * math.cos(pitch)
    x, y = x * math.cos(yaw) - y * math.sin(yaw), x * math.sin(yaw) + y * math.cos(yaw)
    return (x + pivot[0], y + pivot[1], z + pivot[2])


# --- The raiders -------------------------------------------------------------
# Shared body: chunky proportions, 26 cm head on a 34 cm wide body.

def legs(m, colour, boots="dark"):
    for side in (-1, 1):
        m.part = "LegL" if side < 0 else "LegR"
        m.box((0, 10 * side, 28), (16, 14, 32), colour)
        m.box((2, 10 * side, 6), (20, 15, 12), boots)
    m.part = "Body"


def arms(m, colour, hands="skin"):
    for side in (-1, 1):
        m.part = "ArmL" if side < 0 else "ArmR"
        m.box((0, 23 * side, 80), (12, 11, 38), colour)
        m.box((0, 23 * side, 56), (11, 10, 10), hands)
    m.part = "Body"


def head(m, skin="skin"):
    m.box((0, 0, 115), (24, 24, 24), skin)
    for side in (-1, 1):
        m.box((12.2, 5 * side, 117), (1, 4, 4), "dark")


def warrior():
    m = Model()
    legs(m, "leather")
    m.box((0, 0, 72), (22, 34, 46), "steel", top_scale=(1.0, 1.1))      # breastplate
    m.box((0, 0, 50), (23, 35, 6), "leather_dk")                         # belt
    m.box((12, 0, 50), (2, 6, 6), "gold")                                # buckle
    arms(m, "leather")
    for side in (-1, 1):
        m.box((0, 24 * side, 97), (18, 16, 10), "steel_dark")            # shoulder plates
    head(m)
    m.box((0, 0, 127), (27, 27, 10), "steel")                            # helmet
    m.box((-1, 0, 133), (22, 6, 6), "steel_dark")                        # crest
    m.box((12.5, 0, 117), (2, 3, 10), "steel_dark")                      # nose guard
    # Greatsword, held upright in the right hand.
    m.part = "Weapon"
    m.box((12, 27, 54), (4, 4, 16), "leather_dk")                        # grip
    m.box((12, 27, 64), (7, 30, 5), "steel_dark")                        # cross guard
    m.box((12, 27, 111), (4, 14, 90), "white", top_scale=(1.0, 0.3))     # blade
    m.box((12, 27, 44), (6, 6, 6), "gold")                               # pommel
    return m


def wizard():
    m = Model()
    m.prism((0, 0, 0), 22, 96, "purple", sides=8, top_radius=15)        # robe
    m.prism((0, 0, 48), 18.5, 6, "gold", sides=8)                       # belt
    arms(m, "purple")
    head(m)
    m.box((11, 0, 99), (6, 18, 20), "beard", top_scale=(1.0, 1.2))      # beard
    m.prism((0, 0, 126), 24, 4, "purple_dk", sides=8)                   # hat brim
    m.prism((0, 0, 130), 14, 52, "purple_dk", sides=6, top_radius=0,    # hat, bent back
            rotate=(0, -14, 0), pivot=(0, 0, 130))
    # Staff in the right hand, with a gem on top.
    m.part = "Weapon"
    m.prism((5, 25, 0), 2.5, 162, "wood", sides=5)
    m.box((5, 25, 168), (8, 8, 10), "gem", top_scale=(0.4, 0.4))
    m.box((5, 25, 160), (6, 6, 3), "gold")
    return m


def ranger():
    m = Model()
    legs(m, "leather_dk", boots="leather")
    m.box((0, 0, 72), (20, 32, 46), "leather", top_scale=(1.0, 1.1))    # jerkin
    m.box((0, 0, 50), (21, 33, 5), "leather_dk")
    m.box((-12, 0, 74), (4, 34, 58), "green_dk", top_scale=(1.0, 0.9))  # cloak
    arms(m, "green")
    head(m)
    m.box((-2, 0, 120), (28, 30, 26), "green", top_scale=(0.8, 0.8))   # hood
    m.box((-14, 0, 112), (6, 18, 14), "green_dk")                       # hood back
    # Quiver on the back, leaning, with arrows.
    m.prism((-18, 8, 60), 5, 44, "leather_dk", sides=6, rotate=(20, 0, 0), pivot=(-18, 8, 60))
    for k in range(3):
        m.box((-18, 3 + 3 * k, 106 + k), (2, 2, 6), "white", rotate=(20, 0, 0), pivot=(-18, 8, 60))
    # Longbow in the left hand: a grip and two bent limbs, with a string.
    m.part = "Weapon"
    m.box((8, -27, 56), (4, 4, 14), "leather_dk")
    m.box((8, -27, 82), (3, 3, 40), "wood", rotate=(0, -12, 0), pivot=(8, -27, 62))
    m.box((8, -27, 30), (3, 3, 40), "wood", rotate=(0, 12, 0), pivot=(8, -27, 50))
    m.box((-1.5, -27, 56), (0.8, 0.8, 92), "white")
    return m


def paladin():
    m = Model()
    legs(m, "steel_dark", boots="steel_dark")
    m.box((0, 0, 72), (23, 35, 46), "plate", top_scale=(1.0, 1.1))     # breastplate
    m.box((11.8, 0, 76), (1, 4, 22), "gold")                            # cross on the chest
    m.box((11.8, 0, 80), (1, 14, 4), "gold")
    m.box((0, 0, 50), (24, 36, 6), "gold")                              # belt
    arms(m, "plate", hands="steel_dark")
    for side in (-1, 1):
        m.box((0, 24 * side, 97), (19, 17, 11), "plate", top_scale=(0.8, 0.8))
    m.box((0, 0, 117), (27, 27, 30), "plate", top_scale=(0.85, 0.85))  # full helm
    m.box((13.2, 0, 119), (1, 18, 3), "dark")                           # visor slit
    m.box((0, 0, 133), (6, 6, 4), "gold")
    # Kite shield on the left arm.
    m.part = "ArmL"
    m.box((12, -30, 72), (4, 32, 38), "white", top_scale=(1.0, 1.0))
    m.box((12, -30, 48), (4, 32, 12), "white", top_scale=(1.0, 0.1), rotate=(180, 0, 0))
    m.box((14.2, -30, 74), (1, 4, 26), "gold")
    m.box((14.2, -30, 78), (1, 18, 4), "gold")
    # Mace in the right hand.
    m.part = "Weapon"
    m.prism((10, 27, 40), 2.5, 48, "wood", sides=5)
    m.prism((10, 27, 86), 9, 16, "steel", sides=6)
    m.box((10, 27, 94), (24, 4, 4), "steel_dark")                        # flanges
    m.box((10, 27, 94), (4, 24, 4), "steel_dark")
    return m


RAIDERS = {"Warrior": warrior, "Wizard": wizard, "Ranger": ranger, "Paladin": paladin}


def smear():
    """The arc a swung weapon leaves behind, for one or two frames. It is flat,
    in the plane of the swing, and its joint is the shoulder. It is a crescent:
    widest at the blade, in front, and thinning out to nothing behind."""
    m = Model()
    steps, start, end, width, outer = 8, -26.0, 117.0, 70.0, 145.0
    inner = lambda k: outer - width * (1 - k / steps)
    def point(radius, k):
        angle = math.radians(start + (end - start) * k / steps)
        return (radius * math.cos(angle), 0.0, radius * math.sin(angle))
    for k in range(steps):
        m.add_face([point(inner(k), k), point(outer, k), point(outer, k + 1), point(inner(k + 1), k + 1)],
                   "white", (50.0, -10.0, 50.0))
    return m


def split_parts(model, name):
    """The model's parts as (mesh name, faces), each moved so its joint is at 0."""
    joints = dict(JOINTS, Weapon=WEAPON_HAND[name])
    result = []
    for part, faces in model.parts.items():
        joint = joints[part]
        move = lambda p: tuple(p[i] - joint[i] for i in range(3))
        result.append((f"SM_{name}_{part}",
                       [([move(c) for c in corners], colour, move(centre))
                        for corners, colour, centre in faces]))
    return result


# --- Writing .glb files ------------------------------------------------------

def palette_png():
    width, height = COLUMNS * CELL, ROWS * CELL
    rows = []
    for y in range(height):
        row = b"\x00"  # no PNG filter
        for x in range(width):
            i = (y // CELL) * COLUMNS + x // CELL
            row += bytes(PALETTE[NAMES[i]] if i < len(NAMES) else (255, 0, 255))
        rows.append(row)

    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data
                + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF))

    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"".join(rows), 9))
            + chunk(b"IEND", b""))


def to_gltf(p):
    """Unreal (X forward, Y right, Z up, cm) to glTF (Y up, metres).
    Unreal imports glTF X as X, glTF Y as Z and glTF Z as Y."""
    return (p[0] / 100.0, p[2] / 100.0, p[1] / 100.0)


def mesh_blobs(faces):
    """Turns faces into the four lists a glTF mesh needs."""
    positions, normals, uvs, indices = [], [], [], []
    for corners, colour, centre in faces:
        pts = [to_gltf(c) for c in corners]
        # The face normal, from its corners, must point away from the middle of
        # its shape. glTF shows a triangle's front when its corners go
        # counter-clockwise, so the order is reversed when the normal was inward.
        a, b, c = pts[0], pts[1], pts[2]
        u = [b[i] - a[i] for i in range(3)]
        v = [c[i] - a[i] for i in range(3)]
        n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        face_middle = [sum(p[i] for p in pts) / len(pts) for i in range(3)]
        outward = [face_middle[i] - to_gltf(centre)[i] for i in range(3)]
        if sum(n[i] * outward[i] for i in range(3)) < 0:
            pts.reverse()
            n = [-x for x in n]
        length = math.sqrt(sum(x * x for x in n)) or 1.0
        n = tuple(x / length for x in n)
        start = len(positions)
        positions += pts
        normals += [n] * len(pts)
        uvs += [palette_uv(colour)] * len(pts)
        for k in range(1, len(pts) - 1):
            indices += [start, start + k, start + k + 1]
    return positions, normals, uvs, indices


def write_glb(parts, name, path):
    """Writes a file with one mesh for each (mesh name, faces) in parts."""
    def pad(data, fill=b"\x00"):
        return data + fill * ((4 - len(data) % 4) % 4)

    views, binary, accessors, meshes, triangles = [], b"", [], [], 0
    for mesh_name, faces in parts:
        positions, normals, uvs, indices = mesh_blobs(faces)
        blobs = [b"".join(struct.pack("<3f", *p) for p in positions),
                 b"".join(struct.pack("<3f", *n) for n in normals),
                 b"".join(struct.pack("<2f", *t) for t in uvs),
                 b"".join(struct.pack("<I", i) for i in indices)]
        first = len(views)
        for i, blob in enumerate(blobs):
            views.append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(blob),
                          "target": 34962 if i < 3 else 34963})
            binary += pad(blob)

        lo = [min(p[k] for p in positions) for k in range(3)]
        hi = [max(p[k] for p in positions) for k in range(3)]
        accessors += [
            {"bufferView": first, "componentType": 5126, "count": len(positions), "type": "VEC3", "min": lo, "max": hi},
            {"bufferView": first + 1, "componentType": 5126, "count": len(normals), "type": "VEC3"},
            {"bufferView": first + 2, "componentType": 5126, "count": len(uvs), "type": "VEC2"},
            {"bufferView": first + 3, "componentType": 5125, "count": len(indices), "type": "SCALAR"}]
        meshes.append({"name": mesh_name, "primitives": [{
            "attributes": {"POSITION": first, "NORMAL": first + 1, "TEXCOORD_0": first + 2},
            "indices": first + 3, "material": 0}]})
        triangles += len(indices) // 3

    png = palette_png()
    views.append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(png)})
    binary += pad(png)
    gltf = {
        "asset": {"version": "2.0", "generator": "Campaign Raiders MakeRaiderModels.py"},
        "scene": 0, "scenes": [{"nodes": list(range(len(meshes)))}],
        "nodes": [{"mesh": i, "name": mesh["name"]} for i, mesh in enumerate(meshes)],
        "meshes": meshes,
        "accessors": accessors,
        "bufferViews": views,
        "buffers": [{"byteLength": len(binary)}],
        "images": [{"bufferView": len(views) - 1, "mimeType": "image/png", "name": "T_RaiderPalette"}],
        "samplers": [{"magFilter": 9728, "minFilter": 9728}],  # nearest: crisp pixels
        "textures": [{"source": 0, "sampler": 0}],
        "materials": [{"name": "M_" + name, "pbrMetallicRoughness": {
            "baseColorTexture": {"index": 0}, "metallicFactor": 0.0, "roughnessFactor": 1.0}}],
    }
    header = pad(json.dumps(gltf, separators=(",", ":")).encode(), b" ")
    with open(path, "wb") as f:
        f.write(b"glTF" + struct.pack("<II", 2, 12 + 8 + len(header) + 8 + len(binary)))
        f.write(struct.pack("<I", len(header)) + b"JSON" + header)
        f.write(struct.pack("<I", len(binary)) + b"BIN\x00" + binary)
    return triangles


if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Art", "Raiders")
    os.makedirs(out, exist_ok=True)
    for name, build in RAIDERS.items():
        model = build()
        path = os.path.normpath(os.path.join(out, "SM_" + name + ".glb"))
        triangles = write_glb([("SM_" + name, model.faces)], name, path)
        print(f"{path}: {triangles} triangles")
        path = os.path.normpath(os.path.join(out, "SM_" + name + "_Parts.glb"))
        parts = split_parts(model, name)
        write_glb(parts, name, path)
        print(f"{path}: {', '.join(mesh_name for mesh_name, _ in parts)}")
    path = os.path.normpath(os.path.join(out, "SM_Smear.glb"))
    print(f"{path}: {write_glb([('SM_Smear', smear().faces)], 'Smear', path)} triangles")
