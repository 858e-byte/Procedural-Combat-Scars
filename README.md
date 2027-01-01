# Procedural Combat Scars

Mod Skyrim SE (SKSE, **sans ESP**) : les coups et les sorts laissent des plaies sur la peau du joueur, de ses suivants, des PNJ et des bêtes, là où ils ont touché. Elles passent de plaie ouverte à croûte, à marque rose, puis à cicatrice pâle au fil des jours du jeu, et se soignent. Tout est peint par le mod dans des textures faites en jeu et dessiné par son propre shader dans Community Shaders.

*English: an SKSE plugin for Skyrim SE (no ESP). Blows and spells leave wounds on the skin of the player, followers, NPCs and beasts, where they struck. Wounds go from open to scab to pink to pale scar over the game's days, and can be treated (healing potions and spells, by their strength; linen wraps; balms such as honey). Bandages go from white to raw linen, as you like; the optional Care add-on has brown ones for dark skins. Everything is painted by the plugin into textures made in game and drawn through Community Shaders. Enemies feel their wounds, people remark on yours; with SkyrimNet (optional, by mixi66), its characters know your wounds and may react to them. Optional gore. The menu is in English or French, or in another language with a translation file.*

Ce dépôt contient le **code source** du mod (GPL-3.0). Chaque version publiée a sa branche `release/<version>`.

