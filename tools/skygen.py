"""
Procedural skybox generator (cubemap, 6 faces).

Every pixel is computed from its 3D view direction, so the six faces join
seamlessly. Face orientation follows the OpenGL cubemap convention, with
image row 0 = t = 0 (stb_image / glTexImage2D upload without flipping):

  right  = +X   left  = -X
  top    = +Y   bottom = -Y
  back   = +Z   front = -Z     (same order as the Lab 10 handout)
"""
import sys
import numpy as np
from PIL import Image

N = int(sys.argv[2]) if len(sys.argv) > 2 else 1024
MODE = sys.argv[1] if len(sys.argv) > 1 else "night"
OUT = sys.argv[3] if len(sys.argv) > 3 else "."

FACES = ["right", "left", "top", "bottom", "back", "front"]

# light direction used by the project: toward the light, world space
LIGHT = np.array([0.0, 1.0, 1.0]); LIGHT /= np.linalg.norm(LIGHT)


def face_dirs(face, n):
    s = (np.arange(n) + 0.5) / n
    sc, tc = np.meshgrid(2 * s - 1, 2 * s - 1)  # sc varies along columns, tc along rows (row 0 = t 0)
    one = np.ones_like(sc)
    if face == "right":  d = np.stack([one, -tc, -sc], -1)
    elif face == "left": d = np.stack([-one, -tc, sc], -1)
    elif face == "top":  d = np.stack([sc, one, tc], -1)
    elif face == "bottom": d = np.stack([sc, -one, -tc], -1)
    elif face == "back": d = np.stack([sc, -tc, one], -1)
    elif face == "front": d = np.stack([-sc, -tc, -one], -1)
    return d / np.linalg.norm(d, axis=-1, keepdims=True)


# ---------------------------------------------------------------- noise
rng = np.random.default_rng(7)
PERM = rng.permutation(256)
PERM = np.concatenate([PERM, PERM])
GRAD = rng.random(256)


def _hash(ix, iy, iz):
    return GRAD[PERM[(PERM[(PERM[ix & 255] + iy) & 255] + iz) & 255]]


def value_noise(p):
    pi = np.floor(p).astype(np.int64)
    f = p - pi
    u = f * f * (3 - 2 * f)
    x, y, z = pi[..., 0], pi[..., 1], pi[..., 2]
    ux, uy, uz = u[..., 0], u[..., 1], u[..., 2]
    def h(dx, dy, dz): return _hash(x + dx, y + dy, z + dz)
    x00 = h(0,0,0) * (1-ux) + h(1,0,0) * ux
    x10 = h(0,1,0) * (1-ux) + h(1,1,0) * ux
    x01 = h(0,0,1) * (1-ux) + h(1,0,1) * ux
    x11 = h(0,1,1) * (1-ux) + h(1,1,1) * ux
    y0 = x00 * (1-uy) + x10 * uy
    y1 = x01 * (1-uy) + x11 * uy
    return y0 * (1-uz) + y1 * uz


def fbm(p, octaves=5, lac=2.0, gain=0.5):
    total, amp, norm = 0.0, 1.0, 0.0
    for _ in range(octaves):
        total = total + amp * value_noise(p)
        norm += amp
        amp *= gain
        p = p * lac + 17.3
    return total / norm


def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = np.asarray(t)
    if t.ndim == 2:
        t = t[..., None]
    return a * (1 - t) + b * t


def mountains(d):
    """horizon silhouette height (as elevation sin) for each azimuth - periodic, so no seam"""
    az = np.arctan2(d[..., 2], d[..., 0])
    h = (0.055 * np.sin(2 * az + 0.7) + 0.035 * np.sin(5 * az + 1.9)
         + 0.022 * np.sin(11 * az + 4.1) + 0.012 * np.sin(23 * az + 2.3)
         + 0.006 * np.sin(47 * az + 0.4))
    far = (0.03 * np.sin(3 * az + 2.5) + 0.02 * np.sin(7 * az + 0.2) + 0.008 * np.sin(19 * az + 1.1))
    return 0.045 + h, 0.075 + far


