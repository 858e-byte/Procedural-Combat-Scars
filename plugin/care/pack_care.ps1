# Procedural Combat Scars - Care: the optional add-on's zip. Run gen first (dotnet run -c Release in care\gen)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$ver = (Select-String -Path "$root\..\xmake.lua" -Pattern 'set_version\("([^"]+)"\)').Matches[0].Groups[1].Value
$name = 'ProceduralCombatScars - Care'
if (-not (Test-Path "$root\out\$name.esp")) { throw 'no plugin: run gen first' }
if (-not (Test-Path "$root\data\meshes\PCS\BandageRollBrown.nif")) { throw 'no brown roll: run models\make_brown.py first' }
@"
Procedural Combat Scars - Care $ver (optional)

Needs Procedural Combat Scars $ver or later. One light plugin (ESL), no script, one small model and two textures of our own.
- Bandage, Honey Bandage: use them in the inventory: they go on the worst wound.
- Brown Bandage, Brown Honey Bandage: as good as the others, but brown, in the hand and on the skin: made for dark skins, where a white one glares. They stay brown whatever the colour chosen in the menu.
- Healing Balm, Strong Healing Balm: on a scab or a scar, never on an open wound, once every half day. With nothing to treat they are given back.
- Bandage Scissors: choose them in the inventory to take a bandage off. Never used up.
Made at a tanning rack (bandages), a cooking pot (brown bandages: 3 bandages boiled with a piece of firewood; honey bandages, balms), a forge (scissors).`n- Alchemy: mix two of Blue Mountain Flower, Wheat and Blisterwort: a Healing Balm besides the potion; all three: a strong one.`n- Sold by general goods merchants and apothecaries; with Spell Perk Item Distributor, found on some bandits, Forsworn, soldiers, guards and followers.`n- Followers and people treat their own wounds with those they carry: give some to your follower.
Before removing it: nothing to do; its objects leave your bag.
"@ | Out-File "$root\out\$name - README.txt" -Encoding utf8
$zip = "$root\..\dist\ProceduralCombatScars_Care_$ver.zip"
Compress-Archive -Force -Path "$root\out\$name.esp", "$root\out\$name - README.txt", "$root\${name}_DISTR.ini", "$root\..\LICENSE.txt", "$root\data\meshes", "$root\data\textures" -DestinationPath $zip
Get-Item $zip | Select-Object Name, Length
