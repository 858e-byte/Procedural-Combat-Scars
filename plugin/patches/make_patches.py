# Procedural Combat Scars - makes the optional animation patches: OAR user.json files only, none of the other mods' animations
# Copyright (C) 2026 nozarashi001
# SPDX-License-Identifier: GPL-3.0-or-later
#
# python make_patches.py <EVG Conditional Idles, extracted> <Wounds Animations, extracted> <output folder>
# OAR reads a folder's user.json in place of its config.json (OAR folders) or of its _conditions.txt (the older DAR folders).
import json, sys, zipfile
from pathlib import Path

VERSION = '0.9.35'
NEEDS = '0.9.28.0'  # the sides ("left arm")
evg, wounds, out = map(Path, sys.argv[1:4])
ANIMS = 'meshes/actors/character/animations'


def pcs(name, part, **more):
    return {'condition': name, 'requiredPlugin': 'ProceduralCombatScars', 'requiredVersion': NEEDS, 'Part': part, **more}


def no(c):
    return {'condition': c['condition'], **{k: v for k, v in c.items() if k != 'condition'}, 'negated': True}


def some(op, *cs):  # "OR", "AND"
    return {'condition': op, 'requiredVersion': '1.0.0.0', 'Conditions': list(cs)}


def wound(part, least):
    return pcs('PCS_Wound', part, **{'Minimum severity': {'value': float(least)}, 'Open only': True})


def hurting(least, *parts):
    # an open wound there. A bandage takes one degree off in the mod itself: a serious one is light then, and is eased at once; a deep one
    # is still serious: it hurts until it is a scab
    return some('OR', *[wound(p, least) for p in parts])


def bandaged(*parts):
    return some('OR', *[pcs('PCS_Bandaged', p) for p in parts])


def chance(x):
    return {'condition': 'Random', 'requiredVersion': '2.3.0.0', 'State': {'scope': 'Local', 'shouldResetOnLoopOrEcho': True},
            'Minimum random value': {'value': 0.0}, 'Maximum random value': {'value': 1.0}, 'Comparison': '<', 'Numeric value': {'value': x}}


PLAYER = {'condition': 'IsActorBase', 'requiredVersion': '1.0.0.0', 'Actor base': {'pluginName': 'Skyrim.esm', 'formID': '7'}}


FOLDERS = {}  # one installer (FOMOD), an option for each mod


def pack(name, files, readme):
    for rel, data in files.items():
        FOLDERS[f'{name}/{rel}'] = json.dumps(data, indent=4)
    FOLDERS[f'{name}/ProceduralCombatScars_{name}.txt'] = readme
    print(name, len(files), 'user.json')


# ---- EVG Conditional Idles: its injured set, below its health threshold OR with an open wound of the legs or the trunk
files = {}
base = next(evg.rglob('OpenAnimationReplacer/EVGCI'))
for folder, least in (('Player Injured', 1), ('NPC Injured', 2)):  # nobody bandages the others: only their deepest wounds
    j = json.loads((base / folder / 'config.json').read_text('utf-8-sig'))
    at = [i for i, c in enumerate(j['conditions']) if c['condition'] == 'CompareValues' and c.get('Value A', {}).get('actorValue') == 24]
    assert len(at) == 1, folder
    j['conditions'][at[0]] = some('OR', j['conditions'][at[0]], hurting(least, 'legs', 'feet', 'torso', 'back'))
    files[f'{ANIMS}/OpenAnimationReplacer/EVGCI/{folder}/user.json'] = j
pack('EVG Conditional Idles', files, '''Procedural Combat Scars - animation patches: EVG Conditional Idles 1.51

Requires: Procedural Combat Scars 0.9.28 or later, EVG Conditional Idles 1.51, Open Animation Replacer 2.3 or later.
EVG's injured animations also play when you have an open, serious wound on the legs, the feet, the torso or the back (others: their
deepest wounds only). A bandage eases a serious wound at once; a deep one hurts until it has closed to a scab. EVG's own health threshold and its on/off settings still work.
Only OAR settings (user.json), no animation. Remove it at any time.
If you saved your own changes to these two sets in OAR's editor, this replaces them.
''')

