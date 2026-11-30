# Генератор ресурсів лабораторної №3: OBJ-моделі, текстури планет і кубмапа зоряного неба.
# Запуск (з кореня проєкту): python tools/gen_assets.py   (потрібні numpy та pillow)
import math
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
MODELS = os.path.join(ROOT, "models")
TEX = os.path.join(ROOT, "textures")
SKY = os.path.join(TEX, "skybox")
for d in (MODELS, TEX, SKY):
    os.makedirs(d, exist_ok=True)

rng = np.random.default_rng(3)
PERM = rng.permutation(256)
PERM = np.concatenate([PERM, PERM])


# ---------------------------------------------------------------- шум
def _fade(t):
    return t * t * (3 - 2 * t)


def _hash(x, y, z):
    return PERM[(PERM[(PERM[x & 255] + y) & 255] + z) & 255] / 255.0


def value_noise(x, y, z):
    xi, yi, zi = np.floor(x).astype(int), np.floor(y).astype(int), np.floor(z).astype(int)
    xf, yf, zf = _fade(x - xi), _fade(y - yi), _fade(z - zi)
    r = 0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = (xf if dx else 1 - xf) * (yf if dy else 1 - yf) * (zf if dz else 1 - zf)
                r = r + w * _hash(xi + dx, yi + dy, zi + dz)
    return r


def fbm(p, freq=2.0, octaves=6, gain=0.5):
    x, y, z = p
    s, a, norm = 0, 1.0, 0
    for i in range(octaves):
        s = s + a * value_noise(x * freq + 17.1 * i, y * freq + 31.7 * i, z * freq + 7.3 * i)
        norm += a
        a *= gain
        freq *= 2.0
    return s / norm


def sphere_dirs(w, h):
    """Напрямки для еквідистантної (lat-long) текстури; рядок 0 - північний полюс."""
    u = (np.arange(w) + 0.5) / w
    v = 1.0 - (np.arange(h) + 0.5) / h
    U, V = np.meshgrid(u, v)
    lon = U * 2 * math.pi
    lat = (V - 0.5) * math.pi
    return np.cos(lat) * np.cos(lon), np.sin(lat), -np.cos(lat) * np.sin(lon), lat


def ramp(t, stops):
    """Кольорова шкала: stops = [(t, (r,g,b)), ...]"""
    t = np.clip(t, 0, 1)
    out = np.zeros(t.shape + (3,))
    for (t0, c0), (t1, c1) in zip(stops[:-1], stops[1:]):
        m = (t >= t0) & (t <= t1)
        k = ((t - t0) / max(t1 - t0, 1e-6))[..., None]
        out[m] = (np.array(c0) * (1 - k) + np.array(c1) * k)[m]
    return out


def save(img, name):
    Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).save(os.path.join(TEX, name))
    print("texture", name)


W, H = 1024, 512


def planet_textures():
    x, y, z, lat = sphere_dirs(W, H)

    # Зорі: грануляція фотосфери
    n = fbm((x, y, z), 6.0, 5)
    save(ramp(n, [(0, (255, 170, 60)), (0.5, (255, 225, 140)), (1, (255, 255, 230))]) , "star_a.png")
    save(ramp(n, [(0, (200, 70, 20)), (0.5, (250, 140, 50)), (1, (255, 210, 120))]), "star_b.png")

    # Нова Терра: океани, суходіл, льодові шапки, хмари
    h = fbm((x, y, z), 1.6, 7)
    land = ramp((h - 0.5) / 0.25, [(0, (70, 120, 50)), (0.4, (120, 140, 70)), (0.75, (150, 120, 80)), (1, (240, 240, 240))])
    sea = ramp(h / 0.5, [(0, (8, 25, 70)), (1, (25, 80, 150))])
    img = np.where((h > 0.5)[..., None], land, sea)
    ice = np.abs(lat)[..., None] > (1.25 + 0.15 * (fbm((x, y, z), 4, 3)[..., None] - 0.5))
    img = np.where(ice, np.array([235, 240, 250]), img)
    cl = fbm((x * 1.3, y * 3.0, z * 1.3), 2.5, 6)
    a = np.clip((cl - 0.52) * 4, 0, 0.85)[..., None]
    save(img * (1 - a) + 255 * a, "terra.png")

    # Аріда: пустельна червона планета
    h = fbm((x, y, z), 2.5, 7)
    save(ramp(h, [(0, (90, 35, 20)), (0.45, (170, 80, 40)), (0.6, (210, 130, 70)), (1, (240, 200, 150))]), "arida.png")

    # Колос: газовий гігант зі смугами та вихором
    warp = fbm((x, y, z), 3.0, 5)
    band = 0.5 + 0.5 * np.sin(y * 14.0 + warp * 4.0)
    img = ramp(band, [(0, (150, 100, 60)), (0.35, (210, 170, 120)), (0.7, (235, 220, 190)), (1, (180, 120, 80))])
    lon = np.arctan2(-z, x)
    spot = np.exp(-(((lon - 1.0) / 0.25) ** 2 + ((y + 0.35) / 0.08) ** 2))[..., None]
    save(img * (1 - spot) + np.array([200, 80, 50]) * spot, "colossus.png")

    # Кріос: крижана планета
    h = fbm((x, y, z), 3.0, 6)
    cracks = np.abs(fbm((x, y, z), 5.0, 4) - 0.5) < 0.015
    img = ramp(h, [(0, (150, 190, 220)), (0.5, (205, 230, 245)), (1, (250, 252, 255))])
    img[cracks] = (90, 140, 190)
    save(img, "kryos.png")

    # Супутники: кратерована поверхня
    h = fbm((x, y, z), 4.0, 6)
    img = ramp(h, [(0, (70, 70, 72)), (1, (190, 188, 185))])
    crng = np.random.default_rng(7)
    for _ in range(60):
        c = crng.normal(size=3); c /= np.linalg.norm(c)
        r = crng.uniform(0.03, 0.15)
        d = np.arccos(np.clip(x * c[0] + y * c[1] + z * c[2], -1, 1))
        rim = np.exp(-((d - r) / (r * 0.18)) ** 2)
        img = img * (1 - 0.35 * (d < r)[..., None]) + 60 * rim[..., None]
    save(img, "moon.png")

    # Астероїд: каміння (бесшовна сферична текстура)
    h = fbm((x, y, z), 6.0, 6)
    save(ramp(h, [(0, (50, 45, 40)), (0.6, (110, 100, 90)), (1, (160, 150, 135))]), "rock.png")


