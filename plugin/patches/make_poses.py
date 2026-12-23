# Procedural Combat Scars - makes the optional add-on of our own wounded poses (0.9.32): the clips and their OAR settings, in one zip
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
#
# python make_poses.py <folder of clips: NAME_D.hkx (right), NAME_G.hkx (left), in male and female> <output folder>
import json, sys, zipfile
from pathlib import Path

VERSION = '0.9.43'
clips, out = map(Path, sys.argv[1:3])
ROOT = 'meshes/actors/character/animations/OpenAnimationReplacer/ProceduralCombatScars'


def pcs(name, part, least):
    c = {'condition': name, 'requiredPlugin': 'ProceduralCombatScars', 'requiredVersion': VERSION + '.0', 'Part': part, 'Minimum severity': {'value': float(least)}}
    return c | ({'Open only': True} if name == 'PCS_Wound' else {})


def some(op, *cs):
    return {'condition': op, 'requiredVersion': '1.0.0.0', 'Conditions': list(cs)}


def chance(x):
    return {'condition': 'Random', 'requiredVersion': '2.3.0.0', 'State': {'scope': 'Local', 'shouldResetOnLoopOrEcho': True},
            'Minimum random value': {'value': 0.0}, 'Maximum random value': {'value': 1.0}, 'Comparison': '<', 'Numeric value': {'value': x}}


PLAYER = {'condition': 'IsActorBase', 'requiredVersion': '1.0.0.0', 'Actor base': {'pluginName': 'Skyrim.esm', 'formID': '7'}}
# the player: serious wounds too; the others: their deep ones only (nobody bandages them)
WHO = some('OR', PLAYER, pcs('PCS_Wound', 'any', 2))
# a deep wound: held all the time; a serious one: now and then (the loop is 8 s), the tired stance between
often = lambda part: some('OR', pcs('PCS_Worst', part, 2), chance(0.45))
limb = lambda side, *parts: some('OR', *[pcs('PCS_Wound', f'{side} {p}', 1) for p in parts])

ONE = {'poignet': ('Wrist', 'wrist'), 'coude': ('Elbow', 'elbow'), 'epaule': ('Shoulder', 'shoulder'), 'cuisse': ('Thigh', 'thigh'), 'jambe': ('Lower leg', 'shin'),
       'cotes': ('Ribs', 'ribs'), 'visage': ('Face', 'face'), 'cou': ('Neck', 'neck'), 'poitrine': ('Chest', 'chest')}
sets = []  # folder, clip, priority, conditions
sets.append(('Both arms', 'bras2_D', 2000041030, [WHO, limb('left', 'arm', 'hand'), limb('right', 'arm', 'hand'), some('OR', pcs('PCS_Worst', 'arm', 1), pcs('PCS_Worst', 'hand', 1))]))
sets.append(('Both legs', 'jambes2_D', 2000041031, [WHO, limb('left', 'leg', 'foot'), limb('right', 'leg', 'foot'), some('OR', pcs('PCS_Worst', 'leg', 1), pcs('PCS_Worst', 'foot', 1))]))
for clip, (name, part) in ONE.items():
    for side, letter in (('left', 'G'), ('right', 'D')):
        sets.append((f'{name} - {side}', f'{clip}_{letter}', 2000041020, [WHO, pcs('PCS_Worst', f'{side} {part}', 1), often(f'{side} {part}')]))
for clip, name, part in (('ventre', 'Belly', 'belly'), ('dos', 'Back', 'back'), ('front', 'Head', 'skull')):
    sets.append((name, f'{clip}_D', 2000041020, [WHO, pcs('PCS_Worst', part, 1), often(part)]))
sets.append(('Tired stance', 'repos_D', 2000041010, [WHO, pcs('PCS_Worst', 'any', 1)]))

# gestures, now and then, over the poses
def has(name, part, **more):
    return {'condition': name, 'requiredPlugin': 'ProceduralCombatScars', 'requiredVersion': VERSION + '.0', 'Part': part, **more}


for side, letter in (('left', 'G'), ('right', 'D')):
    sets.append((f'Bandage on the arm - {side}', f'bandage_{letter}', 2000041040, [PLAYER, some('OR', has('PCS_Bandaged', f'{side} arm'), has('PCS_Bandaged', f'{side} hand')), chance(0.10)]))
    sets.append((f'Burnt arm - {side}', f'brulure_{letter}', 2000041041, [WHO, some('OR', *[has('PCS_Burned', f'{side} {p}', **{'Open only': True}) for p in ('arm', 'hand')]), chance(0.40)]))
