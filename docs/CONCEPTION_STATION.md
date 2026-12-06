# Conception de la station de rucher

Suite du dossier (`DOSSIER_STATION_RUCHER.md`) : la station dessinée pièce par pièce, prête à construire, en modules du
commerce, avec l'antenne directive, la cage de capture, le distributeur d'appât et la caméra de veille.

**Rien n'est construit.** Tout ce qui suit sort d'un modèle 3D et de calculs ; les cotes des pièces du commerce dont je
n'ai pas le plan sont signalées « à vérifier ».

## 1. En bref

- Le modèle complet est dans `materiel/station/` : sources paramétrées, 28 pièces à imprimer (STL, STEP), 6 plaques à
  usiner (DXF), plans cotés, schéma de câblage, nomenclature.
- Ce qu'il faut acheter est dans `COMMANDE_STATION.md` : **environ 2 000 €** tout compris, contre 1 280 € au dossier.
- Trois choses changent par rapport au dossier : une courroie entre le moteur et l'axe (le câble 12 V passe ainsi au
  centre), une tête de 10 kg et non 3, et des ancres au sol obligatoires (§ 3).
- La cage et le distributeur ne se montent pas en même temps (§ 4.8 et 4.9).
- Avant d'usiner et d'imprimer : la table d'essai, puis la mesure de six pièces du commerce (§ 9).