def ring_texture():
    u = np.linspace(0, 1, 512)
    bands = 0.5 + 0.5 * np.sin(u * 90) * np.sin(u * 23 + 1)
    alpha = np.clip(0.25 + 0.75 * bands, 0, 1)
    alpha[(u > 0.55) & (u < 0.6)] *= 0.08          # щілина Кассіні
    alpha *= np.clip(u * 12, 0, 1) * np.clip((1 - u) * 12, 0, 1)
    col = ramp(bands, [(0, (150, 120, 90)), (1, (235, 215, 180))])
    rgba = np.concatenate([col, (alpha * 255)[:, None]], axis=1)
    img = np.repeat(rgba[None, :, :], 16, axis=0)
    Image.fromarray(img.astype(np.uint8), "RGBA").save(os.path.join(TEX, "ring.png"))
    print("texture ring.png")


def metal_texture():
    s = 512
    yy, xx = np.mgrid[0:s, 0:s] / s
    n = fbm((xx * 4, yy * 4, np.zeros_like(xx)), 4, 4)
    base = 150 + 50 * (n[..., None] - 0.5) + np.zeros((s, s, 3))
    seams = ((xx * 8) % 1 < 0.02) | ((yy * 6) % 1 < 0.02)
    base[seams] = 70
    stripe = (yy > 0.45) & (yy < 0.55)
    base[stripe] = (200, 60, 40)
    base[(yy > 0.47) & (yy < 0.53)] = (230, 200, 60)
    save(base, "metal.png")


