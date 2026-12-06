# Station de rucher — pièces à fabriquer

Fichier écrit par `cao/nomenclature.py` à partir du modèle : ne pas le corriger à la main.

## Plaques à usiner (dossier `dxf/`)

Contreplaqué bouleau filmé de 18 mm (les sept plaques tiennent dans un demi-panneau de 1250 x 1250 mm), sauf le plafond de la cage en
polycarbonate de 3 mm. Origine des DXF : l'axe de rotation de la station ; X vers l'avant.

| Plaque | Matière | Encombrement (mm) | Masse | Rôle |
|---|---|---|---|---|
| `pied` | contreplaqué 18 | 823 x 722 | 2,05 kg | Pied en étoile à trois pattes : pieds filetés de mise à niveau au bout, ancres juste avant, bride de l'axe au centre. |
| `renfort_pied` | contreplaqué 18 | 200 x 200 | 0,39 kg | Renfort collé et boulonné sous le centre du pied : double l'épaisseur là où la bride de l'axe fait levier. |
| `plateau_tete` | contreplaqué 18 | 240 x 240 | 0,51 kg | Plateau de tête : porte le roulement bas, le pied du mât, le moteur et la butée. |
| `plateau_haut` | contreplaqué 18 | 134 x 200 | 0,28 kg | Plateau haut : porte le roulement haut, enserre le mât et sert d'appui à la barre des caméras. |
| `plateau_appat` | contreplaqué 18 | 370 x 370 | 1,35 kg | Plateau d'appât : coiffe le mât, porte le portique et l'appât. |
| `disque_appat` | contreplaqué 18 | 220 x 220 | 0,48 kg | Disque sur lequel se pose la coupelle d'appât ; la jupe de la cage s'y referme. |
| `casquette` | contreplaqué 18 | 120 x 280 | 0,42 kg | Pare-soleil du boîtier d'électronique. |
| `plafond_cage` | polycarbonate 3 | 160 x 160 | 0,07 kg | Plafond transparent de la cage : la caméra d'appât regarde au travers. |