![Vue d'ensemble](../materiel/station/plans/vue_ensemble.png)

## 2. Cotes principales

Repère : origine au sol sur l'axe de rotation, Z vers le haut, X vers l'avant (là où regardent les caméras), Y à gauche.

| Niveau | Z (mm) |
|---|---|
| Dessus du pied (réglable par les trois pieds filetés) | 150 |
| Dessus du plateau de tête, pied du mât | 178 |
| Axe de la barre des caméras | 370 |
| Axe de basculement des caméras | 426 |
| Dessous et dessus du boîtier d'électronique | 390 et 540 |
| Boîtier du récepteur de tags | 900 à 1060 |
| Dessus du plateau d'appât | 1100 |
| Appât (dessus du disque, ou du distributeur) | 1185 |
| Plafond de la cage | 1285 |
| Vitre de la caméra d'appât | 1378 |
| Axe de la traverse du portique | 1425 |
| Centre de l'antenne | ≈ 1495 |
| Sommet (dôme de la caméra de veille) | 1577 |

Emprise au sol : pied en étoile de 823 x 722 mm, pieds filetés sur un cercle de Ø 860. Barre : 1 m. Le mât est à 55 mm
derrière l'axe de rotation, le moteur à 58,6 mm devant.

![Élévation de face](../materiel/station/plans/plan_face.png)

![Élévation de profil](../materiel/station/plans/plan_profil.png)

## 3. Ce que la conception détaillée change au dossier

| | Dossier | Conception | Conséquence |
|---|---|---|---|
| Entraînement | moteur dans l'axe, accouplé à un moignon | moteur à côté de l'axe, courroie GT2 sur une poulie fixe de 60 dents | réduction totale 80,55:1 ; jeu ramené de 1° à 0,33° sur la tête ; le centre de l'axe est libre |
| Passage du 12 V | boucle de câble à l'extérieur | câble dans l'axe, qui se vrille de ± 190° sur 27 cm | rien ne pend, rien ne s'accroche |
| Codeur du moteur | sur l'arbre arrière | aucun : ce moteur n'a pas d'arbre arrière | les pas perdus se voient au repère d'origine et au recalage sur le paysage |
| Masse de la tête | 2,9 kg | 10,1 kg (10,6 avec le distributeur) | voir le vent |
| Inertie de la tête | 0,10 kg·m² | 0,21 kg·m² | 0,22 N·m pour accélérer à 60 °/s² : toujours très peu pour ce moteur |
| Renversement à 100 km/h | 24 N·m | 80 à 160 N·m | **ancres obligatoires** (sans elles la station bascule un peu au-dessus de 40 km/h) ; tenue garantie jusqu'à 80 km/h seulement (§ 10) |
| Budget | ≈ 1 280 € | ≈ 2 000 € | détail dans `COMMANDE_STATION.md` |

La tête pèse plus parce que le dossier ne comptait ni le portique, ni les plateaux, ni les boîtiers garnis, ni la
visserie. Elle reste équilibrée : son centre de gravité tombe à 7 mm de l'axe.

## 4. Les sous-ensembles

### 4.1 Pied et plateau tournant

- **Pied** : étoile à trois pattes en contreplaqué filmé de 18 mm. Au bout de chaque patte, un pied fileté M10 (mise à
  niveau) ; 60 mm avant, un trou de Ø 14 pour une ancre de sol.
- **Plateau tournant** du commerce, à billes, en aluminium : Ø 200, intérieur 145, épaisseur 10 (à vérifier). Une
  couronne se visse sur le pied, l'autre sous le plateau de tête ; un trou d'accès dans le pied permet de serrer les vis
  de la tête une par une en la tournant.
- **Plateau de tête** : disque de Ø 240 en contreplaqué de 18 mm. Il porte le mât, le moteur, le coulisseau de butée.

![Pied vu de dessus](../materiel/station/plans/plan_pied.png)

### 4.2 Entraînement

![Entraînement et butée](../materiel/station/plans/vue_entrainement.png)

- **Moyeu fixe** imprimé, vissé sur le pied et centré dans son trou de Ø 20. Il traverse le plateau de tête, porte une
  **poulie GT2 de 60 dents** et laisse un passage de Ø 16 pour le câble.
- **Motoréducteur** 26,85:1 dans la tête, arbre vers le bas, sur une table imprimée. Poulie de 20 dents, **courroie
  fermée de 200 mm**, entraxe 58,6 mm. Quand le moteur tourne, il roule autour de la poulie fixe et emmène la tête.
- Les quatre lumières de la table tendent la courroie (± 4,5 mm).
- Réduction totale 80,55:1. En huitièmes de pas : 128 880 micropas par tour, soit 0,0028° par micropas. À 60 °/s le
  moteur tourne à 805 tr/min ; s'il chante, descendre à 45 °/s.
- La courroie sert aussi de limiteur : au-delà d'un couple de l'ordre de 1 à 2 N·m sur la tête (estimation, à mesurer)
  elle saute une dent au lieu de forcer le réducteur, donné pour 3 N·m. La tête se recale ensuite sur son origine.
- Vent de côté à 100 km/h : 1,8 N·m autour de l'axe (calcul pessimiste). Moteur coupé, la tête tient par le couple de
  cran du moteur multiplié par 80.

### 4.3 Butée et origine

- **Butée à ± 189°** : un poteau fixe porte un doigt qui passe au-dessus du bord du plateau de tête. Il ne rencontre
  qu'un **coulisseau** qui glisse de 36° dans une lumière en arc du plateau : c'est ce jeu qui donne plus d'un tour.
- **Origine** : un capteur à effet Hall sous le bord du plateau de tête passe au-dessus d'un aimant logé dans le pied du
  poteau, au milieu de la course. L'approcher toujours du même côté, lentement.

### 4.4 Mât, barre et nacelles des caméras

- **Mât** : profilé 30 x 30 de 904 mm, à 55 mm derrière l'axe. En bas : une vis M8 par dessous dans son âme taraudée et
  trois équerres. En haut : même principe sous le plateau d'appât.
- **Barre** : profilé de 1 m, contre la face avant du mât. Une vis la traverse en son milieu et se prend dans la rainure
  du mât ; une équerre la soutient par dessous.
- **Quatre nacelles** imprimées, sur la rainure du dessus de la barre : elles coulissent (l'écartement se règle),
  basculent de 0 à 40° et pivotent de quelques degrés. Position de départ : longues focales à ± 450 mm, inclinées de 8° ;
  grands champs à ± 250 mm, inclinés de 25°.
- Chaque nacelle : un corps pour la carte de 40 x 40 mm (quatre plots au pas de 34 mm, à vérifier), un capot avec une
  **vitre de montre de Ø 30** collée au silicone, une chape. Capot court à demi-visière pour les grands champs ; capot
  rallongé à visière tubulaire de 50 mm pour les longues focales.
- **Nappes** : chacune sort sous sa nacelle, se plie à 45° et court sur le dessus de la barre, sous une goulotte
  adhésive, jusqu'au boîtier posé juste au-dessus. Longueur utile : 475 à 505 mm pour les longues focales selon la
  place de la carte Camarray, 300 à 330 mm pour les grands champs. Donc quatre nappes de 500 mm, et pour les longues
  focales c'est juste : voir § 9.

### 4.5 Boîtier d'électronique

- Boîtier étanche de 200 x 150 x 77 mm, dos contre la face avant du mât (deux vis dans la rainure), fond 5 mm
  au-dessus de la barre. L'axe de rotation passe dedans : le câble 12 V monte droit depuis le moyeu.
- **Passe-câbles** en deux demi-plaques imprimées, à l'intérieur, sur une découpe du fond : quatre fentes pour les
  nappes, huit encoches pour les câbles ronds. Le fond regarde la barre : la pluie n'y arrive pas.
- **Platine** imprimée au dos : plots du Raspberry Pi 5 (58 x 49 mm) et du modem (58 x 23 mm), grille de trous au pas
  de 10 mm pour le reste. Le Raspberry est en bas, près des fentes.
- **Casquette** de 120 x 280 mm, 15 mm au-dessus du boîtier, tenue par un support imprimé dans la rainure du mât.
- Chaleur : le dossier donnait + 8 °C à l'ombre pour 8 W ; rien ne change.

### 4.6 Récepteur de tags et antenne directive

- **Récepteur** : une deuxième carte du portatif dans un boîtier de 160 x 90 x 60 mm au dos du mât, sous le plateau
  d'appât, connecteurs vers le bas. Elle reçoit du 5 V par un câble USB ; les trames arrivent au Raspberry par
  Bluetooth, comme sur le portatif.
- **Antenne** plate de 8,5 dBi sur un potelet de 84 mm (la chute du mât) dressé sur la traverse. Elle regarde devant,
  comme les caméras, et tourne avec la tête : c'est le balayage étudié dans `ETUDE_STATION_RADIO.md`. Son ouverture
  n'est pas publiée ; une antenne de même gain est donnée pour 70° : à mesurer avant de se fier aux ± 5° de l'étude.
- Un câble coaxial de 1 m suffit (0,9 m de trajet). Une platine imprimée adapte la fixation de l'antenne au potelet (à
  vérifier).

### 4.7 Plateau d'appât et portique

- **Plateau d'appât** : disque de Ø 370 en contreplaqué de 18 mm, centré sur l'axe, à 1,10 m.
- **Portique** : deux poteaux de 340 mm à ± 165 mm, une traverse de 300 mm tenue par une vis en bout de chaque côté
  et deux goussets plats imprimés sur la face avant. Tout ce qui surplombe l'appât s'accroche dans la rainure du
  dessous de la traverse et coulisse.
- **Caméra d'appât** (Camera Module 3) dans un petit boîtier à vitre, 193 mm au-dessus de l'appât. Ses deux connecteurs
  du Raspberry étant pris, elle y arrive par une paire d'adaptateurs et un câble HDMI fin.

![Portique](../materiel/station/plans/plan_portique.png)

### 4.8 Cage de capture

La logique est celle de `ETUDE_CAGE_CAPTURE.md` ; voici la mécanique.

- **Coupelle** sur un disque de Ø 220 porté par trois colonnes : l'appât est à 85 mm du plateau.
- **Plafond** fixe en polycarbonate, Ø 160, à 100 mm au-dessus de l'appât, pendu à deux tiges filetées. La caméra
  d'appât regarde au travers.
- **Jupe** imprimée d'une pièce : Ø 174, hauteur 103, 106 barreaux de 1,6 mm espacés de 3,4 mm. Au repos elle est
  relevée autour de la caméra ; elle descend de 97 mm sur le disque. Deux tiges inox de Ø 5 la guident.
- **Servomoteur** étanche derrière la traverse, manivelle de 48,5 mm, biellette de 100 mm. Ouverte, la manivelle est
  en haut ; fermée, en bas : dans les deux cas manivelle et biellette sont alignées, la jupe ne peut pas faire tourner
  le servomoteur, et on peut couper son alimentation.
- Deux contacts magnétiques confirment « ouverte » et « fermée ». Un bouton « fait » sur un poteau.
- **Sûreté** : si le courant manque, la cage reste où elle est. Deux parades : le superviseur, toujours alimenté,
  rouvre de lui-même après 30 minutes sans nouvelles du Raspberry ; et l'axe du bas de la biellette est une goupille
  qu'on retire à la main.

### 4.9 Distributeur d'appât

- Le distributeur à cinq compartiments (Ø 29 cm) se pose sur le plateau, entre trois cales, à la place du disque et de
  la cage. La caméra d'appât glisse de 85 mm sur la traverse pour surplomber le compartiment ouvert.
- **Cage ou distributeur, pas les deux** : la jupe ne peut pas se refermer sur un compartiment ouvert au bord d'un
  appareil de 29 cm, et ses tiges passent là où il se pose. Passer de l'un à l'autre : une dizaine de minutes à la clé Allen (estimation).

![Variante distributeur](../materiel/station/plans/vue_distributeur.png)

### 4.10 Caméra de veille

- Une caméra USB grand angle (carte de 38 x 38 mm) sous un dôme, tout en haut du potelet : elle voit le ciel entier
  par-dessus l'antenne. Elle reste l'« observatrice » du dossier (§ 4.5) : à valider avant d'y croire.

### 4.11 Coin énergie

Rien à fabriquer : panneau de 115 W sur un châssis inclinable ancré par quatre ancres, régulateur et batterie dans un
coffret à l'ombre du panneau, à 5-10 m au sud. La station se branche sur la **sortie utilisation** du régulateur, qui
protège la batterie. Dimensionnement : dossier, § 3.

## 5. Pièces à fabriquer

Liste complète, cotes des perçages, pose sur le plateau de l'imprimante : `materiel/station/NOMENCLATURE.md`.

- **6 plaques** : cinq en contreplaqué filmé de 18 mm (un demi-panneau suffit), une en polycarbonate de 3 mm. Saturer
  les chants (époxy ou peinture).
- **28 modèles imprimés, 53 pièces, 0,65 kg d'ASA clair.** La plus grande est la jupe (174 x 204 x 105 mm) ; la
  platine fait 186 x 136 mm.

![Plaques à usiner](../materiel/station/plans/planches_cnc.png)

![Pièces à imprimer](../materiel/station/plans/pieces_imprimees.png)

## 6. Câblage

![Câblage](../materiel/station/plans/cablage.png)

**Alimentation.** Le 12 V arrive par deux fils. Dans le boîtier : un fusible d'entrée, puis quatre départs.

| Départ | Fusible | Module | Sert à |
|---|---|---|---|
| Superviseur | F4, 1 A | abaisseur 5 V 0,5 A, toujours en marche | Pico 2 (par une diode Schottky sur VSYS) |
| Principal | F1 seul, 5 A | abaisseur 5 V 5,5 A | Raspberry Pi 5 (cordon USB-C court), modem |
| Servomoteur | F3, 2 A | abaisseur 6 V 2,5 A | servomoteur de la cage |
| Moteur | F2, 2 A | pilote TMC2209, condensateur de 100 µF | motoréducteur |

L'entrée EN des deux gros abaisseurs est tirée à la masse par un transistor 2N7000 que commande le Pico : sans ordre,
ils marchent. Ne jamais brancher ni débrancher le moteur sous tension.

**Superviseur (Raspberry Pi Pico 2).**

| Broche | Sens | Relié à |
|---|---|---|
| VSYS | ← | 5 V permanent, par la diode |
| 3V3 | → | logique du pilote de moteur, modules I²C |
| GP2, GP3, GP4 | → | pas, sens, marche du pilote |
| GP6 | ← | capteur d'origine (collecteur ouvert, rappel interne) ; le capteur est alimenté en 5 V |
| GP7 | → | signal du servomoteur |
| GP8, GP9 | ← | contacts « fermée » et « ouverte » (vers la masse, rappels internes) |
| GP10 | ← | bouton « fait » |
| GP11 | → | transistor de l'abaisseur principal (1 = arrêt) |
| GP12 | → | transistor de l'abaisseur du servomoteur (1 = arrêt) |
| GP14, GP15 | ↔ | I²C : inclinomètre, température et humidité |
| GP26 | ← | tension d'entrée par un pont 47 kΩ / 10 kΩ |
| USB | ↔ | Raspberry Pi 5 |

**Raspberry Pi 5.** Port caméra 1 : carte Camarray (quatre nappes). Port caméra 0 : caméra d'appât. USB : modem,
Pico, caméra de veille, alimentation du récepteur. Bluetooth : récepteur de tags, régulateur solaire. Régler
`usb_max_current_enable=1`, puisque l'alimentation n'est pas celle d'origine.

**Sections.** 2 x 2,5 mm² du coin énergie au pied (0,7 V de chute à 5 A sur 10 m) ; 2 x 1,5 mm² souple dans l'axe ;
0,75 mm² pour le 5 V du Raspberry ; 0,5 mm² ailleurs.

**Ce que le superviseur doit savoir faire** (son programme reste à écrire) :

- couper le 5 V du Raspberry la nuit et le rendre au matin, à l'heure que le Raspberry lui a donnée avant de s'éteindre ;
- chien de garde : sans nouvelles pendant 5 minutes, couper 10 secondes puis rétablir ;
- pointer : rampe de 60 °/s², 60 °/s au plus, refus au-delà de ± 185°, recherche de l'origine à 10 °/s ;
- cage : alimenter le servomoteur le temps du mouvement, vérifier le contact, rouvrir seul après 30 minutes de silence ;
- mesurer la tension, l'aplomb (alerte si la station a bougé) et la température du boîtier.

La nuit il ne reste que le Pico, son abaisseur et le pilote au repos : de l'ordre de 0,3 W (estimation, à mesurer).

## 7. Montage

1. **Profilés** : couper le mât à 904 mm (la chute donne le potelet de 84), les poteaux à 340, la traverse à 300.
   Tarauder les âmes (M8 si le trou fait 6,8 mm, sinon M6) : mât aux deux bouts, poteaux en bas, traverse aux deux
   bouts, potelet en bas. Percer à Ø 8,5 chaque poteau à 325 mm du bas et la traverse en son milieu ; percer à Ø 5,5
   le milieu de la barre.
2. **Pied** : douilles à frapper et pieds filetés, moyeu (4 vis M4 x 30 à tête fraisée), couronne fixe du plateau tournant, poteau de
   butée (2 vis M5 x 35) avec son aimant collé.
3. **Plateau de tête** : inserts, mât (vis M8 x 40 par dessous, rondelle large, trois équerres), puis pose sur la
   couronne par le trou d'accès. Coulisseau : vis M5 x 35 (pas plus longue : il n'y a que 10 mm sous le plateau), rondelle
   large et écrou frein bas dessous, serrés sur le pion et non sur le bois. Porte-capteur vissé dessous.
