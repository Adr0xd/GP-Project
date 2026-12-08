#!/usr/bin/env python3
"""
propgen.py - generates the simple props the scene needs as .obj + .mtl files.

    python3 tools/propgen.py            (run from the Project folder)

Writes:
    assets/models/windmill/windmill_body.obj   tower + roof + axle  (origin = centre of the tower's base)
    assets/models/windmill/windmill_blades.obj the 4 sails          (origin = the hub = rotation pivot)
    assets/models/windmill/windmill.mtl
    assets/models/lamp/lamp.obj                post + lantern + cap (origin = foot of the post)
    assets/models/lamp/lamp.mtl

The blades are a separate model with the pivot at the origin, so the program
can spin them with a single rotation (see README, step 7). The textures are
the ones already in assets/models/scene (stone, roof, wood).

No third-party packages are needed (plain Python 3).
"""

import math
import os


class Part:
    """One named piece of a model with a single material (one 'o' block in the .obj)."""

    def __init__(self, name, material):
        self.name = name
        self.material = material
        self.v = []    # positions
        self.n = []    # normals
        self.t = []    # texture coordinates
        self.f = []    # triangles: tuples of 3 (v, t, n) 0-based indices into this part

    def vertex(self, p, n, uv):
        self.v.append(p)
        self.n.append(n)
        self.t.append(uv)
        return len(self.v) - 1

    def tri(self, a, b, c):
        self.f.append((a, b, c))

    def quad(self, p0, p1, p2, p3, uv=((0, 0), (1, 0), (1, 1), (0, 1))):
        """p0..p3 counter-clockwise when seen from the front; flat normal."""
        n = normalize(cross(sub(p1, p0), sub(p3, p0)))
        i = [self.vertex(p, n, t) for p, t in zip((p0, p1, p2, p3), uv)]
        self.tri(i[0], i[1], i[2])
        self.tri(i[0], i[2], i[3])


# ------------------------------------------------------------------ small vector helpers

def sub(a, b):   return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def add(a, b):   return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def scale(a, s): return (a[0] * s, a[1] * s, a[2] * s)

def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])

def normalize(a):
    l = math.sqrt(a[0] ** 2 + a[1] ** 2 + a[2] ** 2) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)

def rot_z(p, angle):
    c, s = math.cos(angle), math.sin(angle)
    return (c * p[0] - s * p[1], s * p[0] + c * p[1], p[2])


# ------------------------------------------------------------------ shapes

def box(part, lo, hi, rotate_z=0.0, uv_scale=1.0):
    """Axis-aligned box from corner lo to corner hi, optionally rotated about Z (around the origin)."""
    x0, y0, z0 = lo
    x1, y1, z1 = hi
    c = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
         (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    c = [rot_z(p, rotate_z) for p in c]
    sx, sy, sz = (x1 - x0) * uv_scale, (y1 - y0) * uv_scale, (z1 - z0) * uv_scale
    faces = [
        ((4, 5, 6, 7), sx, sy),   # +Z
        ((1, 0, 3, 2), sx, sy),   # -Z
        ((5, 1, 2, 6), sz, sy),   # +X
        ((0, 4, 7, 3), sz, sy),   # -X
        ((7, 6, 2, 3), sx, sz),   # +Y
        ((0, 1, 5, 4), sx, sz),   # -Y
    ]
    for (a, b, cc, d), su, sv in faces:
        part.quad(c[a], c[b], c[cc], c[d], ((0, 0), (su, 0), (su, sv), (0, sv)))


def frustum(part, sides, r_bottom, r_top, y_bottom, y_top, uv_u=4.0, uv_v=None, cap_top=False):
    """Prism / truncated cone around the Y axis, smooth normals on the sides."""
    if uv_v is None:
        uv_v = (y_top - y_bottom) / 2.0
    slope = (r_bottom - r_top) / (y_top - y_bottom)
    ring = []
    for i in range(sides + 1):
        a = 2 * math.pi * i / sides
        ca, sa = math.cos(a), math.sin(a)
        n = normalize((ca, slope, sa))
        u = uv_u * i / sides
        b = part.vertex((r_bottom * ca, y_bottom, r_bottom * sa), n, (u, 0))
        t = part.vertex((r_top * ca, y_top, r_top * sa), n, (u, uv_v))
        ring.append((b, t))
    for i in range(sides):
        b0, t0 = ring[i]
        b1, t1 = ring[i + 1]
        # seen from outside, going around +angle is clockwise, so b0, t0, t1 is CCW
        part.tri(b0, t0, t1)
        part.tri(b0, t1, b1)
    if cap_top and r_top > 0:
        centre = part.vertex((0, y_top, 0), (0, 1, 0), (0.5, 0.5))
        rim = []
        for i in range(sides + 1):
            a = 2 * math.pi * i / sides
            rim.append(part.vertex((r_top * math.cos(a), y_top, r_top * math.sin(a)), (0, 1, 0),
                                   (0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a))))
        for i in range(sides):
            part.tri(centre, rim[i + 1], rim[i])