## Ce qu'il fait
- **Où le coup a touché**, sur la peau nue ; une armure l'arrête, un coup lourd laisse un bleu dessous.
- **Chaque arme sa marque** (lame, hache, masse, flèche, griffes, morsure, cornes...), **20 familles de sorts**, l'élément d'une arme enchantée le long de sa coupure, 120 modèles de plaies.
- **Gore** réglable, jusqu'à extrême.
- **Qui et où** : pour soi, ses suivants, les autres PNJ et les bêtes, à part.
- **Bêtes et monstres** : plaies à leur taille, sang dans la fourrure.
- **Détail fin** calculé à l'affichage : grain des croûtes, fissures des brûlures, cristaux du givre.
- **Soins** : potions et sorts de soin **selon leur force** (faible : le sang s'arrête ; moyen : une cicatrice ; fort : une cicatrice légère ; le meilleur : aucune trace ; réglable), antidotes contre le poison des plaies, toiles de lin, miel et autres baumes ; un bandage dépend de la plaie, se salit et se retire (menu ou inventaire) ; plusieurs plaies se bandent d'un coup. La couleur des bandages se choisit, du blanc au lin brut. Écharpe et attelles pour les plaies profondes bandées. Suivants et PNJ se soignent avec ce qu'ils portent ; un prêtre ou un apothicaire soigne contre de l'or. Add-on facultatif : bandages (blancs, ou bruns pour les peaux foncées), baumes (cuisine, alchimie) et ciseaux à eux. **Malus** à cocher, et pas de sprint sur une jambe gravement blessée (à cocher).
- **Ennemis blessés** : plus lents, plus faibles ; mal en point, l'un peut se rendre ou fuir (réglable). Option : n'être blessé que par les boss, les dragons et les ennemis bien plus forts.
- **Chaque cicatrice a son histoire** : par qui, avec quoi, où et quand. Certains bandits, gardes et soldats en portent déjà.
- **Jusqu'à 256 marques** sur le joueur (96 au départ). **Vieilles cicatrices** : faute de place, les petites marques pâles et proches fondent en une seule zone.
- **Infections** (à cocher) : un risque propre à chaque sorte de plaie. **Saleté et lavage** avec Dirt and Blood ou Bathing in Skyrim.
- **Vampires et loups-garous** guérissent plus vite et gardent moins de cicatrices (réglable).
- **Les gens en parlent** : plus de 2 000 répliques, en combat aussi, choisies selon la plaie, ce qui l'a faite, le lieu, leur métier, leur relation avec le joueur et leur caractère : certains se moquent, d'autres s'inquiètent (texte, voix anglaises par un add-on facultatif, ou voix seules). Les suivants ont un délai à eux, tous ensemble, ou se taisent.
- **SkyrimNet** (facultatif) : ses personnages connaissent les plaies du joueur et des suivants (endroit, gravité, âge, bandage, ce qui les a faites) et peuvent y réagir. D'après le travail de **mixi66**.
- **Réglages** du menu gardés dans `ProceduralCombatScars_User.ini`, qu'une mise à jour laisse tel quel ; profils Casual, Normal, Hard et Extreme, taille des nouvelles plaies ; les coups de son propre camp marquent ou non ; au choix, la vie restante limite la gravité des plaies.
- **Langues** : anglais et français dans le mod ; une autre par un fichier `ProceduralCombatScars_<LANGUE>.ini`, fait depuis le modèle `ProceduralCombatScars_TRANSLATE_ME.txt`, et choisi dans le menu.
- **Animations** (facultatif, avec Open Animation Replacer) : nos poses, où l'on tient la plaie qui fait le plus mal ; des patchs pour EVG Conditional Idles et Wounds Animations ; les gestes pour mettre et retirer un bandage, ou étaler un baume ; et des conditions pour les autres mods : `PCS_Treating`, `PCS_Wound`, `PCS_Bandaged`, `PCS_Burned`, `PCS_Poisoned`, `PCS_Worst`, `PCS_Sling`, avec l'endroit (« left wrist », « ribs »…).

## Requis
SKSE, Address Library, **Community Shaders** (1.x ; 2.0.6, 2.0.8 et 2.1.5 ; Lite ; ou ses forks Bottled Shaders 2.0.14 à 2.0.17, Open Shaders 2.27, Rogue Shaders 1.5). Conseillés : Core Impact Framework, SKSE Menu Framework. Facultatifs : Open Animation Replacer, Procedural Armor Destruction, Spell Perk Item Distributor, Dirt and Blood ou Bathing in Skyrim, Immersive Diseases, SkyrimNet. Avec Shader Bridge, un fichier du mod réserve la place de texture des plaies.

**Installer** : avec un gestionnaire de mods, puis **vider le cache de shaders de Community Shaders** et relancer le jeu. Avec **Open Shaders**, le vider depuis son menu en jeu (sinon il prend ses shaders précompilés, sans les cicatrices) et désactiver « Enable Async ».

**ENB** : seul, il ne suffit pas (ses shaders travaillent sur l'image finale) ; il faut Community Shaders ou un de ses forks.

## Dans ce dépôt
| Dossier | Contenu |
|---|---|
| `plugin/src` | le plugin SKSE (C++, CommonLibSSE-NG, xmake) |
| `plugin/shaders/PCS` | la peinture des plaies (`Bake.hlsl`) et leur lecture dans le jeu (`Scars.hlsli`) |
| `plugin/data` | INI, liste des soins, modèle de traduction, fichier SPID, fichier pour Shader Bridge, textes pour SkyrimNet, nos objets de soin : rouleau de bande, pot de baume, écharpe, attelles (modèles et textures) |
| `plugin/models` | les scripts qui font ces objets (PyNifly) |
| `extern` | en-têtes publics de SKSE Menu Framework et de Core Impact Framework |
| `plugin/care` | le générateur de l'add-on facultatif des soins : bandages, baumes, ciseaux (Mutagen) ; le modèle et les textures de ses bandages bruns (`care/data`) |
| `plugin/patches` | les réglages Open Animation Replacer des téléchargements d'animation (sans les clips) |
| `plugin/voices` | les remarques des gens et leurs conditions (`lines.tsv`), et le générateur de l'add-on de voix facultatif (`gen`, Mutagen) |

Construire : voir [BUILD.md](BUILD.md).

## Licence
GPL-3.0 ou plus récente ([LICENSE](LICENSE)). Aucune texture ni aucun code d'un autre mod de cicatrices ; parties reprises de Procedural Armor Destruction (même auteur). Support de SkyrimNet : **mixi66** (`SkyrimNetWounds.cpp`, `WoundContext.h` et les textes de `data/SKSE/Plugins/SkyrimNet`), GPL-3.0 ou plus récente.