4. **Entraînement** : moteur sur sa table (4 vis M3 x 10 par dessous), poulie, courroie, table sur ses quatre inserts.
5. **Barre** : vis M5 x 40 au travers, équerre dessous, chapes, nacelles (inserts à chaud M4), goulotte.
6. **Boîtier** : percer le dos (2 trous) et découper le fond (28 x 124 mm, la demi-plaque sert de gabarit), platine,
   passe-câbles, casquette.
7. **Haut** : plateau d'appât (vis M8 fraisée dans l'âme du mât, trois équerres dessous), poteaux (vis M8 par
   dessous, deux équerres chacun), traverse (vis M8 x 50 à travers les poteaux, deux goussets), potelet (vis M8 x 50 à
   travers la traverse, une équerre), antenne, caméra de veille.
8. **Appât** : colonnes et disque (3 vis M5 x 110 fraisées), ou cales du distributeur. Cage : pinces et tiges, tirants
   et plafond, jupe, servomoteur, manivelle, biellette.
9. **Câbles** : nappes dans la goulotte, les autres le long du mât par des attaches imprimées, toujours avec une
   goutte d'eau avant d'entrer dans un boîtier. Mastic sur les fentes des nacelles.

Visserie inox : M3 x 10, 12, 16 ; M4 x 10, 12 et 30 ; M5 x 10, 12, 16, 20, 35, 40, 110 ; M6 x 16 et 30 fraisées ; M8 x 40
et 50 ; vis M2 et M2,5 pour les cartes ; rondelles larges ; écrous frein.

