# Procedural Combat Scars - Care: what the brown bandage looks like off the skin (0.9.60): the roll in the hand, and the cloth of the object in the bag
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
#
# python make_brown.py <plugin\data> <plugin\care\data>     (after make_roll.py: the brown roll is the white one, dyed)
# The object in the bag keeps the game's own model of a linen wrap: only its cloth changes (care\gen: a texture set), and this one is ours.
import struct, sys
from pathlib import Path
import numpy as np
from craft import dds, noise, step

data, care = Path(sys.argv[1]), Path(sys.argv[2])
BROWN = np.array((.42, .29, .235))  # the middle of the four shades that Field.hlsli (PCS_Wrap) paints on the skin

# the roll: our white one's picture, dyed
raw = (data / 'textures/PCS/BandageRoll.dds').read_bytes()
S = struct.unpack('<I', raw[12:16])[0]
roll = np.frombuffer(raw, np.uint8, S * S * 4, 128).reshape(S, S, 4)[..., [2, 1, 0, 3]].astype(float)
roll[..., :3] *= BROWN
dds(care / 'textures/PCS/BandageRollBrown.dds', roll)

# and its model, which reads that picture: the path is longer, so its block's size in the header is told again
nif = bytearray((data / 'meshes/PCS/BandageRoll.nif').read_bytes())
was, now = b'textures\\PCS\\BandageRoll.dds', b'textures\\PCS\\BandageRollBrown.dds'
at = nif.index(b'\n') + 1 + 5
blocks = struct.unpack_from('<I', nif, at + 4)[0]
at += 12
for _ in range(3):
    at += 1 + nif[at]
types = []
kinds = struct.unpack_from('<H', nif, at)[0]
at += 2
for _ in range(kinds):
    n = struct.unpack_from('<I', nif, at)[0]
    types.append(bytes(nif[at + 4:at + 4 + n]))
    at += 4 + n
which = struct.unpack_from(f'<{blocks}H', nif, at)
sizes = at + 2 * blocks
i = next(k for k, t in enumerate(which) if types[t] == b'BSShaderTextureSet')
struct.pack_into('<I', nif, sizes + 4 * i, struct.unpack_from('<I', nif, sizes + 4 * i)[0] + len(now) - len(was))
where = nif.index(struct.pack('<I', len(was)) + was)
nif[where:where + 4 + len(was)] = struct.pack('<I', len(now)) + now
target = care / 'meshes/PCS/BandageRollBrown.nif'
target.parent.mkdir(parents=True, exist_ok=True)
target.write_bytes(nif)

# the cloth of the object: a tight weave, a hem, worn here and there, its edge a little frayed
S = 256
y, x = np.mgrid[0:S, 0:S]
th = lambda q: .5 + .5 * np.cos(2 * np.pi * q)
u, v = x / S * 64 + .4 * noise(S, 8, 32, 3), y / S * 64 + .4 * noise(S, 32, 8, 4)
weave = np.where((np.floor(u) + np.floor(v)) % 2 > 0, th(u + .5) * (.55 + .45 * th(v + .5)), th(v + .5) * (.55 + .45 * th(u + .5)))
crease, worn = step(.50, .80, noise(S, 5, 22, 12, 2)), noise(S, 5, 5, 2)
edge = np.minimum(np.minimum(x, S - 1 - x), np.minimum(y, S - 1 - y)) / S
light = (.74 + .26 * weave - .14 * crease) * (.86 + .28 * worn) * (.80 + .20 * step(.01, .05, edge)) * (1 - .16 * np.exp(-((edge - .07) / .006) ** 2))
rgb = np.array((232., 218, 190)) * BROWN * light[..., None]
cut = np.where(edge > .008 + .030 * noise(S, 40, 40, 5, 2), 255., 0.)
dds(care / 'textures/PCS/ClothBrown.dds', np.dstack([rgb, cut]))
print('roll', roll[..., :3].mean((0, 1)).round().tolist(), 'cloth', rgb[cut > 0].mean(0).round().tolist())
