# Procedural Combat Scars - makes our pot of balm: meshes\PCS\BalmPot.nif and its two textures (0.9.39; made again finer in 0.9.43)
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
#
# python make_pot.py <folder of PyNifly (io_scene_nifly)> <output folder: plugin\data>
# In the hand's own axes as src\Roll.cpp lays them: z out of the palm. A small pot of clay turned by hand, a glaze that ran down its sides, a cord
# round its neck, open, the balm in it with the furrow a finger left.
import math, sys
from pathlib import Path

sys.path.insert(0, sys.argv[1])
import numpy as np
from craft import Mesh, dds, mix, noise, normals, step

out = Path(sys.argv[2])
N, S = 40, 512
# the outline, bottom to top then inside (radius, height), in game units (about 9 cm high); made round by a curve through them
KEYS = [(1.9, 0.0), (2.25, .10), (2.6, .55), (2.95, 1.6), (3.08, 2.7), (3.0, 3.8), (2.62, 4.8), (2.2, 5.4), (2.08, 5.8), (2.22, 6.15), (2.42, 6.4), (2.42, 6.62), (2.24, 6.72), (2.02, 6.6), (1.92, 6.2), (1.95, 5.3)]
prof = []
for i in range(len(KEYS) - 1):
    p0, p1, p2, p3 = (np.array(KEYS[min(max(i + k, 0), len(KEYS) - 1)]) for k in (-1, 0, 1, 2))
    for t in (0, 1 / 3, 2 / 3):
        prof.append(.5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t ** 3))
prof.append(np.array(KEYS[-1]))
long = np.cumsum([0] + [np.hypot(*(b - a)) for a, b in zip(prof, prof[1:])]); long /= long[-1]


def ring(r, z):  # turned by hand: not quite round, a throwing ridge here and there
    row = []
    for i in range(N + 1):
        a = 2 * math.pi * i / N
        q = r * (1 + .012 * math.sin(2 * a + z * .5) + .006 * math.sin(5 * a + 1.3 * z) + .007 * math.sin(z * 7.5))
        row.append((q * math.cos(a), q * math.sin(a), z))
    return row


m = Mesh()
m.smooth([ring(*p) for p in prof], lambda r, c: (c / N, .01 + .48 * long[r]), closed=True)
c = m.add((0, 0, 0), (0, 0, -1), (.5, .012))  # its foot
foot = [m.add((1.9 * math.cos(2 * math.pi * i / N), 1.9 * math.sin(2 * math.pi * i / N), 0), (0, 0, -1), (i / N, .012)) for i in range(N + 1)]
m.T += [(c, foot[i], foot[i + 1]) for i in range(N)]
# the balm: a soft mound, a finger's furrow across it, drawn up against one side
rows = []
for k in range(15):
    r, row = 1.97 * k / 14, []
    for i in range(N + 1):
        a = 2 * math.pi * i / N
        x, y = r * math.cos(a), r * math.sin(a)
        way = y - .35 * math.sin(x * 1.5)
        row.append((x, y, 5.72 + .16 * math.cos(r * 1.3) - .42 * math.exp(-(way / .42) ** 2) * (1 - (r / 1.97) ** 4) + .20 * math.exp(-((abs(way) - .75) / .28) ** 2) * (1 - (r / 1.97) ** 2) + .05 * math.sin(4 * a + r * 2)))
    rows.append(row)
m.smooth(rows, lambda r, c: (.25 + .235 * r / 14 * math.cos(2 * math.pi * c / N), .75 + .235 * r / 14 * math.sin(2 * math.pi * c / N)), closed=True, flip=True)


# the cord round the neck, twice, and its knot with two short ends
def cord(path, thick, turns):
    P = np.array(path, float); d = np.gradient(P, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True); rows = []
    for p, t in zip(P, d):
        u = np.cross(t, (0, 0, 1)); u = u / np.linalg.norm(u) if np.linalg.norm(u) > 1e-3 else np.array((1., 0, 0)); v = np.cross(u, t)
        rows.append([p + thick * (math.cos(2 * math.pi * k / 7) * u + math.sin(2 * math.pi * k / 7) * v) for k in range(8)])
    m.smooth(rows, lambda r, c: (.52 + .46 * c / 7, .52 + (r / len(rows) * turns) % 1 * .0 + .46 * (r / (len(rows) - 1))), closed=True)


