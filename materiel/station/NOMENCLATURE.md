# Station de rucher — pièces à fabriquer

Fichier écrit par `cao/nomenclature.py` à partir du modèle : ne pas le corriger à la main.

## Plaques à usiner (dossier `dxf/`)

Contreplaqué bouleau filmé de 18 mm (tout tient dans un demi-panneau de 1250 x 1250 mm), sauf le plafond de la cage en
polycarbonate de 3 mm. Origine des DXF : l'axe de rotation de la station ; X vers l'avant.

| Plaque | Matière | Encombrement (mm) | Masse | Rôle |
|---|---|---|---|---|
| `pied` | contreplaqué 18 | 823 x 722 | 2,05 kg | Pied en étoile à trois pattes : pieds filetés de mise à niveau au bout, piquets juste avant. |
| `plateau_tete` | contreplaqué 18 | 240 x 240 | 0,54 kg | Plateau de tête : porte le mât, le moteur et la butée ; tourne sur le plateau à billes. |
| `plateau_appat` | contreplaqué 18 | 370 x 370 | 1,35 kg | Plateau d'appât : coiffe le mât, porte le portique et l'appât. |
| `disque_appat` | contreplaqué 18 | 220 x 220 | 0,48 kg | Disque sur lequel se pose la coupelle d'appât ; la jupe de la cage s'y referme. |
| `casquette` | contreplaqué 18 | 120 x 280 | 0,42 kg | Pare-soleil du boîtier d'électronique. |
| `plafond_cage` | polycarbonate 3 | 160 x 160 | 0,07 kg | Plafond transparent de la cage : la caméra d'appât regarde au travers. |

Calques des DXF : `CONTOUR`, `PERCAGE_D…` (débouchant, un calque par diamètre), `BORGNE_D…_PROF…` (borgne, percé par le
dessus), `LUMIERE`, `A_VERIFIER_D…` (à ne percer qu'après avoir mesuré la pièce du commerce), `TEXTE`.

### `pied`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 0 | 0 | 20 | débouchant | passage du câble 12 V et centrage du moyeu |
| 22,6 | 22,6 | 4,5 | débouchant | vis du moyeu fixe (4 x 30, écrous dessous) |
| -22,6 | 22,6 | 4,5 | débouchant | vis du moyeu fixe (4 x 30, écrous dessous) |
| -22,6 | -22,6 | 4,5 | débouchant | vis du moyeu fixe (4 x 30, écrous dessous) |
| 22,6 | -22,6 | 4,5 | débouchant | vis du moyeu fixe (4 x 30, écrous dessous) |
| 0 | 430 | 12 | débouchant | douille à frapper M10 du pied fileté |
| 0 | 370 | 14 | débouchant | piquet d'ancrage |
| -372,4 | -215 | 12 | débouchant | douille à frapper M10 du pied fileté |
| -320,4 | -185 | 14 | débouchant | piquet d'ancrage |
| 372,4 | -215 | 12 | débouchant | douille à frapper M10 du pied fileté |
| 320,4 | -185 | 14 | débouchant | piquet d'ancrage |
| -32 | -138 | 5,5 | débouchant | vis M5 du poteau de butée |
| 32 | -138 | 5,5 | débouchant | vis M5 du poteau de butée |
| 65,4 | 65,4 | 5,5 | **à vérifier** | vis de la couronne fixe du plateau tournant |
| -65,4 | 65,4 | 5,5 | **à vérifier** | vis de la couronne fixe du plateau tournant |
| -65,4 | -65,4 | 5,5 | **à vérifier** | vis de la couronne fixe du plateau tournant |
| 65,4 | -65,4 | 5,5 | **à vérifier** | vis de la couronne fixe du plateau tournant |
| 80 | 0 | 22 | **à vérifier** | trou d'accès aux vis de la couronne de tête |

### `plateau_tete`

| X | Y | Ø | Profondeur | Pour |
|---|---|---|---|---|
| 0 | 0 | 46 | débouchant | passage du moyeu fixe |
| -55 | 0 | 8,5 | débouchant | vis M8 dans l'âme du mât (tête dessous) |
| -84 | 0 | 9,5 | borgne 14 | insert à visser M6 : équerre arrière du mât |
| -55 | -29 | 9,5 | borgne 14 | insert à visser M6 : équerre latérale du mât |
| 38,6 | -38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| 78,6 | -38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| -55 | 29 | 9,5 | borgne 14 | insert à visser M6 : équerre latérale du mât |
| 38,6 | 38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| 78,6 | 38 | 8 | borgne 13 | insert à visser M5 : support du moteur |
| -0 | -103 | 5 | débouchant | passage des fils du capteur d'origine |
| 56,6 | 56,6 | 5,5 | **à vérifier** | vis de la couronne de tête du plateau tournant |
| -56,6 | 56,6 | 5,5 | **à vérifier** | vis de la couronne de tête du plateau tournant |
| -56,6 | -56,6 | 5,5 | **à vérifier** | vis de la couronne de tête du plateau tournant |
| 56,6 | -56,6 | 5,5 | **à vérifier** | vis de la couronne de tête du plateau tournant |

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

28 modèles, 53 pièces, environ 649 g d'ASA clair (blanc ou gris clair : il chauffe moins au soleil).
Réglages : buse de 0,4 mm, couches de 0,2 mm, 4 parois, remplissage de 25 %. La poulie du moyeu gagne à être imprimée en
couches de 0,12 mm. Les masses supposent ces réglages.

| Pièce | Qté | Encombrement (mm) | Masse l'une | Pose sur le plateau | Supports | Rôle |
|---|---|---|---|---|---|---|
| `gousset_portique` | 2 | 5 x 84 x 90 | 15 g | à plat | non | Gousset plat d'un angle du portique, sur les faces avant : empêche la traverse de tourner sur ses deux vis en bout. |
| `moyeu_poulie` | 1 | 80 x 80 x 48 | 32 g | bride à plat, dents en haut | non | Moyeu fixe : se visse sur le pied, traverse le plateau de tête, porte la poulie de 60 dents et laisse passer le câble. |
| `support_moteur` | 1 | 60 x 94 x 28 | 21 g | table à plat (pièce retournée) | non | Table du motoréducteur (arbre vers le bas) ; ses lumières tendent la courroie. |
| `butee_poteau` | 1 | 90 x 46 x 46 | 23 g | sur le flanc (le profil en L à plat) | non | Poteau fixe sur le pied : son doigt arrête le coulisseau de la tête ; sa languette porte l'aimant d'origine. |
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

`jupe_cage` et `moyeu_poulie` n'ont pas de fichier STEP (plusieurs mégaoctets chacun) : le STL suffit à l'impression, et
`python3 station.py` les régénère.
