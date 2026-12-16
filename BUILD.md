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

`Scars.hlsli` n'est pas compilé ici : le mod l'insère dans le `Lighting.hlsl` de Community Shaders, qui le compile en jeu.