def skybox():
    s = 1024
    t, sx = np.mgrid[0:s, 0:s]
    a = (sx + 0.5) / s * 2 - 1
    b = (t + 0.5) / s * 2 - 1
    faces = {
        "right": (np.ones_like(a), -b, -a),
        "left": (-np.ones_like(a), -b, a),
        "top": (a, np.ones_like(a), b),
        "bottom": (a, -np.ones_like(a), -b),
        "front": (a, -b, np.ones_like(a)),
        "back": (-a, -b, -np.ones_like(a)),
    }
    srng = np.random.default_rng(11)
    stars = srng.normal(size=(9000, 3))
    stars /= np.linalg.norm(stars, axis=1)[:, None]
    mags = srng.uniform(0, 1, 9000) ** 6
    tints = srng.choice([0, 1, 2], 9000, p=[0.7, 0.2, 0.1])
    tint_col = np.array([[1, 1, 1], [0.7, 0.8, 1.0], [1.0, 0.8, 0.6]])
    for name, (x, y, z) in faces.items():
        l = np.sqrt(x * x + y * y + z * z)
        dx, dy, dz = x / l, y / l, z / l
        neb = fbm((dx, dy, dz), 1.5, 6)
        neb2 = fbm((dx + 5, dy, dz), 2.0, 5)
        band = np.exp(-((dy * 0.8 + dx * 0.4) ** 2) / 0.08)
        img = np.zeros((s, s, 3))
        img += (np.clip(neb - 0.45, 0, 1) * 2.2 * band)[..., None] * np.array([90, 40, 120])
        img += (np.clip(neb2 - 0.5, 0, 1) * 2.0 * band)[..., None] * np.array([30, 70, 130])
        # проєкція зірок на грань
        for st, m, tc in zip(stars, mags, tints):
            ax = {"right": 0, "left": 0, "top": 1, "bottom": 1, "front": 2, "back": 2}[name]
            sign = 1 if name in ("right", "top", "front") else -1
            if st[ax] * sign <= max(abs(st[(ax + 1) % 3]), abs(st[(ax + 2) % 3])):
                continue
            p = st / abs(st[ax])
            if name == "right":   fa, fb = -p[2], -p[1]
            elif name == "left":  fa, fb = p[2], -p[1]
            elif name == "top":   fa, fb = p[0], p[2]
            elif name == "bottom": fa, fb = p[0], -p[2]
            elif name == "front": fa, fb = p[0], -p[1]
            else:                 fa, fb = -p[0], -p[1]
            px, py = (fa + 1) / 2 * s, (fb + 1) / 2 * s
            r = 1 + int(m * 3)
            x0, x1 = max(int(px) - r, 0), min(int(px) + r + 1, s)
            y0, y1 = max(int(py) - r, 0), min(int(py) + r + 1, s)
            if x0 >= x1 or y0 >= y1:
                continue
            gy, gx = np.mgrid[y0:y1, x0:x1]
            g = np.exp(-((gx - px) ** 2 + (gy - py) ** 2) / (0.35 + m * 1.5))
            img[y0:y1, x0:x1] += (g * (60 + 195 * m))[..., None] * tint_col[tc]
        Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).save(os.path.join(SKY, name + ".png"))
        print("skybox", name)


# ---------------------------------------------------------------- моделі
def write_obj(name, verts, uvs, norms, faces, comment):
    with open(os.path.join(MODELS, name), "w") as f:
        f.write(f"# {comment}\n")
        for v in verts: f.write("v %.5f %.5f %.5f\n" % tuple(v))
        for t in uvs: f.write("vt %.5f %.5f\n" % tuple(t))
        for n in norms: f.write("vn %.5f %.5f %.5f\n" % tuple(n))
        for tri in faces:
            f.write("f " + " ".join("%d/%d/%d" % (a + 1, b + 1, c + 1) for a, b, c in tri) + "\n")
    print("model", name, len(faces), "triangles")


def sphere_obj():
    seg, rings = 64, 32
    V, T, N, F = [], [], [], []
    for j in range(rings + 1):
        v = j / rings
        lat = (v - 0.5) * math.pi
        for i in range(seg + 1):
            u = i / seg
            lon = u * 2 * math.pi
            p = (math.cos(lat) * math.cos(lon), math.sin(lat), -math.cos(lat) * math.sin(lon))
            V.append(p); N.append(p); T.append((u, v))
    for j in range(rings):
        for i in range(seg):
            a = j * (seg + 1) + i
            b, c, d = a + 1, a + seg + 1, a + seg + 2
            F.append([(a, a, a), (b, b, b), (d, d, d)])
            F.append([(a, a, a), (d, d, d), (c, c, c)])
    write_obj("sphere.obj", V, T, N, F, "UV-sphere, radius 1")


def ring_obj():
    seg, r0, r1 = 128, 0.55, 1.0
    V, T, N, F = [], [], [(0, 1, 0), (0, -1, 0)], []
    for i in range(seg + 1):
        a = i / seg * 2 * math.pi
        for r, u in ((r0, 0.0), (r1, 1.0)):
            V.append((r * math.cos(a), 0, -r * math.sin(a)))
            T.append((u, i / seg))
    for i in range(seg):
        a, b, c, d = 2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 3
        F.append([(a, a, 0), (b, b, 0), (d, d, 0)]); F.append([(a, a, 0), (d, d, 0), (c, c, 0)])
        F.append([(a, a, 1), (d, d, 1), (b, b, 1)]); F.append([(a, a, 1), (c, c, 1), (d, d, 1)])
    write_obj("ring.obj", V, T, N, F, "Planet ring (annulus), outer radius 1, double sided")


