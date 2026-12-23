# Procedural Combat Scars - what the makers of our objects share (0.9.43): soft noise that tiles, textures with their smaller sizes, models saved and read again
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
import struct
from pathlib import Path
import numpy as np


def noise(size, cells_x, cells_y, seed, octaves=4):  # 0 to 1, tiles both ways
    rng = np.random.default_rng(seed)
    out, amp, total = np.zeros((size, size)), 1.0, 0.0
    for _ in range(octaves):
        g = rng.random((cells_y, cells_x))
        y, x = np.mgrid[0:size, 0:size]
        fx, fy = x / size * cells_x, y / size * cells_y
        ix, iy = fx.astype(int), fy.astype(int)
        tx, ty = fx - ix, fy - iy
        tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
        a, b = g[iy % cells_y, ix % cells_x], g[iy % cells_y, (ix + 1) % cells_x]
        c, d = g[(iy + 1) % cells_y, ix % cells_x], g[(iy + 1) % cells_y, (ix + 1) % cells_x]
        out += amp * ((a * (1 - tx) + b * tx) * (1 - ty) + (c * (1 - tx) + d * tx) * ty)
        total += amp
        amp *= 0.5
        cells_x, cells_y = min(cells_x * 2, size), min(cells_y * 2, size)
    return out / total


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return a + (b - a) * t[..., None]


def dds(path, rgba):  # uncompressed BGRA, with its smaller sizes; rgba: size x size x 4, 0 to 255
    img, levels = np.asarray(rgba, float), []
    size = img.shape[0]
    while True:
        levels.append(np.clip(img[..., [2, 1, 0, 3]] + .5, 0, 255).astype(np.uint8).tobytes())
        if img.shape[0] == 1:
            break
        img = (img[0::2, 0::2] + img[1::2, 0::2] + img[0::2, 1::2] + img[1::2, 1::2]) / 4
    head = b'DDS ' + struct.pack('<7I', 124, 0x2100F, size, size, size * 4, 0, len(levels)) + b'\0' * 44 + struct.pack('<8I', 32, 0x41, 0, 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000) + struct.pack('<5I', 0x401008, 0, 0, 0, 0)
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(head + b''.join(levels))


def normals(height, strength, shine):  # a normal map from a height; its alpha: how much it shines (0 to 255, a number or a picture)
    gx, gy = np.roll(height, -1, 1) - np.roll(height, 1, 1), np.roll(height, -1, 0) - np.roll(height, 1, 0)
    n = np.dstack([-gx * strength, -gy * strength, np.ones_like(height)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return np.dstack([128 + 127 * n, np.broadcast_to(np.asarray(shine, float), height.shape)])


class Mesh:
    def __init__(self):
        self.V, self.N, self.U, self.T = [], [], [], []

    def add(self, p, n, uv):
        self.V.append(tuple(map(float, p))); self.N.append(tuple(map(float, n))); self.U.append(tuple(map(float, uv)))
        return len(self.V) - 1

    def grid(self, rows):  # rows of points already added, side by side
        for a, b in zip(rows, rows[1:]):
            for i in range(len(a) - 1):
                self.T += [(a[i], a[i + 1], b[i]), (a[i + 1], b[i + 1], b[i])]

    def smooth(self, rows, uv, closed=False, flip=False):  # rows of plain points: their normals worked out; uv(row, column)
        P = np.array(rows, float)
        du = np.gradient(P, axis=1)
        if closed:
            du[:, 0] = du[:, -1] = (P[:, 1] - P[:, -2]) / 2
        n = np.cross(du, np.gradient(P, axis=0))
        n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-9)
        n = -n if flip else n
        self.grid([[self.add(P[r, c], n[r, c], uv(r, c)) for c in range(P.shape[1])] for r in range(P.shape[0])])

    def turn(self):  # every face the way of its normals
        for i, (a, b, c) in enumerate(self.T):
            p, q, r = (np.array(self.V[k]) for k in (a, b, c))
            if np.dot(np.cross(q - p, r - p), np.array(self.N[a]) + self.N[b] + self.N[c]) < 0:
                self.T[i] = (a, c, b)

    def save(self, target, name, shape_name, texture):
        from pyn.pynifly import NifFile
        self.turn()
        assert len(self.V) < 65000
        target = Path(target)
        target.parent.mkdir(parents=True, exist_ok=True)
        nif = NifFile()
        nif.initialize('SKYRIMSE', str(target), 'BSFadeNode', name)
        shape = nif.createShapeFromData(shape_name, self.V, self.T, self.U, self.N)
        shape.set_texture('Diffuse', f'textures\\PCS\\{texture}.dds')
        shape.set_texture('Normal', f'textures\\PCS\\{texture}_n.dds')
        shape.save_shader_attributes()
        nif.save()
        s = NifFile(str(target)).shapes[0]  # read again: what the game will read
        print(name, s.blockname, len(s.verts), 'verts', len(s.tris), 'tris', 'box', [round(min(v[k] for v in s.verts), 1) for k in range(3)], [round(max(v[k] for v in s.verts), 1) for k in range(3)])