def cone(part, sides, radius, y_bottom, y_top, uv_u=3.0):
    """Cone around the Y axis with its tip at y_top (a roof)."""
    h = y_top - y_bottom
    for i in range(sides):
        a0 = 2 * math.pi * i / sides
        a1 = 2 * math.pi * (i + 1) / sides
        p0 = (radius * math.cos(a0), y_bottom, radius * math.sin(a0))
        p1 = (radius * math.cos(a1), y_bottom, radius * math.sin(a1))
        tip = (0, y_top, 0)
        n = normalize(cross(sub(tip, p0), sub(p1, p0)))
        i0 = part.vertex(p0, n, (uv_u * i / sides, 0))
        i1 = part.vertex(p1, n, (uv_u * (i + 1) / sides, 0))
        it = part.vertex(tip, n, (uv_u * (i + 0.5) / sides, h / 2))
        part.tri(i0, it, i1)
    # floor of the roof, seen from below
    centre = part.vertex((0, y_bottom, 0), (0, -1, 0), (0.5, 0.5))
    for i in range(sides):
        a0 = 2 * math.pi * i / sides
        a1 = 2 * math.pi * (i + 1) / sides
        i0 = part.vertex((radius * math.cos(a0), y_bottom, radius * math.sin(a0)), (0, -1, 0), (0, 0))
        i1 = part.vertex((radius * math.cos(a1), y_bottom, radius * math.sin(a1)), (0, -1, 0), (1, 0))
        part.tri(centre, i0, i1)


# ------------------------------------------------------------------ writers

def write_obj(path, mtl_name, parts):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write("# generated by tools/propgen.py\n")
        f.write(f"mtllib {mtl_name}\n")
        vo = to = no = 1   # .obj indices are 1-based and global over the file
        for part in parts:
            f.write(f"o {part.name}\n")
            for p in part.v: f.write(f"v {p[0]:.5f} {p[1]:.5f} {p[2]:.5f}\n")
            for t in part.t: f.write(f"vt {t[0]:.5f} {t[1]:.5f}\n")
            for n in part.n: f.write(f"vn {n[0]:.5f} {n[1]:.5f} {n[2]:.5f}\n")
            f.write(f"usemtl {part.material}\n")
            for tri in part.f:
                f.write("f " + " ".join(f"{i + vo}/{i + to}/{i + no}" for i in tri) + "\n")
            vo += len(part.v); to += len(part.t); no += len(part.n)
    print("wrote", path)


def write_mtl(path, materials):
    with open(path, "w") as f:
        f.write("# generated by tools/propgen.py\n")
        for name, texture in materials.items():
            f.write(f"\nnewmtl {name}\nKa 1 1 1\nKd 1 1 1\nKs 0 0 0\nNs 1\nmap_Kd {texture}\n")
    print("wrote", path)


# ------------------------------------------------------------------ the props

# where the hub sits relative to the windmill's origin - main.cpp uses the same numbers
HUB_OFFSET = (0.0, 8.6, 2.1)


def windmill():
    tower = Part("tower", "stone")
    frustum(tower, 8, 2.2, 1.4, 0.0, 8.0, uv_u=6.0)

    roof = Part("roof", "roof")
    cone(roof, 8, 1.9, 8.0, 10.6)

    axle = Part("axle", "wood")
    box(axle, (HUB_OFFSET[0] - 0.15, HUB_OFFSET[1] - 0.15, 1.0),
              (HUB_OFFSET[0] + 0.15, HUB_OFFSET[1] + 0.15, HUB_OFFSET[2]))

    write_obj("assets/models/windmill/windmill_body.obj", "windmill.mtl", [tower, roof, axle])

    # blades: built around the origin, rotating in the XY plane (around +Z)
    hub = Part("hub", "wood")
    box(hub, (-0.35, -0.35, -0.2), (0.35, 0.35, 0.25))

    arms = Part("arms", "wood")
    sails = Part("sails", "wood")
    for k in range(4):
        a = k * math.pi / 2
        # the arm goes along +X before the rotation
        box(arms, (0.3, -0.12, -0.05), (5.6, 0.12, 0.05), rotate_z=a)
        # the sail is a thin lattice panel beside the arm
        box(sails, (1.2, 0.12, -0.02), (5.4, 1.05, 0.02), rotate_z=a, uv_scale=0.5)

    write_obj("assets/models/windmill/windmill_blades.obj", "windmill.mtl", [hub, arms, sails])

    write_mtl("assets/models/windmill/windmill.mtl", {
        "stone": "../scene/stone.png",
        "roof":  "../scene/roof.png",
        "wood":  "../scene/wood.png",
    })


# where the light sits relative to the lamp's origin - main.cpp uses the same number
LAMP_LIGHT_HEIGHT = 3.3


def lamp():
    post = Part("post", "wood")
    box(post, (-0.1, 0.0, -0.1), (0.1, 3.0, 0.1))
    box(post, (-0.25, 0.0, -0.25), (0.25, 0.3, 0.25))      # foot

    # an open lantern: a floor plate and four thin corner bars, so the glowing
    # bulb (drawn by the program at LAMP_LIGHT_HEIGHT) can be seen inside
    lantern = Part("lantern", "wood")
    box(lantern, (-0.3, 3.0, -0.3), (0.3, 3.06, 0.3))
    for sx in (-1, 1):
        for sz in (-1, 1):
            box(lantern, (sx * 0.3 - 0.03, 3.0, sz * 0.3 - 0.03), (sx * 0.3 + 0.03, 3.6, sz * 0.3 + 0.03))

    cap = Part("cap", "roof")
    cone(cap, 4, 0.5, 3.6, 4.0, uv_u=1.0)

    write_obj("assets/models/lamp/lamp.obj", "lamp.mtl", [post, lantern, cap])
    write_mtl("assets/models/lamp/lamp.mtl", {
        "wood":  "../scene/wood.png",
        "roof":  "../scene/roof.png",
    })


if __name__ == "__main__":
    windmill()
    lamp()
