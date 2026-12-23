# Procedural Combat Scars - makes what a deep wound is held with (0.9.41): an arm sling, splints for a forearm and a shin. meshes\PCS\Sling*.nif,
# Splint*.nif and their two textures
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
#
# python make_gear.py <folder of PyNifly (io_scene_nifly)> <gear.json> <output folder: plugin\data>
# gear.json: made in Blender on the game's skeleton (work\anim\make_blessures.py, pose "echarpe", mode "objets"): each piece is already in the
# axes of the bone it hangs on (src\Gear.cpp attaches it there as it is), the sling as the arm is held in the pose of the sling.
import json, math, sys
from pathlib import Path

sys.path.insert(0, sys.argv[1])
import numpy as np
from craft import dds, mix, noise, normals, step

gear = json.load(open(sys.argv[2]))
out = Path(sys.argv[3])
NAMES = {'sling': 'SlingR', 'sling_other': 'SlingL', 'splint_arm': 'SplintArmL', 'splint_arm_other': 'SplintArmR', 'splint_leg': 'SplintLegL', 'splint_leg_other': 'SplintLegR'}

# 0.9.43, finer: linen with its threads and creases, a hem; the low right quarter: split wood, its grain along v, two knots
S = 512
y, x = np.mgrid[0:S, 0:S]
fine, big = noise(S, 128, 128, 1, 2), noise(S, 5, 5, 2)
th = lambda q: .5 + .5 * np.cos(2 * math.pi * q)
u, v = x / S * 80 + .3 * noise(S, 8, 32, 3), y / S * 80 + .3 * noise(S, 32, 8, 4)
weave = np.where((np.floor(u) + np.floor(v)) % 2 > 0, th(u + .5) * (.55 + .45 * th(v + .5)), th(v + .5) * (.55 + .45 * th(u + .5)))
crease = step(.50, .80, noise(S, 4, 22, 12, 2))
hem = np.minimum(y, np.abs(S * .47 - y)) / S
linen = (.80 + .15 * weave - .05 * fine - .12 * crease) * (1 - .12 * np.exp(-((hem - .02) / .005) ** 2))
rgb = mix(np.full((S, S, 3), (204, 187, 156.)), np.full((S, S, 3), (240, 227, 199.)), big) * linen[..., None]
hgt, shine = .14 * weave - .12 * crease, np.full((S, S), 12.)
wood = (x >= S // 2) & (y >= S // 2)
a, b = (x - S / 2) / (S / 2), (y - S / 2) / (S / 2)
knot = sum(np.exp(-(((a - p) / .10) ** 2 + ((b - q) / .05) ** 2)) for p, q in ((.35, .30), (.70, .72)))
grain = a * 11 + 1.1 * noise(S, 4, 4, 21, 2) + 1.6 * knot
rings = .5 + .5 * np.sin(grain * 2 * math.pi)
pores = step(.60, .85, noise(S, 128, 8, 22, 2))
w_ = .74 + .22 * rings - .22 * pores - .30 * step(.55, 1.0, knot)
wrgb = mix(np.full((S, S, 3), (128, 86, 50.)), np.full((S, S, 3), (182, 138, 90.)), np.clip(rings * .6 + .4 * big, 0, 1)) * w_[..., None]
rgb, hgt = np.where(wood[..., None], wrgb, rgb), np.where(wood, .10 * rings - .16 * pores, hgt)
shine = np.where(wood, 26., shine)
dds(out / 'textures/PCS/Gear.dds', np.dstack([rgb, np.full((S, S), 255.)]))
dds(out / 'textures/PCS/Gear_n.dds', normals(hgt, 3.5, shine))

from craft import Mesh  # noqa: E402
for key, name in NAMES.items():
    g, m = gear[key], Mesh()
    V, N, U = (np.array(g[k], float) for k in 'VNU')
    group = list(range(len(V)))  # which piece each point belongs to

    def root(k):
        while group[k] != k:
            k = group[k]
        return k
    for t in g['T']:
        for k in t[1:]:
            group[root(k)] = root(t[0])
    middle = {r: V[[k for k in range(len(V)) if root(k) == r]].mean(0) for r in {root(k) for k in range(len(V))}}
    seen = set()
    for t in g['T']:
        if tuple(sorted(t)) in seen:  # told once for each side
            continue
        seen.add(tuple(sorted(t)))
        if min(U[k][1] for k in t) > .5:  # wood: a flat box: each face its own way, out of it
            n = np.cross(V[t[1]] - V[t[0]], V[t[2]] - V[t[0]]); n /= np.linalg.norm(n) or 1
            n = n if np.dot(n, V[list(t)].mean(0) - middle[root(t[0])]) > 0 else -n
            m.T.append(tuple(m.add(V[k], n, U[k]) for k in t))
        else:  # cloth: seen, and lit, from both sides (0.9.43: its inside was lit as its outside: black)
            for s in (1, -1):
                m.T.append(tuple(m.add(V[k] + N[k] * .03 * s, N[k] * s, U[k]) for k in t))
    m.save(out / f'meshes/PCS/{name}.nif', name, 'PCS' + name, 'Gear')