# ---- Wounds Animations: its sets, on our wounds in place of Wounds.esp. It has none for wounded legs
ARMS = {s: (f'{s} arm', f'{s} hand') for s in ('left', 'right')}
arm = lambda s: hurting(1, *ARMS[s])
trunk = hurting(1, 'torso', 'back')
SETS = {  # folder: (conditions, interruptible)
    70: ([hurting(1, 'head'), chance(0.25)], False),              # concussion, an idle
    # 0.9.35: these two always hold the LEFT side of the head (measured): not for a wound on the right
    72: ([hurting(2, 'left head')], True),                        # broken skull, walking
    73: ([hurting(2, 'left head'), chance(0.20)], False),         # its idle
    76: ([trunk], True),                                            # wounded torso
    77: ([bandaged('torso', 'back'), no(trunk), chance(0.20)], False),  # treated
    80: ([hurting(2, 'torso', 'back')], True),                    # ribs and torso, the deepest
    86: ([bandaged(*ARMS['left']), bandaged(*ARMS['right']), no(trunk), no(arm('left')), no(arm('right')), chance(0.15)], False),
    87: ([bandaged(*ARMS['left']), bandaged(*ARMS['right']), no(trunk), no(arm('left')), no(arm('right')), chance(0.10)], False),
    88: ([arm('left')], True),
    89: ([arm('right')], True),
    90: ([bandaged(*ARMS['left']), no(bandaged(*ARMS['right'])), no(trunk), no(arm('left')), no(arm('right')), chance(0.20)], False),
    92: ([bandaged(*ARMS['right']), no(bandaged(*ARMS['left'])), no(trunk), no(arm('left')), no(arm('right')), chance(0.20)], False),
    93: ([arm('left'), arm('right')], True),
}
files = {}
base = next(wounds.rglob('DynamicAnimationReplacer/_CustomConditions'))
for n, (conditions, stop) in SETS.items():
    folder = str(2000040000 + n)
    assert (base / folder / '_conditions.txt').is_file() and any((base / folder).rglob('*.hkx')), folder
    j = {'priority': int(folder), 'interruptible': stop}
    if stop:
        j |= {'hasCustomBlendTimeOnInterrupt': True, 'blendTimeOnInterrupt': 0.35}
    files[f'{ANIMS}/DynamicAnimationReplacer/_CustomConditions/{folder}/user.json'] = j | {'conditions': [PLAYER, *conditions]}
pack('Wounds Animations', files, '''Procedural Combat Scars - animation patches: Wounds Animations 1.1.1

Requires: Procedural Combat Scars 0.9.28 or later, Wounds Animations 1.1.1, Open Animation Replacer 2.3 or later. NOT with the mod "Wounds"
(Wounds.esp): with it, these animations already follow its own injuries.
Your character shows your open, serious wounds (head, torso and back, left arm, right arm, both).
Walking with a deep head wound: the left side only, its animations always hold that side.
A bandage eases a serious wound at once, it then shows now and then while standing; a deep one hurts until it has closed to a scab. The player only, as in the original.
Wounds Animations has no set for wounded legs: the EVG Conditional Idles option covers them.
Only OAR settings (user.json), no animation. Remove it at any time.
''')


def option(name, text, kind):
    return f'''
            <plugin name="{name}">
              <description>{text}</description>
              <files><folder source="{name}" destination="" priority="0"/></files>
              <typeDescriptor>{kind}</typeDescriptor>
            </plugin>'''


def when(file, then, default):  # the option's state, if that plugin is active
    return (f'<dependencyType><defaultType name="{default}"/><patterns><pattern><dependencies>'
            f'<fileDependency file="{file}" state="Active"/></dependencies><type name="{then}"/></pattern></patterns></dependencyType>')


FOLDERS['fomod/info.xml'] = f'''<?xml version="1.0" encoding="utf-8"?>
<fomod>
  <Name>Procedural Combat Scars - Animation Patches</Name>
  <Author>nozarashi001</Author>
  <Version>{VERSION}</Version>
</fomod>
'''
FOLDERS['fomod/ModuleConfig.xml'] = f'''<?xml version="1.0" encoding="utf-8"?>
<config xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:noNamespaceSchemaLocation="http://qconsulting.ca/fo3/ModConfig5.0.xsd">
  <moduleName>Procedural Combat Scars - Animation Patches</moduleName>
  <installSteps order="Explicit">
    <installStep name="Your animation mods">
      <optionalFileGroups order="Explicit">
        <group name="Tick the ones you have (both work together)" type="SelectAny">
          <plugins order="Explicit">{option('EVG Conditional Idles', 'You limp with an open, serious wound of the legs or the trunk. A bandage eases it, a deep one must close. Needs EVG Conditional Idles 1.51.', when('EVGConditionalIdles.esp', 'Recommended', 'Optional'))}{option('Wounds Animations', 'Your head, torso and arm wounds show in how you move. Needs Wounds Animations 1.1.1, without the mod Wounds (Wounds.esp).', when('Wounds.esp', 'NotUsable', 'Optional'))}
          </plugins>
        </group>
      </optionalFileGroups>
    </installStep>
  </installSteps>
</config>
'''
path = out / f'ProceduralCombatScars_AnimationPatches_{VERSION}.zip'
with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as z:
    for rel, text in FOLDERS.items():
        z.writestr(rel, text)
print(path.name)