## 8. Réglages

- **Aplomb** : niveau à bulle sur le plateau de tête, dans deux directions, par les pieds filetés ; puis les ancres.
- **Centrage du moyeu** : courroie en place, faire faire un tour à la tête à la main. Si la tension varie, desserrer
  le moyeu, le pousser du côté tendu, resserrer. Puis tendre : la courroie doit fléchir de 3 mm sous le doigt.
- **Origine** : régler la hauteur de l'aimant pour que le capteur bascule franchement ; noter l'azimut de l'origine à
  l'étalonnage (dossier, § 8).
- **Caméras** : site au rapporteur, puis l'étalonnage fait le reste. Mise au point avant de coller les vitres.
- **Cage** : régler les deux positions du servomoteur pour que la manivelle s'arrête juste sur ses deux alignements ;
  vérifier que la jupe tombe sans coincer, tête tournée dans plusieurs directions.

## 9. À mesurer à la réception, avant de fabriquer ce qui s'y fixe

| Pièce du commerce | Ce qu'il faut mesurer | Ce que ça commande |
|---|---|---|
| Plateau tournant | diamètres, épaisseur, perçage des deux couronnes | quatre cotes de `parametres.py`, calques « A_VERIFIER » des DXF |
| Motoréducteur | face du réducteur : centrage (Ø 22 ?), vis (4 M3 sur Ø 28 ?) | la table du moteur |
| Cartes des caméras | entraxe des quatre trous (34 mm ?), hauteur des objectifs | corps et capots des nacelles |
| Carte Camarray | place de ses connecteurs une fois sur le Raspberry | longueur des nappes : s'il manque du mou, rapprocher les longues focales à 0,86 m ou essayer des nappes de 600 mm |
| Profilés | diamètre du trou central | taraudage M8 ou M6 |
| Distributeur, antenne, caméra de veille, servomoteur, boîtiers | hauteur et pied du distributeur, fixation de l'antenne, trous de la carte, bras du servomoteur, bossages | cales, platine d'antenne, plots, manivelle, platine |