cord([(2.24 * math.cos(a), 2.24 * math.sin(a), 5.52 + .26 * a / (2 * math.pi)) for a in np.linspace(0, 4.1 * math.pi, 84)], .13, 12)
cord([(2.36 + .16 * math.cos(a), .16 * math.sin(a) + .05, 5.68 + .10 * math.sin(2 * a)) for a in np.linspace(0, 2 * math.pi, 16)], .12, 2)
cord([(2.42 + .75 * t, .15 + .35 * t, 5.62 - 1.0 * t * t) for t in np.linspace(0, 1, 9)], .10, 2)
cord([(2.42 + .70 * t, -.05 - .55 * t, 5.60 - .8 * t * t) for t in np.linspace(0, 1, 9)], .10, 2)

y, x = np.mgrid[0:S, 0:S]
fine, big, streak = noise(S, 64, 64, 1, 3), noise(S, 8, 8, 2), noise(S, 24, 4, 3)
v = y / (S / 2)  # the clay: the upper half, foot to lip then inside
rings = .5 + .5 * np.sin(v * 95 + 3 * big)
clay = mix(mix(np.full((S, S, 3), (146, 98, 66.)), np.full((S, S, 3), (176, 128, 90.)), big), np.full((S, S, 3), (104, 68, 46.)), .5 * step(.62, .80, fine))
drip = .36 - .20 * step(.45, .80, noise(S, 14, 14, 9, 1)[S // 3][None, :].repeat(S, 0)) + .03 * (streak - .5)  # where the glaze stopped as it ran down
glazed = step(drip - .006, drip + .006, v)
glaze = mix(np.full((S, S, 3), (62, 82, 56.)), np.full((S, S, 3), (112, 124, 78.)), np.clip(.2 + 1.1 * (streak - .3) + .3 * (rings - .5), 0, 1))
glaze = mix(glaze, np.full((S, S, 3), (150, 116, 72.)), .75 * step(.66, .72, v) * step(.80, .74, v))  # thin on the lip: the clay shows
bead = np.exp(-((v - drip - .012) / .012) ** 2)  # the thick edge of the run
rgb = mix(clay * (.90 + .10 * rings)[..., None], glaze * (1 - .28 * bead)[..., None], glazed)
rgb *= (.72 + .28 * step(.0, .10, v))[..., None] * (1 - .22 * np.exp(-((v - .565) / .03) ** 2))[..., None]  # dark at the foot and under the cord
hgt = .010 * rings + .05 * fine * (1 - glazed) + .16 * glazed + .10 * bead
shine = 10 + 150 * glazed
low, left = y >= S // 2, x < S // 2
d = np.hypot(x - S * .25, y - S * .75) / (S * .235)
b2 = noise(S, 32, 32, 5)
herbs = step(.73, .77, noise(S, 90, 90, 6, 1))
balm = mix(np.full((S, S, 3), (232, 208, 140.)), np.full((S, S, 3), (246, 232, 182.)), b2) * (1 - .30 * step(.86, 1.0, d))[..., None]
balm = mix(balm, np.full((S, S, 3), (122, 132, 66.)), .65 * herbs)
twist = .5 + .5 * np.sin((x / S * 2 * 7 + y / S * 90) * 2 * math.pi)
rope = mix(np.full((S, S, 3), (120, 92, 58.)), np.full((S, S, 3), (198, 166, 116.)), twist * (.6 + .4 * fine))
for where, col, h_, sh in ((low & left, balm, .05 * b2 + .05 * herbs, 110.), (low & ~left, rope, .12 * twist, 8.)):
    rgb = np.where(where[..., None], col, rgb); hgt = np.where(where, h_, hgt); shine = np.where(where, sh, shine)
dds(out / 'textures/PCS/BalmPot.dds', np.dstack([rgb, np.full((S, S), 255.)]))
dds(out / 'textures/PCS/BalmPot_n.dds', normals(hgt, 5.0, shine))
m.save(out / 'meshes/PCS/BalmPot.nif', 'BalmPot', 'PCSPot', 'BalmPot')
