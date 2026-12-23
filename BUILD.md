# Construire Procedural Combat Scars

Windows, dans PowerShell, depuis le dossier `plugin`.

## Outils
- **Visual Studio 2022** (ou ses Build Tools), C++ ;
- **xmake** 3.0 et **CommonLibSSE-NG** dans un dossier « toolchain » : `PAD_TOOLCHAIN`, sinon `..\..\toolchain` à côté du projet (`xmake\xmake.exe`, `src\commonlibsse-ng`) ;
- **fxc** du Windows SDK 10 (`tools\bake_shader.ps1` donne son chemin).

## Étapes
| Commande | Effet |
|---|---|
| `build.cmd` | compile `ProceduralCombatScars.dll` |
| `tools\bake_shader.ps1` | compile la peinture (`shaders\PCS\Bake_*.cso`) ; à relancer après un changement de `Bake.hlsl` ou de ses `.hlsli` |
| `pack.ps1` | fait le zip dans `dist` (DLL, INI, `Scars.hlsli`, `.cso`, licences) |
| `python patches\make_patches.py <EVG> <Wounds Animations> dist` | patchs d'animation, depuis les deux mods extraits (Python 3) |
| `python patches\make_poses.py <clips> dist` | add-on des poses, depuis le dossier de ses clips `.hkx` (pas dans le dépôt) |
| `dotnet run -c Release` dans `care\gen`, puis `care\pack_care.ps1` | add-on des soins (.NET 10) |
| `python models\make_roll.py <PyNifly> data`, de même `make_pot.py`, et `make_gear.py <PyNifly> models\gear.json data` | nos objets de soin : rouleau, pot, écharpe et attelles (`data\meshes\PCS`, `data\textures\PCS`) ; à relancer seulement s'ils changent |
| `dotnet run -c Release -- --header` dans `voices\gen` | après un changement de `voices\lines.tsv` : refait `src\RemarkLines.h`, à compiler ensuite. Sans `--header` : aussi les plugins de l'add-on des voix (680 répliques chacun) |
| `voices\pack_voices.ps1` | add-on des voix, depuis ses plugins et leur archive de sons (`.bsa`, pas dans le dépôt) |

`Scars.hlsli` n'est pas compilé ici : le mod l'insère dans le `Lighting.hlsl` de Community Shaders, qui le compile en jeu.