Changer une cote dans `materiel/station/cao/parametres.py` puis relancer les scripts refait pièces, plans et
nomenclature.

## 10. Ce que le modèle a vérifié

- **Collisions** : aucune entre les 90 éléments, cage ouverte ou fermée, ni dans la variante « distributeur ».
- **Rotation** : sur ± 190°, aucune pièce de la tête ne rencontre une pièce fixe, sauf le doigt de butée et le
  coulisseau, qui sont faits pour.
- **Masses** : tête 10,1 kg avec la cage, 10,6 kg avec le distributeur garni ; partie fixe 4,1 kg.
- **Vent**, en comptant la surface de chaque pièce sans qu'elles se masquent (pessimiste) :

  | Vent | Poussée | Renversement | Traction sur une ancre |
  |---|---|---|---|
  | 60 km/h | 75 N | 58 N·m | 49 N |
  | 80 km/h | 133 N | 102 N·m | 125 N |
  | 100 km/h | 207 N | 160 N·m | 223 N |

  Le poids ne retient que 29 N·m. Une ancre à visser tient plusieurs fois ces 223 N.
- **Résistance** (ordres de grandeur, même calcul pessimiste). Le vent de face donne au pied du mât un moment de
  44 N·m à 60 km/h, 79 N·m à 80 km/h, 123 N·m à 100 km/h. À 80 km/h le pied du mât et le plateau de tête ont une marge
  de 2 ou plus. **À 100 km/h trois points sont près de leur limite** : l'assemblage du pied du mât (une vis M8 et trois équerres, que j'estime bon pour
  170 N·m), le plateau de tête (23 MPa pour un bouleau qui en supporte 40) et le plateau tournant, donné pour 120 kg
  posés à plat et non pour un couple : c'est le point que je connais le moins. Les pattes du pied sont loin de la leur (13 MPa, 4 mm de flèche).
