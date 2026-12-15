# Procedural Combat Scars

Mod Skyrim SE **séparé** de Procedural Armor Destruction (décidé le 12/12/2026). Les coups reçus laissent sur le joueur des cicatrices non permanentes, semi-permanentes ou permanentes, dessinées par le shader.

État : **0.9.16 construite le 15/12/2026 (Community Shaders 2.0.6, Lite et Bottled Shaders 2.0.14 ; avant, aucune marque avec la 2.0.6). La 0.9.15 (suivants : une nouvelle plaie entre toujours, 48 marques). La 0.9.14 (gore extrême : ventre écorché avec intestins, visage arraché jusqu'aux dents). La 0.9.13 (correctifs de l'essai de la 0.9.12 : bêtes enfin marquées, plus de plaie dans la bouche, armes et gants des morts-vivants écartés). La 0.9.12 (plaies propres aux bêtes : taille, sang dans la fourrure, vues à travers la fourrure ; plus de dragons). La 0.9.11, d'après l'essai de la 0.9.10 (marques visibles sur les bêtes, corps séparé de la fourrure, malus plus forts ; cache de shaders à vider). La 0.9.10, essayée le 15/12 : vitesse et visage bons, bêtes sans marques visibles, malus trop faibles. La 0.9.10, d'après l'essai en jeu de la 0.9.9 (coups en armure et visage plus rapides, malus justes, cicatrices sur les animaux et les monstres). La 0.9.9 a été essayée en jeu le 14/12 : tout passait sauf la vitesse en armure. La 0.9.9 : les 120 modèles de Plaies120 peints par notre shader ; contient la 0.9.8 : 19 plaies du catalogue ; la 0.9.7 : gore ; la 0.9.6 : malus, types de plaies ; la 0.9.5 : plus rapide), testée hors du jeu, pas encore vue en jeu. La 0.9.4 a été essayée en jeu le 14/12.** Zip : `plugin/dist/ProceduralCombatScars_0.9.16.zip`. Essais : `plugin/LISEZMOI_TEST.md`. À lire d'abord : [ETAT_DU_PROJET.md](ETAT_DU_PROJET.md)

- **[DOCUMENTATION.md](DOCUMENTATION.md) : tout le mod, à jour de la 0.9.16** (blessures, règles, soins, réglages, code, tests, versions)
- [ETAT_DU_PROJET.md](ETAT_DU_PROJET.md) : versions, points à prouver, suite
- [CONCEPTION.md](CONCEPTION.md) : idées de départ, avant le code (historique)
- [ETENDUE_ET_SOINS.md](ETENDUE_ET_SOINS.md) : taille des marques (sorts de zone, grandes armes), soins, choix du joueur
- [BLESSURES.md](BLESSURES.md) : marque de chaque arme, élément et famille de sorts, avec sources
- [ETUDE_CICATRICES.md](ETUDE_CICATRICES.md) : ce que montrent les cicatrices du jeu et des mods installés
- `apercu/` : aperçu hors du jeu des marques. Les plus récents, avec le vrai shader : `formes/` (les 120 de Plaies120 comparés), `maquettes/` (plaies du catalogue), `092/` (toutes les planches de la 0.9.2 à la 0.9.7 : armes, visage, bandages, enflure, armes enchantées, sorts), `pres_092.png`, `feu_lave_091.png`, `plaies_ouvertes_050.png` et `visage_051.png`
- `etude/marques_armes.tsv`, `etude/marques_sorts.tsv` : ce que laisse chacune de ses armes et chacun de ses sorts
- `etude/outils/` : `lister.py` (archives BSA), `mesurer.py` (couleurs, taille, planches), `corps.py` (corps), `armes_et_sorts.py` et `races.py` (relevés de ses plugins). Lecture seule
- `etude/images/` : planches d'étude. **Textures d'autres auteurs : ne jamais publier ni livrer**

**Reprendre le travail : lire [PASSATION.md](PASSATION.md).**  Idées pour plus tard : [IDEES.md](IDEES.md).