def asteroid_obj():
    t = (1 + 5 ** 0.5) / 2
    verts = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
             (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    verts = [np.array(v) / np.linalg.norm(v) for v in verts]
    faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2),
             (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5),
             (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
    for _ in range(2):
        cache, nf = {}, []
        def mid(a, b):
            k = (min(a, b), max(a, b))
            if k not in cache:
                m = verts[a] + verts[b]
                verts.append(m / np.linalg.norm(m)); cache[k] = len(verts) - 1
            return cache[k]
        for a, b, c in faces:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            nf += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        faces = nf
    P = np.array(verts)
    d = fbm((P[:, 0] + 3, P[:, 1], P[:, 2]), 1.8, 4)
    P = P * (0.65 + 0.7 * d)[:, None] * np.array([1.0, 0.75, 0.85])
    Nn = np.zeros_like(P)
    for a, b, c in faces:
        n = np.cross(P[b] - P[a], P[c] - P[a]); Nn[a] += n; Nn[b] += n; Nn[c] += n
    Nn /= np.linalg.norm(Nn, axis=1)[:, None]
    U = [((math.atan2(-p[2], p[0]) / (2 * math.pi)) % 1.0, math.asin(np.clip(p[1] / np.linalg.norm(p), -1, 1)) / math.pi + 0.5) for p in P]
    write_obj("asteroid.obj", P, U, Nn, [[(i, i, i) for i in f] for f in faces], "Displaced icosphere asteroid")


def ship_obj():
    V, T, N, F = [], [], [], []

    def quad(p):  # p - 4 точки по колу
        tri(p[0], p[1], p[2]); tri(p[0], p[2], p[3])

    def tri(a, b, c):
        a, b, c = map(np.array, (a, b, c))
        n = np.cross(b - a, c - a)
        if np.linalg.norm(n) < 1e-9: return
        n /= np.linalg.norm(n)
        ax = np.argmax(np.abs(n))
        i0 = len(V); N.append(n); ni = len(N) - 1
        for p in (a, b, c):
            V.append(p)
            uv = [(p[1], p[2]), (p[0], p[2]), (p[0], p[1])][ax]
            T.append((uv[0] * 0.5 + 0.5, uv[1] * 0.5 + 0.5))
        F.append([(i0, i0, ni), (i0 + 1, i0 + 1, ni), (i0 + 2, i0 + 2, ni)])

    def frustum(z0, w0, h0, z1, w1, h1, cx=0.0, cy=0.0, ngon=4):
        r = [(cx + w0 * math.cos(2 * math.pi * k / ngon + math.pi / ngon), cy + h0 * math.sin(2 * math.pi * k / ngon + math.pi / ngon), z0) for k in range(ngon)]
        f = [(cx + w1 * math.cos(2 * math.pi * k / ngon + math.pi / ngon), cy + h1 * math.sin(2 * math.pi * k / ngon + math.pi / ngon), z1) for k in range(ngon)]
        for k in range(ngon):
            k2 = (k + 1) % ngon
            quad([r[k], r[k2], f[k2], f[k]])
        for k in range(1, ngon - 1):
            tri(r[0], r[k + 1], r[k]); tri(f[0], f[k], f[k + 1])

    # ніс корабля спрямований у -Z
    frustum(0.9, 0.35, 0.25, -0.6, 0.30, 0.22, ngon=8)       # фюзеляж
    frustum(-0.6, 0.30, 0.22, -1.5, 0.02, 0.02, ngon=8)      # носовий конус
    frustum(-0.55, 0.16, 0.12, -0.95, 0.05, 0.04, cy=0.22, ngon=6)   # кабіна
    for s in (-1, 1):
        # крила: плаский трапецієподібний клин
        frustum(0.7, 0.05, 0.04, -0.2, 0.05, 0.03, cx=s * 0.3, ngon=4)
        wing = [(s * 0.3, 0, 0.7), (s * 1.3, 0, 0.85), (s * 1.3, 0, 0.55), (s * 0.3, 0, -0.3)]
        up = [(p[0], p[1] + 0.04, p[2]) for p in wing]
        dn = [(p[0], p[1] - 0.04, p[2]) for p in wing]
        if s > 0:
            quad(up[::-1]); quad(dn)
        else:
            quad(up); quad(dn[::-1])
        for k in range(4):
            k2 = (k + 1) % 4
            quad([dn[k], dn[k2], up[k2], up[k]] if s > 0 else [up[k], up[k2], dn[k2], dn[k]])
        frustum(1.1, 0.14, 0.14, 0.2, 0.12, 0.12, cx=s * 1.3, ngon=10)  # двигуни
    frustum(0.9, 0.04, 0.02, 0.3, 0.04, 0.02, cy=0.25, ngon=4)        # основа кіля
    fin = [(0, 0.25, 0.9), (0, 0.75, 1.0), (0, 0.25, 0.3)]
    tri(*fin); tri(fin[0], fin[2], fin[1])
    write_obj("ship.obj", V, T, N, F, "Low-poly scout ship, nose to -Z")


if __name__ == "__main__":
    sphere_obj(); ring_obj(); asteroid_obj(); ship_obj()
    planet_textures(); ring_texture(); metal_texture(); skybox()
