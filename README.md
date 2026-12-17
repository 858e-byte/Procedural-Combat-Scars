# Procedural Combat Scars

Mod Skyrim SE (SKSE, **sans ESP**) : les coups et les sorts laissent des plaies sur la peau du joueur, de ses suivants, des PNJ et des bêtes, là où ils ont touché. Elles passent de plaie ouverte à croûte, à marque rose, puis à cicatrice pâle au fil des jours du jeu, et se soignent. Tout est peint par le mod dans des textures faites en jeu et dessiné par son propre shader dans Community Shaders.

*English: an SKSE plugin for Skyrim SE (no ESP). Blows and spells leave wounds on the skin of the player, followers, NPCs and beasts, where they struck. Wounds go from open to scab to pink to pale scar over the game's days, and can be treated (potions, linen wraps, balms such as honey). Everything is painted by the plugin into textures made in game and drawn through Community Shaders. Optional gore.*

Ce dépôt contient le **code source** du mod (GPL-3.0). Chaque version publiée a sa branche `release/<version>`.

## Ce qu'il fait
- **Où le coup a touché**, sur la peau nue ; une armure l'arrête, un coup lourd laisse un bleu dessous.
- **Chaque arme sa marque** (lame, hache, masse, flèche, griffes, morsure, cornes...), **20 familles de sorts**, l'élément d'une arme enchantée le long de sa coupure, 120 modèles de plaies.
- **Gore** réglable, jusqu'à extrême.
- **Qui et où** : pour soi, ses suivants, les autres PNJ et les bêtes, à part.
- **Bêtes et monstres** : plaies à leur taille, sang dans la fourrure.
- **Détail fin** calculé à l'affichage : grain des croûtes, fissures des brûlures, cristaux du givre.
- **Soins** : potions, toiles de lin, miel et autres baumes. **Malus** à cocher.

## Pour les autres mods (API)
Depuis la 0.9.24, un autre plugin SKSE peut garder les cicatrices d'un personnage, lui poser une plaie sans coup, les compter, et être prévenu de chaque nouvelle marque. En-tête à inclure : [`plugin/src/CombatScarsAPI.h`](plugin/src/CombatScarsAPI.h), sous licence **MIT** (ce fichier seulement ; le mod reste GPL-3.0). Son mode d'emploi est en tête du fichier.

*English: since 0.9.24 other SKSE plugins can keep an actor's scars, add a wound without a blow, count marks and listen for new ones. Include [`plugin/src/CombatScarsAPI.h`](plugin/src/CombatScarsAPI.h) (MIT licensed, this file only); usage is at its top.*

## Requis
SKSE, Address Library, **Community Shaders** (1.x, 2.0.6, Lite ; ou ses forks Bottled Shaders 2.0.14 à 2.0.17, Open Shaders 2.27, Rogue Shaders 1.5). Conseillés : Core Impact Framework, SKSE Menu Framework. Facultatifs : Procedural Armor Destruction, Spell Perk Item Distributor.

**Installer** : avec un gestionnaire de mods, puis **vider le cache de shaders de Community Shaders** et relancer le jeu.

## Dans ce dépôt
| Dossier | Contenu |
|---|---|
| `plugin/src` | le plugin SKSE (C++, CommonLibSSE-NG, xmake) |
| `plugin/shaders/PCS` | la peinture des plaies (`Bake.hlsl`) et leur lecture dans le jeu (`Scars.hlsli`) |
| `plugin/data` | INI, liste des soins, fichier SPID |
| `extern` | en-têtes publics de SKSE Menu Framework et de Core Impact Framework |

Construire : voir [BUILD.md](BUILD.md).

## Licence
GPL-3.0 ou plus récente ([LICENSE](LICENSE)). Aucune texture ni aucun code d'un autre mod de cicatrices ; parties reprises de Procedural Armor Destruction (même auteur).