sets.append(('Bandage on the trunk', 'bandage_torse_D', 2000041040, [PLAYER, has('PCS_Bandaged', 'torso'), chance(0.10)]))
sets.append(('Blood on the hand', 'sang_D', 2000041042, [WHO, pcs('PCS_Worst', 'torso', 1), chance(0.12)]))
sets.append(('Poisoned', 'poison_D', 2000041043, [WHO, has('PCS_Poisoned', 'any'), chance(0.35)]))

# 0.9.34: a bandage put on, taken off: once, over everything else (the mod tells when: PCS_Treating)
def treats(action, *parts):
    return [some('OR', *[has('PCS_Treating', p, Action={'value': float(action)}) for p in parts])]


for action, clip, name in ((1, 'pose', 'Putting a bandage on'), (2, 'enleve', 'Taking a bandage off')):
    for side, letter in (('left', 'G'), ('right', 'D')):
        sets.append((f'{name} - {side} arm', f'{clip}_bras_{letter}', 2000041050, treats(action, f'{side} arm', f'{side} hand')))
        sets.append((f'{name} - {side} leg', f'{clip}_jambe_{letter}', 2000041050, treats(action, f'{side} leg', f'{side} foot')))
    sets.append((f'{name} - trunk', f'{clip}_torse_D', 2000041050, treats(action, 'torso', 'back')))
    sets.append((f'{name} - head', f'{clip}_tete_D', 2000041050, treats(action, 'head')))

for side, letter in (('left', 'G'), ('right', 'D')):  # 0.9.36: a balm: the pot in one hand, spread with the other
    for clip, name, parts in (('bras', 'arm', ('arm', 'hand')), ('jambe', 'leg', ('leg', 'foot')), ('torse', 'trunk', ('torso', 'back')), ('tete', 'head', ('head',))):
        sets.append((f'Spreading a balm - {side} {name}', f'baume_{clip}_{letter}', 2000041050, treats(3, *[f'{side} {p}' for p in parts])))

for side, letter in (('left', 'G'), ('right', 'D')):  # 0.9.41: the arm held in a sling (the DLL shows the sling then: src\Gear.cpp looks for this folder)
    sets.append((f'Arm in a sling - {side}', f'echarpe_{letter}', 2000041035, [has('PCS_Sling', f'{side} arm')]))

path = out / f'ProceduralCombatScars_Poses_{VERSION}.zip'
with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as z:
    z.writestr(f'{ROOT}/config.json', json.dumps({'name': 'Procedural Combat Scars - Poses', 'author': 'nozarashi001',
        'description': 'Standing poses by where the worst open wound is. Needs Procedural Combat Scars 0.9.43.'}, indent=4))
    for folder, clip, priority, conditions in sets:
        for sex in ('male', 'female'):
            src = clips / sex / f'{clip}.hkx'
            assert src.is_file() and src.stat().st_size > 2000, src
            z.write(src, f'{ROOT}/{folder}/{sex}/mt_idle.hkx')
        z.writestr(f'{ROOT}/{folder}/config.json', json.dumps({'name': folder, 'priority': priority, 'interruptible': True, 'hasCustomBlendTimeOnInterrupt': True, 'blendTimeOnInterrupt': 0.6,
            'replaceOnLoop': True, 'hasCustomBlendTimeOnLoop': True, 'blendTimeOnLoop': 0.6, 'conditions': conditions}, indent=4))
    z.writestr('ProceduralCombatScars_Poses.txt', f'''Procedural Combat Scars - Poses {VERSION}

Requires: Procedural Combat Scars {VERSION}, Open Animation Replacer 2.3 or later.
Standing still, weapons away, you hold the wound that hurts the most: wrist, elbow, shoulder, chest, ribs, belly, back, neck, head, face, thigh, lower
leg, both arms, both legs. Deep wounds all the time, serious ones now and then; until a bandage eases it or it closes to a scab.
A deep wound of the arm, bandaged: the arm rests in a sling (the sling is shown by the main mod, standing still).
Now and then: a bandage looked at and tightened, blood on the fingers, a burnt arm blown on, the sickness of a poison.
A bandage put on or taken off, a balm spread: you do it, once, when the menu is closed (standing, weapons away).
Others: their deep wounds only. Walking, running and fighting stay as they are: EVG Conditional Idles and Wounds Animations (with our
patches) go on there. All poses are our own work. Remove it at any time.
''')
print(path.name, len(sets), 'sets')
