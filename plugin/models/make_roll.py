# Procedural Combat Scars - makes our roll of bandage: meshes\PCS\BandageRoll.nif and its two textures (0.9.37; made again finer in 0.9.43)
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
#
# python make_roll.py <folder of PyNifly (io_scene_nifly)> <output folder: plugin\data>
# In the hand's own axes as src\Roll.cpp lays them: x the fingers, y across the palm, z out of the palm. One long band of linen rolled on itself (a
# spiral, its turns seen at both ends, none quite level with the next), and its free end, a little slack, frayed.
import math, random, sys
from pathlib import Path

sys.path.insert(0, sys.argv[1])
import numpy as np
from craft import Mesh, dds, mix, noise, normals, step

out = Path(sys.argv[2])
R, HALF, S, TURNS, THICK = 2.4, 1.75, 512, 9, .22  # as wide as the band that Field.hlsli (PCS_Wrap) paints on the skin, its linen, its creases
rnd = random.Random(7)
m = Mesh()
off = [rnd.uniform(-.07, .07) for _ in range(TURNS + 2)]


def side(turn):  # how far that turn sticks out at the ends
    k = int(turn); t = turn - k
    return off[k] * (1 - t) + off[k + 1] * t


# the outer turn, a spiral that ends in a step where the band leaves it (at +x, going to +z)
A = np.linspace(-2 * math.pi, 0, 57)
rad = lambda a: R + THICK * .9 * a / (2 * math.pi) + .025 * math.sin(3 * a) + .015 * math.sin(7 * a + 1)
rows = [[(rad(a) * math.cos(a), y, rad(a) * math.sin(a)) for y in np.linspace(-HALF, HALF, 9)] for a in A]
m.smooth(rows, lambda r, c: (2.0 * r / 56, .01 + .48 * c / 8))
# both ends: every turn a flat ribbon a little higher or lower than the next, with its thickness
n = 28
for s in (-1, 1):
    for k in range(TURNS):
        r1 = R - THICK * .9 * k - .02; r0 = max(r1 - THICK * .98, .05); lift = off[k]
        up, wall = [[], []], [[], []]
        for i in range(n + 1):
            a = 2 * math.pi * i / n; w = .02 * math.sin(4 * a + k)
            e = lambda r: ((r + w) * math.cos(a), s * (HALF + lift + (.03 if r == r0 else 0)), (r + w) * math.sin(a))
            for j, r in enumerate((r1, r0)):
                up[j].append(m.add(e(r), (0, s, 0), (2.0 * i / n, .52 + .10 * j)))
            for j, y in enumerate((0, -.45)):
                q = e(r1); wall[j].append(m.add((q[0], q[1] + s * y, q[2]), (math.cos(a), 0, math.sin(a)), (2.0 * i / n, .64 + .06 * j)))
        m.grid(up); m.grid(wall)
        inner = [[m.add(((r0 + 0) * math.cos(2 * math.pi * i / n), s * (HALF + lift + .03 + y), r0 * math.sin(2 * math.pi * i / n)), (-math.cos(2 * math.pi * i / n), 0, -math.sin(2 * math.pi * i / n)), (2.0 * i / n, .72 + .06 * j)) for i in range(n + 1)] for j, y in enumerate((0, -.45))]
        m.grid(inner)
    c = m.add((0, s * (HALF - .16), 0), (0, s, 0), (.5, .90))  # the hollow in the middle, in its own shadow
    ring = [m.add((R * math.cos(2 * math.pi * i / n), s * (HALF - .16), R * math.sin(2 * math.pi * i / n)), (0, s, 0), (i / n, .90)) for i in range(n + 1)]
    m.T += [(c, ring[i], ring[i + 1]) for i in range(n)]
# the free end: leaves the roll along it, falls away in a soft wave, its edge frayed
K, C, L = 16, 13, 6.4
fray = [rnd.uniform(-.14, .14) for _ in range(C)]
for face in (1, -1):
    rows = []
    for k in range(K + 1):
        t = k / K
        row = []
        for c in range(C):
            y = -HALF * .97 + 2 * HALF * .97 * c / (C - 1); l = L * t + (fray[c] if k == K else 0)
            bend = -1.9 * t * t + .28 * math.sin(t * 5.2) + .10 * math.sin(y * 1.1 + t * 3) * t
            row.append((R + .03 + bend + .025 * face, y * (1 - .05 * t), l * (1 - .10 * t)))
        rows.append(row)
    m.smooth(rows, lambda r, c: (1.4 * r / K, .01 + .48 * c / (C - 1)), flip=face < 0)

y, x = np.mgrid[0:S, 0:S]
fine, big = noise(S, 128, 128, 1, 2), noise(S, 6, 6, 2)
wx, wy = 1.5 * noise(S, 8, 32, 3), 1.5 * noise(S, 32, 8, 4)
P = 64  # threads across the picture
th = lambda q: .5 + .5 * np.cos(2 * math.pi * q)
u, v = x / S * P + .25 * wx, y / S * P + .25 * wy
over = ((np.floor(u) + np.floor(v)) % 2)  # which thread is on top
weave = np.where(over > 0, th(u + .5) * (.55 + .45 * th((v + .5))), th(v + .5) * (.55 + .45 * th(u + .5)))
slub = step(.60, .80, noise(S, 6, 128, 8, 2)) * .5 + step(.60, .80, noise(S, 128, 6, 9, 2)) * .5  # thicker threads
crease = step(.50, .80, noise(S, 4, 26, 12, 2))  # along the cloth, where it was pulled tight
s_ = .80 + .16 * weave + .05 * slub - .05 * fine - .13 * crease
hem = np.minimum(y, S // 2 - 1 - y) / (S / 2)
s_ = np.where(y < S // 2, s_ * (.86 + .14 * step(.0, .02, hem)) * (1 - .10 * np.exp(-((hem - .045) / .008) ** 2)), s_)
ends = (y >= S // 2) & (y < S * .635)  # the edge of a turn seen from the side: threads cut across, darker towards the next one
s_ = np.where(ends, (1.0 - .26 * step(.555, .625, y / S)) * (.86 + .14 * th(u)), s_)
s_ = np.where((y >= S * .635) & (y < S * .80), .80 + .10 * weave, s_)
s_ = np.where(y >= S * .80, .60, s_)
rgb = mix(np.full((S, S, 3), (204, 187, 156.)), np.full((S, S, 3), (240, 227, 199.)), big) * s_[..., None]
dds(out / 'textures/PCS/BandageRoll.dds', np.dstack([rgb, np.full((S, S), 255.)]))
dds(out / 'textures/PCS/BandageRoll_n.dds', normals(.16 * weave + .06 * slub - .22 * crease, 3.0, 12.))
m.save(out / 'meshes/PCS/BandageRoll.nif', 'BandageRoll', 'PCSRoll', 'BandageRoll')