def render_night(d):
    y = d[..., 1]
    up = np.clip(y, 0, 1)

    zenith = np.array([0.012, 0.018, 0.055])
    mid    = np.array([0.035, 0.050, 0.140])
    horiz  = np.array([0.120, 0.120, 0.230])
    col = mix(horiz, mid, smoothstep(0.0, 0.25, up))
    col = mix(col, zenith, smoothstep(0.2, 0.9, up))

    # milky way: a band around a tilted great circle, broken up by noise
    axis = np.array([0.35, 0.55, -0.76]); axis /= np.linalg.norm(axis)
    band = np.exp(-(np.abs(d @ axis) / 0.16) ** 2)
    neb = fbm(d * 3.2 + 5.0, 6)
    dust = fbm(d * 7.0 + 11.0, 5)
    mw = band * smoothstep(0.35, 0.75, neb) * (0.55 + 0.45 * smoothstep(0.3, 0.7, dust))
    col = col + mw[..., None] * np.array([0.10, 0.10, 0.16]) * smoothstep(-0.02, 0.25, y)[..., None]

    # moon in the light direction
    cosang = d @ LIGHT
    moon_r = 0.040  # radians
    ang = np.arccos(np.clip(cosang, -1, 1))
    disc = smoothstep(moon_r, moon_r * 0.92, ang)
    crater = fbm(d * 60.0 + 3.0, 4)
    moon_col = np.array([0.93, 0.92, 0.86]) * (0.78 + 0.32 * smoothstep(0.35, 0.7, crater))[..., None]
    glow = np.exp(-ang / 0.09) * 0.35 + np.exp(-ang / 0.35) * 0.12
    col = col + glow[..., None] * np.array([0.55, 0.62, 0.85])
    col = mix(col, moon_col, disc)

    # thin moonlit clouds
    cl = fbm(d / np.maximum(y[..., None], 0.08) * 0.9 + np.array([3.0, 0.0, 1.0]), 6)
    cmask = smoothstep(0.52, 0.78, cl) * smoothstep(0.03, 0.2, y) * 0.55
    cloud_col = np.array([0.10, 0.11, 0.18]) + glow[..., None] * np.array([0.6, 0.65, 0.8]) * 1.4
    col = mix(col, cloud_col, cmask)

    # mountains + ground
    hn, hf = mountains(d)
    far = smoothstep(hf + 0.004, hf - 0.004, y)
    col = mix(col, np.array([0.030, 0.036, 0.075]), far * 0.9)
    near = smoothstep(hn + 0.003, hn - 0.003, y)
    col = mix(col, np.array([0.012, 0.016, 0.030]), near)
    ground = smoothstep(0.0, -0.02, y)
    col = mix(col, np.array([0.010, 0.012, 0.020]), ground)
    return col, (cmask, near, far, disc)


def add_stars(img_faces, masks_faces, n_stars=9000, seed=3):
    """splat stars by projecting random directions onto the faces"""
    r = np.random.default_rng(seed)
    v = r.normal(size=(n_stars, 3)); v /= np.linalg.norm(v, axis=1, keepdims=True)
    v = v[v[:, 1] > 0.02]
    mag = r.random(len(v)) ** 6
    tint = np.where(r.random(len(v))[:, None] < 0.2, [[1.0, 0.85, 0.7]], [[0.85, 0.9, 1.0]])
    ax = np.argmax(np.abs(v), axis=1)
    for i, d in enumerate(v):
        a = ax[i]; s = np.sign(d[a])
        x, y, z = d
        if a == 0 and s > 0: f, sc, tc, ma = "right", -z, -y, x
        elif a == 0:         f, sc, tc, ma = "left", z, -y, -x
        elif a == 1 and s > 0: f, sc, tc, ma = "top", x, z, y
        elif a == 1:         f, sc, tc, ma = "bottom", x, -z, -y
        elif s > 0:          f, sc, tc, ma = "back", x, -y, z
        else:                f, sc, tc, ma = "front", -x, -y, -z
        px = (sc / ma + 1) / 2 * N - 0.5
        py = (tc / ma + 1) / 2 * N - 0.5
        size = 0.6 + 1.6 * mag[i] * (N / 1024)
        bright = 0.25 + 1.6 * mag[i]
        rad = int(np.ceil(size * 2.5))
        cx, cy = int(round(px)), int(round(py))
        y0, y1 = max(cy - rad, 0), min(cy + rad + 1, N)
        x0, x1 = max(cx - rad, 0), min(cx + rad + 1, N)
        if y0 >= y1 or x0 >= x1: continue
        yy, xx = np.mgrid[y0:y1, x0:x1]
        g = np.exp(-(((xx - px) ** 2 + (yy - py) ** 2) / (size ** 2)))
        cmask, near, far, disc = masks_faces[f]
        vis = (1 - near[y0:y1, x0:x1]) * (1 - far[y0:y1, x0:x1] * 0.8) * (1 - cmask[y0:y1, x0:x1] * 1.6).clip(0, 1) * (1 - disc[y0:y1, x0:x1])
        img_faces[f][y0:y1, x0:x1] += (g * bright * vis)[..., None] * tint[i]