Calques des DXF : `CONTOUR`, `PERCAGE_D…` (débouchant, un calque par diamètre), `BORGNE_D…_PROF…` (borgne, percé par le
dessus), `LUMIERE`, `A_VERIFIER_D…` (à ne percer qu'après avoir mesuré la pièce du commerce), `TEXTE`.

### `pied`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 0 | 0 | 30 | débouchant | passage du câble 12 V sous la bride |
| 0 | 430 | 12 | débouchant | douille à frapper M10 du pied fileté |
| 0 | 370 | 14 | débouchant | ancre de sol |
| -372,4 | -215 | 12 | débouchant | douille à frapper M10 du pied fileté |
| -320,4 | -185 | 14 | débouchant | ancre de sol |
| 372,4 | -215 | 12 | débouchant | douille à frapper M10 du pied fileté |
| 320,4 | -185 | 14 | débouchant | ancre de sol |
| -32 | -138 | 5,5 | débouchant | vis M5 du poteau de butée |
| 32 | -138 | 5,5 | débouchant | vis M5 du poteau de butée |
| 26,9 | 26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |
| -26,9 | 26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |
| -26,9 | -26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |
| 26,9 | -26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |

### `renfort_pied`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 0 | 0 | 30 | débouchant | passage du câble 12 V sous la bride |
| 26,9 | 26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |
| -26,9 | 26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |
| -26,9 | -26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |
| 26,9 | -26,9 | 7 | **à vérifier** | boulon M6 de la bride de sol (à percer d'après la bride) |

### `plateau_tete`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 0 | 0 | 70,2 | débouchant | cage du roulement (emmanchée par dessous) |
| -29 | -29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| -29 | 29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| 29 | -29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| 29 | 29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| -55 | 0 | 8,5 | débouchant | vis M8 dans l'âme du mât (tête dessous) |
| -55 | -29 | 9,5 | borgne 14 | insert à visser M6 : équerre latérale du mât |
| 43,1 | -38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| 79,1 | -38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| -55 | 29 | 9,5 | borgne 14 | insert à visser M6 : équerre latérale du mât |
| 43,1 | 38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| 79,1 | 38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| -0 | -103 | 5 | débouchant | passage des fils du capteur d'origine |

### `plateau_haut`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 0 | 0 | 70,2 | débouchant | cage du roulement (emmanchée par dessous) |
| -29 | -29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| -29 | 29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| 29 | -29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| 29 | 29 | 3 | débouchant | avant-trou d'une vis à bois 4 x 16 de la cage du roulement |
| -25 | -80 | 5,5 | débouchant | vis M5 x 25 vers un écrou en T de la rainure du dessous de la barre |
| -55 | -29 | 6,5 | débouchant | boulon M6 de l'équerre du mât, sous le plateau |
| -25 | 80 | 5,5 | débouchant | vis M5 x 25 vers un écrou en T de la rainure du dessous de la barre |
| -55 | 29 | 6,5 | débouchant | boulon M6 de l'équerre du mât, sous le plateau |

### `plateau_appat`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| -55 | 0 | 8,5 | débouchant | vis M8 à tête fraisée dans l'âme du mât (fraiser le dessus) |
| -26 | 0 | 6,5 | débouchant | vis M6 fraisée : équerre avant sous le plateau |
| -55 | -29 | 6,5 | débouchant | vis M6 fraisée : équerre latérale sous le plateau |
| 0 | -165 | 8,5 | débouchant | vis M8 dans l'âme du poteau (tête dessous) |
| -29 | -165 | 9,5 | borgne 14 | insert à visser M6 : équerre du poteau |
| 29 | -165 | 9,5 | borgne 14 | insert à visser M6 : équerre du poteau |
| -55 | 29 | 6,5 | débouchant | vis M6 fraisée : équerre latérale sous le plateau |
| 0 | 165 | 8,5 | débouchant | vis M8 dans l'âme du poteau (tête dessous) |
| -29 | 165 | 9,5 | borgne 14 | insert à visser M6 : équerre du poteau |
| 29 | 165 | 9,5 | borgne 14 | insert à visser M6 : équerre du poteau |
| 80 | 0 | 5,5 | débouchant | vis M5 x 110 d'une colonne du disque d'appât |
| -40 | 69,3 | 5,5 | débouchant | vis M5 x 110 d'une colonne du disque d'appât |
| -40 | -69,3 | 5,5 | débouchant | vis M5 x 110 d'une colonne du disque d'appât |

### `disque_appat`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 80 | 0 | 5,5 | débouchant | vis M5 x 110 fraisée (fraiser le dessus) |
| -40 | 69,3 | 5,5 | débouchant | vis M5 x 110 fraisée (fraiser le dessus) |
| -40 | -69,3 | 5,5 | débouchant | vis M5 x 110 fraisée (fraiser le dessus) |
| 0 | -95 | 5,1 | débouchant | pied d'une tige de guidage de la jupe |
| 0 | 95 | 5,1 | débouchant | pied d'une tige de guidage de la jupe |

### `casquette`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| -22 | -20 | 4,5 | débouchant | vis M4 vers la fourche du support de casquette |
| -22 | 20 | 4,5 | débouchant | vis M4 vers la fourche du support de casquette |
| 38 | -20 | 4,5 | débouchant | vis M4 vers la fourche du support de casquette |
| 38 | 20 | 4,5 | débouchant | vis M4 vers la fourche du support de casquette |

### `plafond_cage`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 0 | -60 | 5,3 | débouchant | tige filetée M5 (un écrou dessus, un dessous) |
| 0 | 60 | 5,3 | débouchant | tige filetée M5 (un écrou dessus, un dessous) |

## Pièces à imprimer (dossiers `stl/` et `step/`)

31 modèles, 57 pièces, environ 690 g d'ASA clair (blanc ou gris clair : il chauffe moins au soleil).
Réglages : buse de 0,4 mm, couches de 0,2 mm, 4 parois, remplissage de 25 %. La poulie fixe gagne à être imprimée en
couches de 0,12 mm. Les masses supposent ces réglages.

| Pièce | Qté | Encombrement (mm) | Masse l'une | Pose sur le plateau | Supports | Rôle |
|---|---|---|---|---|---|---|
| `poulie_fixe` | 1 | 58 x 58 x 40 | 20 g | collier à plat, dents vers le bas (pièce retournée) | non | Poulie fixe de 80 dents, enfilée sur le tube : elle repose sur la bague basse et se bloque par deux vis pointeau. |
| `bague_basse` | 1 | 56 x 56 x 16 | 10 g | grand diamètre à plat | non | Bague basse : posée sur le bossage de la bride, elle porte le roulement bas et, par lui, le poids de la tête. |
| `bague_haute` | 1 | 50 x 50 x 11 | 4 g | à plat | non | Bague haute : collée sur le tube, elle centre le roulement haut. |
| `cage_palier` | 2 | 85 x 92 x 13 | 13 g | collerette à plat | non | Cage d'un roulement (repère propre : z = 0 sous le plateau) : collerette vissée sous le plateau, corps dans son trou. |
| `gousset_portique` | 2 | 5 x 84 x 90 | 15 g | à plat | non | Gousset plat d'un angle du portique, sur les faces avant : empêche la traverse de tourner sur ses deux vis en bout. |
| `support_moteur` | 1 | 56 x 94 x 28 | 19 g | table à plat (pièce retournée) | non | Table du motoréducteur (arbre vers le bas) ; ses lumières tendent la courroie. |
| `butee_poteau` | 1 | 90 x 46 x 71 | 38 g | sur le flanc (le profil en L à plat) | non | Poteau fixe sur le pied : son doigt arrête le coulisseau de la tête ; son socle porte l'aimant d'origine. |
| `butee_coulisseau` | 1 | 20 x 17 x 36 | 4 g | bloc à plat, pion vers le haut | non | Coulisseau de butée : glisse dans la lumière du plateau de tête ; c'est lui qui donne plus d'un tour de course. |
| `porte_capteur` | 1 | 24 x 14 x 6 | 1 g | face du dessus à plat | non | Porte-capteur d'origine (effet Hall), vissé sous le bord du plateau de tête. |
| `nacelle_corps` | 4 | 32 x 54 x 62 | 18 g | fond à plat, ouverture vers le haut | non | Corps de nacelle : reçoit la carte de 40 x 40 mm ; la nappe sort par le dessous, derrière la carte. |
| `nacelle_capot_g` | 2 | 21 x 58 x 62 | 8 g | visière vers le haut | sous le rebord (2 mm) | Capot des caméras grand champ : vitre de Ø 30 collée, demi-visière courte qui ne mord pas sur le champ. |
| `nacelle_capot_t` | 2 | 70 x 48 x 62 | 21 g | visière vers le haut | sous le rebord (2 mm) | Capot des longues focales : rallonge pour l'objectif de 12 mm, visière tubulaire de 50 mm. |
| `nacelle_chape` | 4 | 35 x 94 x 50 | 19 g | semelle à plat | non | Chape : se serre dans la rainure du dessus de la barre ; règle le site (0 à 40°) et, de quelques degrés, l'azimut. |
| `passe_cables_a` | 1 | 32 x 140 x 4 | 13 g | à plat | non | Demi-plaque arrière du passe-câbles (dans le boîtier) : quatre fentes pour les nappes des caméras. |
| `passe_cables_b` | 1 | 18 x 140 x 4 | 7 g | à plat | non | Demi-plaque avant du passe-câbles : avec l'autre, elle serre les câbles ronds dans huit encoches. |
| `support_casquette` | 1 | 90 x 60 x 60 | 24 g | sur le flanc | non | Support de la casquette : une patte dans la rainure avant du mât, une fourche sur laquelle se visse la casquette. |
| `platine_electronique` | 1 | 9 x 186 x 136 | 48 g | à plat, plots vers le haut | non | Platine du boîtier : plots du Raspberry Pi 5 et du modem, grille au pas de 10 mm pour les petits modules. |
| `colonne_appat` | 3 | 16 x 16 x 67 | 9 g | debout | non | Colonne du disque d'appât (repère propre, base en z = 0). |
| `cale_distributeur` | 3 | 12 x 30 x 14 | 3 g | à plat | non | Cale qui centre le distributeur sur le plateau (repère propre : le distributeur est du côté des x négatifs). |
| `chariot_camera` | 1 | 44 x 82 x 6 | 16 g | à plat | non | Couvercle du boîtier de la caméra d'appât : se serre dans la rainure du dessous de la traverse et coulisse. |
| `boitier_camera` | 1 | 44 x 82 x 26 | 18 g | fond à plat | sous les deux oreilles | Cuvette de la caméra d'appât : vitre de Ø 30 collée par dessous, quatre plots pour la caméra, place pour la carte d'adaptation. |
| `pince_tige` | 2 | 24 x 44 x 20 | 15 g | à plat | non | Pince d'une tige de guidage, sous la traverse (cote = +1 à gauche, -1 à droite). |
| `jupe_cage` | 1 | 174 x 204 x 105 | 47 g | debout, anneau du bas à plat | sous les paliers du haut et la patte | Jupe de la cage, d'une seule pièce : trois anneaux, 106 barreaux, quatre paliers (repère propre, base en z = 0). |
| `support_servo` | 1 | 46 x 76 x 37 | 17 g | sur le flanc | non | Support du servomoteur de la cage, dans la rainure arrière de la traverse. |
| `manivelle` | 1 | 5 x 18 x 64 | 3 g | à plat | non | Manivelle de 48,5 mm, à visser sur le bras métallique livré avec le servomoteur (repère propre, dans le plan YZ). |
| `biellette` | 1 | 5 x 10 x 110 | 4 g | à plat | non | Biellette de 100 mm entre la manivelle et la jupe (repère propre, dans le plan YZ). |
| `platine_antenne` | 1 | 5 x 80 x 56 | 16 g | à plat | non | Platine d'adaptation entre le potelet et l'équerre orientable livrée avec l'antenne. |
| `boitier_veille` | 1 | 70 x 70 x 48 | 29 g | manchon vers le bas | sous la cuvette ronde | Boîtier de la caméra de veille : s'emmanche sur le potelet, la carte de 38 x 38 mm regarde le ciel sous un dôme. |
| `bague_dome` | 1 | 70 x 70 x 3 | 4 g | à plat | non | Bague qui serre la collerette du dôme sur le boîtier de veille. |
| `attache_cable` | 12 | 20 x 12 x 6 | 1 g | à plat | non | Attache de câble pour les rainures : une vis M4 et son écrou en T, un collier passe dans les deux fentes. |
| `boitier_bouton` | 1 | 30 x 34 x 34 | 8 g | ouverture vers le haut | non | Boîtier du bouton « fait » (poussoir étanche de Ø 16), à visser dans la rainure d'un poteau. |

`jupe_cage` et `poulie_fixe` n'ont pas de fichier STEP (plusieurs mégaoctets chacun) : le STL suffit à l'impression, et
`python3 station.py` les régénère.
