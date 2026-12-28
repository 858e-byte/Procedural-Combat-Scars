// Procedural Combat Scars - the English names of the 120 shapes, in the order of FormsData.h, which has the French ones (0.9.61)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Until 0.9.60 they were shown in French in every language. Other languages: the translation files (Words.h), as any text
#pragma once

#include "FormsData.h"

namespace PCS::Forms
{
	inline constexpr const char* kEnglish[]{
		"pommel strike",                // N01 Coup de pommeau
		"double impact",                // N02 Double choc
		"bracer mark",                  // N03 Marque de brassard
		"chainmail imprint",            // N04 Empreinte de maille
		"crescent bruise",              // N05 Ecchymose en croissant
		"four knuckles",                // N06 Quatre jointures
		"wide crush bruise",            // N07 Écrasement diffus
		"broken ring",                  // N08 Anneau brisé
		"double pinch",                 // N09 Pincement double
		"clustered bruise",             // N10 Hématome en grappe
		"forked cut",                   // N11 Entaille bifide
		"hooked gash",                  // N12 Balafre en crochet
		"double comma",                 // N13 Double virgule
		"spindle-shaped slit",          // N14 Fente en fuseau
		"broken cut",                   // N15 Coupure interrompue
		"crossed cuts",                 // N16 Entailles croisées
		"snagged tear",                 // N17 Accroc de couture
		"winding cut",                  // N18 Ligne sinueuse
		"half-moon cut",                // N19 Entaille en demi-lune
		"three-pointed cut",            // N20 Coupure à trois pointes
		"gravel scrape",                // N21 Écorchure de gravier
		"rope burn",                    // N22 Frottement de corde
		"scrape on stone",              // N23 Glissade sur pierre
		"wide scrape",                  // N24 Râpure en nappe
		"circular scrape",              // N25 Friction circulaire
		"bramble pricks",               // N26 Piqûres de ronces
		"buckle mark",                  // N27 Marque de boucle
		"triangular puncture",          // N28 Perforation triangulaire
		"puncture and drag mark",       // N29 Trou et traînée
		"fan of splinters",             // N30 Petits éclats en éventail
		"opposing talons",              // N31 Serres opposées
		"narrow jaw",                   // N32 Mâchoire étroite
		"twin incisors",                // N33 Incisives jumelles
		"toothed sucker",               // N34 Ventouse dentelée
		"curved thorn",                 // N35 Épine recourbée
		"antler scrapes",               // N36 Éraflures de ramure
		"converging claws",             // N37 Griffes convergentes
		"scale imprint",                // N38 Écailles imprimées
		"crown of punctures",           // N39 Piqûres en couronne
		"pincer mark",                  // N40 Trace de pince
		"frostbitten extremities",      // N41 Engelure des extrémités
		"pinpoint bleeding",            // N42 Pétéchies
		"withered skin",                // N43 Peau flétrie
		"holy seal",                    // N44 Sceau sacré
		"arc of frost",                 // N45 Arc de givre
		"sun rosette",                  // N46 Rosace solaire
		"threads of blood",             // N47 Veinules de sang
		"ice blossom",                  // N48 Printemps de glace
		"spiral drain",                 // N49 Drain en spirale
		"offset rays",                  // N50 Rayons décalés
		"contracted scar",              // N51 Cicatrice rétractée
		"hot iron edge",                // N52 Bord de fer chaud
		"lone ember",                   // N53 Braise isolée
		"run of hot wax",               // N54 Coulée de cire
		"chain burn",                   // N55 Friction de chaîne
		"furnace spark",                // N56 Éclat de fournaise
		"grate mark",                   // N57 Trace de grille
		"chevron burn",                 // N58 Contact en chevron
		"blistered edge",               // N59 Cloques en bordure
		"spiral of heat",               // N60 Spirale de chaleur
		"run through: entry and exit",  // G01 Traversante • entrée et sortie
		"impalement",                   // G02 Empalement
		"barbed arrow torn out",        // G03 Flèche barbelée arrachée
		"embedded shards",              // G04 Éclats incrustés
		"crescent bite",                // G05 Morsure en croissant
		"dragon furrows",               // G06 Sillons de dragon
		"skin in strips",               // G07 Peau en lanières
		"degloved skin",                // G08 Dégantage
		"lacerated scalp",              // G09 Cuir chevelu lacéré
		"slight evisceration",          // G10 Éventration légère
		"open crush wound",             // G11 Écrasement ouvert
		"open fracture",                // G12 Fracture ouverte
		"split shoulder",               // G13 Épaule fendue
		"cut throat",                   // G14 Gorge tranchée
		"charred flesh",                // G15 Carbonisation
		"hardened lava",                // G16 Lave incrustée
		"blackened frostbite",          // G17 Engelure nécrosée
		"acid ulcer",                   // G18 Ulcère d’acide
		"magical necrosis",             // G19 Nécrose magique
		"infected wound",               // G20 Plaie infectée
		"pierced cheek",                // G21 Joue transpercée
		"split corner of the mouth",    // G22 Commissure fendue
		"torn earlobe",                 // G23 Lobe déchiré
		"crude stitches",               // G24 Suture grossière
		"cauterised wound",             // G25 Cautérisation
		"burst brow",                   // G26 Arcade éclatée
		"crossed stitches",             // G27 Suture en croix
		"wound reopened in the middle", // G28 Plaie rouverte au centre
		"chin slit",                    // G29 Fente du menton
		"ring-shaped cautery",          // G30 Cautère annulaire
		"rosette of flesh",             // G31 Rosette de chair
		"raised strip of skin",         // G32 Bandeau soulevé
		"twisted fibres",               // G33 Fibres en torsion
		"anchor-shaped tear",           // G34 Déchirure en ancre
		"gash with two pockets",        // G35 Entaille à deux poches
		"triangle of loose skin",       // G36 Peau décollée en triangle
		"skewed furrows",               // G37 Sillons désaxés
		"stepped wound",                // G38 Plaie en escalier
		"branching split",              // G39 Fente à ramifications
		"spiral tear",                  // G40 Arrachement en spirale
		"closed jaws",                  // G41 Mâchoire refermée
		"four deep fangs",              // G42 Quatre crocs profonds
		"tearing talons",               // G43 Serres déchirantes
		"burst side",                   // G44 Éclatement latéral
		"trail of debris",              // G45 Traînée de débris
		"double crater",                // G46 Double cratère
		"vice-like bite",               // G47 Morsure en étau
		"horseshoe furrow",             // G48 Sillon en fer à cheval
		"spurred claw",                 // G49 Griffe à ergot
		"crown of fragments",           // G50 Couronne de fragments
		"cracked layer of soot",        // G51 Nappe de suie fendue
		"drops of magma",               // G52 Gouttes de magma
		"corrosive streaks",            // G53 Traînées corrosives
		"rose of black frost",          // G54 Rose de gel noir
		"petrified veins",              // G55 Veines pétrifiées
		"satellite abscesses",          // G56 Abcès satellites
		"abyssal marbling",             // G57 Marbrures abyssales
		"running lava",                 // G58 Ruissellement de lave
		"rings of corrosion",           // G59 Anneaux de corrosion
		"glowing rift",                 // G60 Faille incandescente
	};
	static_assert(sizeof(kEnglish) / sizeof(kEnglish[0]) == kModels);
}
