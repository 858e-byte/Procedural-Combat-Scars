# Procedural Combat Scars - makes our roll of bandage: meshes\PCS\BandageRoll.nif and its two textures (0.9.37)
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
#
# python make_roll.py <folder of PyNifly (io_scene_nifly)> <output folder: plugin\data>
# In the hand's own axes as src\Roll.cpp lays them: x the fingers, y across the palm, z out of the palm. A roll of white cloth, and the end
# of the band going out of it, towards what is bandaged.
import math, random, struct, sys
from pathlib import Path

sys.path.insert(0, sys.argv[1])
out = Path(sys.argv[2])
R, HALF, N = 2.5, 3.6, 24  # the roll: its radius, half its width
V, T, U, NO = [], [], [], []


def add(p, n, uv):
    V.append(tuple(p)); NO.append(tuple(n)); U.append(tuple(uv)); return len(V) - 1


for i in range(N + 1):  # the side: the weave, the top half of the texture
    a = 2 * math.pi * i / N
    for y in (-HALF, HALF):
        add((R * math.cos(a), y, R * math.sin(a)), (math.cos(a), 0, math.sin(a)), (2 * i / N, 0.02 if y < 0 else 0.48))
for i in range(N):
    a, b, c, d = 2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 3
    T += [(a, b, c), (b, d, c)]
for s in (-1, 1):  # the two ends: the turns of the cloth, the low left quarter
    c0 = add((0, s * HALF, 0), (0, s, 0), (.25, .75))
    ring = [add((R * math.cos(2 * math.pi * i / N), s * HALF, R * math.sin(2 * math.pi * i / N)), (0, s, 0), (.25 + .23 * math.cos(2 * math.pi * i / N), .75 + .23 * math.sin(2 * math.pi * i / N))) for i in range(N + 1)]
    for i in range(N):
        T.append((c0, ring[i], ring[i + 1]) if s < 0 else (c0, ring[i + 1], ring[i]))
K, L = 10, 9.5  # the band: from the side of the roll, out of the palm, a little slack
for face in (1, -1):
    rows = []
    for k in range(K + 1):
        t = k / K
        x, z = R * .98 + .25 - 2.6 * t * t, L * t
        dx, dz = -5.2 * t / L, 1.0
        q = math.hypot(dx, dz); n = (dz / q * face, 0, -dx / q * face)
        rows.append([add((x + .06 * n[0], y, z + .06 * n[2]), n, (t * 1.4, .02 if y < 0 else .48)) for y in (-HALF * .94, HALF * .94)])
    for a, b in zip(rows, rows[1:]):
        T += [(a[0], b[0], a[1]), (a[1], b[0], b[1])] if face < 0 else [(a[0], a[1], b[0]), (a[1], b[1], b[0])]
for i, (a, b, c) in enumerate(T):  # every face turned the way of its normals
    p, q, r = V[a], V[b], V[c]
    e, f = [q[k] - p[k] for k in range(3)], [r[k] - p[k] for k in range(3)]
    g = (e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0])
    if sum(g[k] * NO[a][k] for k in range(3)) < 0:
        T[i] = (a, c, b)


def dds(path, pixel, size=128):  # uncompressed BGRA, with its smaller sizes
    img = [[pixel(x, y, size) for x in range(size)] for y in range(size)]
    levels = []
    while True:
        levels.append(b''.join(bytes((p[2], p[1], p[0], p[3])) for row in img for p in row))
        n = len(img)
        if n == 1:
            break
        img = [[tuple(sum(img[2 * y + j][2 * x + i][k] for i in (0, 1) for j in (0, 1)) // 4 for k in range(4)) for x in range(n // 2)] for y in range(n // 2)]
    head = b'DDS ' + struct.pack('<7I', 124, 0x2100F, size, size, size * 4, 0, len(levels)) + b'\0' * 44 + struct.pack('<8I', 32, 0x41, 0, 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000) + struct.pack('<5I', 0x401008, 0, 0, 0, 0)
    assert len(head) == 128
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(head + b''.join(levels))


rnd = random.Random(7)
noise = [[rnd.random() for _ in range(128)] for _ in range(128)]


def shade(x, y, n):  # 0 to 1
    if y < n // 2:
        return .93 + .05 * ((x // 2 + y // 2) % 2) - .05 * noise[y][x] - (.10 if y in (1, 2, n // 2 - 3, n // 2 - 2) else 0)  # threads, the edges sewn
    d = math.hypot(x - n * .25, y - n * .75) / (n * .23)
    return .80 + .14 * (.5 + .5 * math.cos(d * 7 * 2 * math.pi)) - .04 * noise[y][x]


def colour(x, y, n):
    s = max(0., min(1., shade(x, y, n)))
    return int(246 * s), int(241 * s), int(228 * s), 255


def normal(x, y, n):
    c = lambda v: max(0, min(255, int(v)))
    gx, gy = shade((x + 1) % n, y, n) - shade(x - 1, y, n), shade(x, (y + 1) % n, n) - shade(x, y - 1, n)
    return c(128 - 200 * gx), c(128 - 200 * gy), 250, 20  # its alpha: hardly shines


dds(out / 'textures/PCS/BandageRoll.dds', colour)
dds(out / 'textures/PCS/BandageRoll_n.dds', normal)

from pyn.pynifly import NifFile  # noqa: E402
target = out / 'meshes/PCS/BandageRoll.nif'
target.parent.mkdir(parents=True, exist_ok=True)
nif = NifFile()
nif.initialize('SKYRIMSE', str(target), 'BSFadeNode', 'BandageRoll')
shape = nif.createShapeFromData('PCSRoll', V, T, U, NO)
shape.set_texture('Diffuse', 'textures\\PCS\\BandageRoll.dds')
shape.set_texture('Normal', 'textures\\PCS\\BandageRoll_n.dds')
shape.save_shader_attributes()
nif.save()

again = NifFile(str(target))  # read again: what the game will read
s = again.shapes[0]
print(again.game, again.root.blockname, s.name, s.blockname, len(s.verts), 'verts', len(s.tris), 'tris', dict(s.textures))
print('box', [round(min(v[k] for v in s.verts), 1) for k in range(3)], [round(max(v[k] for v in s.verts), 1) for k in range(3)])
