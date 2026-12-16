# Procedural Combat Scars

Mod Skyrim SE (SKSE, **sans ESP**) : les coups et les sorts laissent des plaies sur la peau du joueur, de ses suivants, des PNJ et des bêtes. Elles passent de plaie ouverte à croûte, à marque rose, puis à cicatrice pâle, au fil des jours du jeu, et se soignent. Tout est peint par le mod dans des textures faites en jeu, avec son propre shader dans Community Shaders.

*English: an SKSE plugin for Skyrim SE (no ESP). Blows and spells leave wounds on the skin of the player, followers, NPCs and beasts, where they struck. Wounds go from open to scab to pink to pale scar over the game's days, and can be treated (potions, linen wraps, balms such as honey). Everything is painted by the plugin into textures made in game and drawn through Community Shaders. Optional gore, up to extreme. Documentation is in French.*

**Version : 0.9.22** (16/12/2026). Zip de test : `plugin/dist/ProceduralCombatScars_0.9.22.zip` (local) · liste d'essais : [`plugin/LISEZMOI_TEST.md`](plugin/LISEZMOI_TEST.md)

## Ce qu'il fait
- **Où le coup a touché**, sur la peau nue ; une armure l'arrête, un coup lourd laisse un bleu dessous. Dans le sens du coup.
- **Chaque arme sa marque** (lame, hache, masse, flèche, griffes, morsure, cornes...), **20 familles de sorts** (feu, givre, foudre, poison, acide, sang, ombre...), l'élément d'une arme enchantée le long de sa coupure, 19 plaies du catalogue et 120 modèles de Plaies120.
- **Gore** réglable : peau arrachée, jusqu'à l'os, lambeau, muscle à nu ; extrême : ventre écorché avec intestins, visage arraché jusqu'aux dents.
- **Qui et où** : pour moi, mes suivants, les autres PNJ et les bêtes, à part : oui ou non, parties du corps permises, gore, gravité.
- **Bêtes et monstres** : plaies à leur taille, sang dans la fourrure, vues à travers les coques de fourrure, qui s'ouvrent le long d'une coupure.
- **Détail fin** : de près, le shader ajoute lui-même le grain d'une croûte, les fissures d'une brûlure, les cristaux du givre, les piqûres de l'acide, les reflets d'une plaie fraîche, sur tous les corps (3BA, CBBE, HIMBO, UBE).
- **Soins** : potions et sorts de soin, toiles de lin (bandage visible), miel, graisse de troll et autres baumes ; recettes et marchands sans plugin ; SPID donne des soins à des PNJ.
- **Malus** (à cocher) : une plaie fraîche ralentit, affaiblit les coups, la vigueur, la magie.

## Requis
SKSE, Address Library, **Community Shaders** (1.x, 2.0.6, Lite ; ou Bottled Shaders 2.0.14). Conseillés : Core Impact Framework, SKSE Menu Framework. Facultatifs : Procedural Armor Destruction, Spell Perk Item Distributor. Détails : [DOCUMENTATION.md, 13. Compatibilité](DOCUMENTATION.md#13-compatibilité).

**Installer** : avec un gestionnaire de mods, puis **vider le cache de shaders de Community Shaders** et relancer le jeu (à refaire quand une version le dit : la dernière fois, la 0.9.22). Compatible avec Procedural Armor Destruction : son corps refait à chaque coup garde nos marques.

## Documentation
- **[DOCUMENTATION.md](DOCUMENTATION.md)** : tout le mod : blessures, règles, soins, menu et INI, code, construire et tester, journal, versions, limites, compatibilité, dépôt
- [plugin/LISEZMOI_TEST.md](plugin/LISEZMOI_TEST.md) : la liste d'essais en jeu de chaque version, et ce qui est nouveau
- [ETAT_DU_PROJET.md](ETAT_DU_PROJET.md) : l'histoire des versions, ce que chaque essai a montré, ce qui reste à prouver
- [PASSATION.md](PASSATION.md) : où reprendre le travail, et les règles du projet
- [CATALOGUE_PLAIES.md](CATALOGUE_PLAIES.md) : les plaies proposées et faites (normales et gore)
- [BLESSURES.md](BLESSURES.md) : marque de chaque arme, élément et famille de sorts, avec sources
- [ETENDUE_ET_SOINS.md](ETENDUE_ET_SOINS.md) : taille des marques (sorts de zone, grandes armes), soins, choix du joueur
- [ETUDE_CICATRICES.md](ETUDE_CICATRICES.md) : ce que montrent les cicatrices du jeu et des mods existants
- [CONCEPTION.md](CONCEPTION.md) : idées de départ, avant le code (historique) · [IDEES.md](IDEES.md) : idées pour plus tard

## Dans ce dépôt
| Dossier | Contenu |
|---|---|
| `plugin/src` | le plugin SKSE (C++, CommonLibSSE-NG, xmake) |
| `plugin/shaders/PCS` | la peinture des plaies (`Bake.hlsl` et ses `.hlsli`) et la lecture dans le jeu (`Scars.hlsli`) |
| `plugin/data` | INI, liste des soins, fichier SPID |
| `plugin/tools` | essais hors du jeu : `skin_test` (rendus sur de vrais corps), `test_shader.ps1`, `test_cs_versions.ps1`, `magic_test`, `scar_table` |
| `extern` | en-têtes publics de SKSE Menu Framework et de Core Impact Framework |
| `etude` | relevés des armes et sorts de ses mods, outils de lecture (lecture seule) |

Construire : dans PowerShell, `plugin\build.cmd` (DLL), `plugin\tools\bake_shader.ps1` (peinture), `plugin\pack.ps1` (zip). Voir [DOCUMENTATION.md, 7](DOCUMENTATION.md#7-construire-et-tester).

## Licence
GPL-3.0 ou plus récente ([LICENSE](LICENSE)). Aucune texture ni aucun code d'un autre mod de cicatrices ; parties reprises de Procedural Armor Destruction (même auteur).