- **Donc** : la station est dessinée pour rester montée jusqu'à 80 km/h. Tempête annoncée : débrancher le connecteur
  sous le pied, retirer les trois ancres, coucher la station (13 kg). Pour la laisser dehors par tous les temps, il
  faudrait un plateau tournant de Ø 300 et un plateau de tête doublé : ce n'est pas dessiné.

Ce que le modèle ne dit pas : la tenue réelle des pièces imprimées au soleil et au gel, l'étanchéité des nacelles, le
comportement de la poulie imprimée sous la courroie, dans la poussière, la réaction des frelons à la jupe.

## 11. Ce qui reste à faire

1. La table d'essai (dossier, § 11) : c'est elle qui dit si la suite vaut la dépense.
2. Mesurer les pièces du § 9, corriger les paramètres, refaire les fichiers.
3. Imprimer d'abord une nacelle, le moyeu et la table du moteur : ce sont les trois pièces qui peuvent demander une
   retouche.
4. Écrire le programme du superviseur (§ 6) et le logiciel de la station (dossier, § 6).

## 12. Refaire les fichiers

```
cd materiel/station/cao
pip install cadquery ezdxf matplotlib numba
python3 station.py        # vérifications, STL, STEP, DXF, bilan.json   (≈ 2 min)
python3 nomenclature.py   # NOMENCLATURE.md
python3 plans.py          # plans et vues                                (≈ 4 min)
python3 cablage.py        # schéma de câblage
python3 commande.py       # docs/COMMANDE_STATION.md
```