def render_day(d):
    y = d[..., 1]
    up = np.clip(y, 0, 1)
    zenith = np.array([0.16, 0.36, 0.78])
    horiz = np.array([0.70, 0.82, 0.95])
    col = mix(horiz, zenith, smoothstep(0.0, 0.6, up) ** 0.8)

    cosang = d @ LIGHT
    ang = np.arccos(np.clip(cosang, -1, 1))
    sun = smoothstep(0.030, 0.026, ang)
    glow = np.exp(-ang / 0.05) * 0.6 + np.exp(-ang / 0.4) * 0.25
    col = col + glow[..., None] * np.array([1.0, 0.93, 0.75])

    # cumulus-ish clouds projected on a plane above the camera
    p = d / np.maximum(y[..., None], 0.06) * 0.7 + np.array([1.7, 0.0, 4.2])
    c = fbm(p, 7)
    detail = fbm(p * 3.0 + 9.0, 4)
    cov = smoothstep(0.48, 0.70, c + 0.12 * (detail - 0.5)) * smoothstep(0.02, 0.18, y)
    shade = 0.78 + 0.22 * smoothstep(0.45, 0.8, c) + 0.25 * np.clip(cosang, 0, 1)
    cloud_col = np.array([0.97, 0.97, 0.98]) * shade[..., None]
    col = mix(col, cloud_col, cov * 0.92)
    col = mix(col, np.array([1.0, 0.98, 0.92]) * 1.4, sun)

    hn, hf = mountains(d)
    far = smoothstep(hf + 0.004, hf - 0.004, y)
    col = mix(col, np.array([0.46, 0.58, 0.68]), far * 0.85)
    near = smoothstep(hn + 0.003, hn - 0.003, y)
    rock = 0.85 + 0.3 * fbm(d * 40.0, 4)
    col = mix(col, np.array([0.17, 0.26, 0.20]) * rock[..., None], near)
    ground = smoothstep(0.0, -0.02, y)
    col = mix(col, np.array([0.15, 0.22, 0.14]), ground)
    return col, None


def to_srgb8(c):
    # simple filmic-ish clamp + gamma (images are stored in sRGB, like any photo)
    c = np.clip(c, 0, None)
    c = c / (1 + 0.15 * c)  # soft shoulder
    c = np.where(c <= 0.0031308, 12.92 * c, 1.055 * np.power(c, 1 / 2.4) - 0.055)
    return (np.clip(c, 0, 1) * 255 + 0.5).astype(np.uint8)


def main():
    import os
    os.makedirs(OUT, exist_ok=True)
    imgs, masks = {}, {}
    for f in FACES:
        d = face_dirs(f, N)
        if MODE == "night":
            col, m = render_night(d)
            masks[f] = m
        else:
            col, m = render_day(d)
        imgs[f] = col
        print("face", f, "done", flush=True)
    if MODE == "night":
        add_stars(imgs, masks)
    for f in FACES:
        Image.fromarray(to_srgb8(imgs[f]), "RGB").save(os.path.join(OUT, f + ".png"), optimize=True)


if __name__ == "__main__":
    main()
