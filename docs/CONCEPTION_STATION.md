# Conception de la station de rucher

Suite du dossier (`DOSSIER_STATION_RUCHER.md`) : la station dessinée pièce par pièce, prête à construire, en modules du
commerce, avec l'antenne directive, la cage de capture, le distributeur d'appât et la caméra de veille.

**Rien n'est construit.** Tout ce qui suit sort d'un modèle 3D et de calculs ; les cotes des pièces du commerce dont je
n'ai pas le plan sont signalées « à vérifier ».

## 1. En bref

- Le modèle complet est dans `materiel/station/` : sources paramétrées, 31 pièces à imprimer (STL, STEP), 8 plaques à
  usiner (DXF), plans cotés, schéma de câblage, nomenclature.
- Ce qu'il faut acheter est dans `COMMANDE_STATION.md` : **environ 2 000 €** tout compris, contre 1 280 € au dossier.
- Trois choses changent par rapport au dossier : une courroie entre le moteur et l'axe, une tête de 10 kg et non 3, et
  des ancres au sol obligatoires (§ 3).
- **Le vent passe par de l'acier** : la tête tourne sur un tube d'acier fixe par deux roulements à billes espacés de
  15 cm, et non sur un plateau tournant. Marge d'au moins 2,9 partout à 100 km/h, 1,7 à 130 km/h (§ 10).
- La cage et le distributeur ne se montent pas en même temps (§ 4.8 et 4.9).
- Avant d'usiner et d'imprimer : la table d'essai, puis la mesure de six pièces du commerce (§ 9).

![Vue d'ensemble](../materiel/station/plans/vue_ensemble.png)

## 2. Cotes principales

Repère : origine au sol sur l'axe de rotation, Z vers le haut, X vers l'avant (là où regardent les caméras), Y à gauche.

| Niveau | Z (mm) |
|---|---|
| Dessus du pied (réglable par les trois pieds filetés) | 150 |
| Roulement bas, sous le plateau de tête | 185 à 192 |
| Dessus du plateau de tête, pied du mât | 203 |
| Plateau haut (roulement haut, appui de la barre) | 337 à 355 |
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
derrière l'axe de rotation, le moteur à 63,1 mm devant.

![Élévation de face](../materiel/station/plans/plan_face.png)

![Élévation de profil](../materiel/station/plans/plan_profil.png)

## 3. Ce que la conception détaillée change au dossier

| | Dossier | Conception | Conséquence |
|---|---|---|---|
| Entraînement | moteur dans l'axe, accouplé à un moignon | moteur à côté de l'axe, courroie GT2 sur une poulie fixe de 80 dents | réduction totale 107,4:1 ; jeu ramené de 1° à 0,25° sur la tête ; le centre de l'axe est libre |
| Ce qui porte la tête | un roulement à plateau | un tube d'acier fixe et deux roulements à billes espacés de 152 mm | le vent ne fait plus fléchir ni contreplaqué ni plateau tournant |
| Passage du 12 V | boucle de câble à l'extérieur | câble dans le tube, qui se vrille de ± 190° sur 28 cm | rien ne pend, rien ne s'accroche |
| Codeur du moteur | sur l'arbre arrière | aucun : ce moteur n'a pas d'arbre arrière | les pas perdus se voient au repère d'origine et au recalage sur le paysage |
| Masse de la tête | 2,9 kg | 10,2 kg (10,8 avec le distributeur) | voir le vent |
| Inertie de la tête | 0,10 kg·m² | 0,21 kg·m² | 0,22 N·m pour accélérer à 60 °/s² : toujours très peu pour ce moteur |
| Renversement à 100 km/h | 24 N·m | 136 N·m | **ancres obligatoires** (sans elles la station bascule vers 47 km/h) ; avec elles, marge de 2,9 ou plus (§ 10) |
| Budget | ≈ 1 280 € | ≈ 2 000 € | détail dans `COMMANDE_STATION.md` |

La tête pèse plus parce que le dossier ne comptait ni le portique, ni les plateaux, ni les boîtiers garnis, ni la
visserie. Elle reste équilibrée : son centre de gravité tombe à 7 mm de l'axe.

## 4. Les sous-ensembles

### 4.1 Pied, axe fixe et roulements

![Coupe de l'axe](../materiel/station/plans/coupe_axe.png)

- **Pied** : étoile à trois pattes en contreplaqué filmé de 18 mm, doublée au centre par un disque de Ø 200 collé
  dessous. Au bout de chaque patte, un pied fileté M10 (mise à niveau) ; 60 mm avant, un trou de Ø 14 pour une ancre.
- **Axe fixe** : une bride de sol de plomberie (fonte galvanisée, 4 trous) boulonnée à travers le pied et son renfort,
  et un tube d'acier fileté 33/42 (1"1/4) de 200 mm vissé à fond dedans. Le tube s'arrête 3 mm sous la barre ; le
  recouper si la bride reçue le fait monter plus haut. Le câble 12 V passe à l'intérieur.
- **Deux roulements à billes 6810** (50 x 65 x 7), à 152 mm l'un de l'autre. Chacun est tenu dans une cage imprimée
  vissée sous un plateau, et tourne sur une bague imprimée enfilée sur le tube : la bague basse est posée sur le
  bossage de la bride et porte le poids de la tête ; la bague haute est collée sur le tube.
- **Plateau de tête** (disque de Ø 240, roulement bas) et **plateau haut** (134 x 200 mm, roulement haut) : le mât
  traverse le plateau haut par un trou carré, et la barre des caméras est posée dessus.
- **Chemin du vent** : mât → les deux plateaux, poussés dans leur plan → roulements → tube → bride → pied → ancres.
  Aucune pièce de contreplaqué ne travaille plus en flexion autour du mât.

![Pied vu de dessus](../materiel/station/plans/plan_pied.png)

### 4.2 Entraînement

![Axe, entraînement et butée](../materiel/station/plans/vue_entrainement.png)

- **Poulie fixe de 80 dents**, imprimée, enfilée sur le tube : elle repose sur la bague basse et se bloque par deux
  vis pointeau M4. Sa denture est large de 12,5 mm : elle accepte une courroie de 6 ou de 10 mm.
- **Motoréducteur** 26,85:1 dans la tête, arbre vers le bas, sur une table imprimée. Poulie de 20 dents, **courroie
  fermée de 232 mm** (116 dents), entraxe 63,1 mm. Quand le moteur tourne, il roule autour de la poulie fixe et emmène
  la tête.
- Les quatre lumières de la table tendent la courroie (± 4,5 mm).
- Réduction totale 107,4:1. En huitièmes de pas : 171 840 micropas par tour, soit 0,0021° par micropas. À 45 °/s le
  moteur tourne à 805 tr/min ; 60 °/s lui en demandent 1 074, à essayer.
- **Par grand vent la tête se met d'elle-même face au vent.** Le vent de biais la fait tourner avec 1,1 N·m à
  60 km/h, 2,0 N·m à 80, 3,2 N·m à 100. Moteur coupé, ce qui est son état de repos, elle ne résiste qu'à 1,5 à
  2,5 N·m (estimation : couple de cran du moteur multiplié par 107). Vers 70 à 90 km/h elle pivote donc jusqu'à
  présenter sa face, le mât derrière comme la queue d'une girouette : elle y offre 15 % de prise en moins que de
  trois quarts, et ni la courroie ni le réducteur ne forcent. Elle se recale sur son origine au réveil.

### 4.3 Butée et origine

- **Butée à ± 189°** : un poteau fixe porte un doigt qui passe au-dessus du bord du plateau de tête. Il ne rencontre
  qu'un **coulisseau** qui glisse de 36° dans une lumière en arc du plateau : c'est ce jeu qui donne plus d'un tour.
- **Origine** : un capteur à effet Hall sous le bord du plateau de tête passe au-dessus d'un aimant logé dans le socle
  du poteau, au milieu de la course. L'approcher toujours du même côté, lentement.

### 4.4 Mât, barre et nacelles des caméras

- **Mât** : profilé 30 x 30 de 879 mm, à 55 mm derrière l'axe. En bas : une vis M8 par dessous dans son âme taraudée et
  deux équerres ; ce pied n'a plus de couple à tenir, seulement une poussée. Au passage du plateau haut : deux
  équerres dessous. En haut : une vis M8 et trois équerres sous le plateau d'appât.
- **Barre** : profilé de 1 m, contre la face avant du mât et posée sur le plateau haut. Une vis la traverse en son
  milieu et se prend dans la rainure du mât ; deux vis montent du plateau haut dans sa rainure du dessous.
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
  au-dessus de la barre. L'axe de rotation passe dedans : le câble 12 V monte droit depuis le sommet du tube.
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

- **8 plaques** : sept en contreplaqué filmé de 18 mm (un demi-panneau suffit), une en polycarbonate de 3 mm. Saturer
  les chants (époxy ou peinture).
- **31 modèles imprimés, 57 pièces, 0,69 kg d'ASA clair.** La plus grande est la jupe (174 x 204 x 105 mm) ; la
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

1. **Profilés** : couper le mât à 879 mm (la chute donne le potelet de 84), les poteaux à 340, la traverse à 300.
   Tarauder les âmes (M8 si le trou fait 6,8 mm, sinon M6) : mât aux deux bouts, poteaux en bas, traverse aux deux
   bouts, potelet en bas. Percer à Ø 8,5 chaque poteau à 325 mm du bas et la traverse en son milieu ; percer à Ø 5,5
   le milieu de la barre.
2. **Pied** : coller le renfort sous le centre, percer les quatre trous d'après la bride, boulonner la bride
   (4 boulons M6 x 60, rondelles larges dessous). Visser le tube à fond avec du frein-filet. Douilles à frapper et
   pieds filetés ; poteau de butée (2 vis M5 x 35) avec son aimant collé.
3. **Roulement bas** : bague basse sur le tube, posée sur le bossage. Roulement dans sa cage, cage vissée sous le
   plateau de tête (4 vis à bois 4 x 16), méplat du côté du mât. Descendre le plateau : le roulement coiffe la bague.
4. **Sur le plateau de tête** : inserts, mât (vis M8 x 40 par dessous, rondelle large, deux équerres), coulisseau
   (vis M5 x 45, rondelle large et écrou frein dessous, serrés sur le pion et non sur le bois), porte-capteur dessous.
5. **Entraînement** : poulie fixe sur le tube, collier en haut, posée sur la bague basse ; ses deux vis pointeau.
   Moteur sur sa table (4 vis M3 x 10 par dessous), poulie, courroie, table sur ses quatre inserts.
6. **Roulement haut** : bague haute collée sur le tube (époxy), son dessus à 9 mm sous le sommet. Cage et roulement
   sous le plateau haut ; enfiler le plateau sur le mât et sur le tube, deux équerres dessous, puis vérifier que la
   tête tourne librement avant de tout serrer.
7. **Barre** : posée sur le plateau haut (2 vis M5 x 25 par dessous), vis M5 x 40 au travers vers le mât ; chapes,
   nacelles (inserts à chaud M4), goulotte.
8. **Boîtier** : percer le dos (2 trous) et découper le fond (28 x 124 mm, la demi-plaque sert de gabarit), platine,
   passe-câbles, casquette.
9. **Haut** : plateau d'appât (vis M8 fraisée dans l'âme du mât, trois équerres dessous), poteaux (vis M8 par
   dessous, deux équerres chacun), traverse (vis M8 x 50 à travers les poteaux, deux goussets), potelet (vis M8 x 50 à
   travers la traverse, une équerre), antenne, caméra de veille.
10. **Appât** : colonnes et disque (3 vis M5 x 110 fraisées), ou cales du distributeur. Cage : pinces et tiges,
    tirants et plafond, jupe, servomoteur, manivelle, biellette.
11. **Câbles** : nappes dans la goulotte, les autres le long du mât par des attaches imprimées, toujours avec une
    goutte d'eau avant d'entrer dans un boîtier. Mastic sur les fentes des nacelles.

Visserie inox : M3 x 10, 12, 16 ; M4 x 10, 12 et 30 ; M5 x 10, 12, 16, 20, 25, 35, 40, 45, 110 ; M6 x 16, 30 fraisées
et 60 ; M8 x 40 et 50 ; vis à bois 4 x 16 ; vis M2 et M2,5 pour les cartes ; rondelles larges ; écrous frein.

## 8. Réglages

- **Aplomb** : niveau à bulle sur le plateau de tête, dans deux directions, par les pieds filetés ; puis les ancres,
  vissées en biais et tendues par une sangle ou un fil sur chaque patte.
- **Courroie** : la poulie fixe est centrée par le tube, il n'y a rien à régler que la tension : la courroie doit
  fléchir de 3 mm sous le doigt. Faire faire un tour à la tête à la main : elle doit tourner sans point dur.
- **Origine** : régler la hauteur de l'aimant pour que le capteur bascule franchement ; noter l'azimut de l'origine à
  l'étalonnage (dossier, § 8).
- **Caméras** : site au rapporteur, puis l'étalonnage fait le reste. Mise au point avant de coller les vitres.
- **Cage** : régler les deux positions du servomoteur pour que la manivelle s'arrête juste sur ses deux alignements ;
  vérifier que la jupe tombe sans coincer, tête tournée dans plusieurs directions.

## 9. À mesurer à la réception, avant de fabriquer ce qui s'y fixe

| Pièce du commerce | Ce qu'il faut mesurer | Ce que ça commande |
|---|---|---|
| Bride de sol et tube | diamètre et perçage de la bride, hauteur de son bossage, diamètre réel du tube | cinq cotes de `parametres.py`, calques « A_VERIFIER » des DXF, hauteur de la bague basse, alésage des bagues et de la poulie |
| Motoréducteur | face du réducteur : centrage (Ø 22 ?), vis (4 M3 sur Ø 28 ?) | la table du moteur |
| Cartes des caméras | entraxe des quatre trous (34 mm ?), hauteur des objectifs | corps et capots des nacelles |
| Carte Camarray | place de ses connecteurs une fois sur le Raspberry | longueur des nappes : s'il manque du mou, rapprocher les longues focales à 0,86 m ou essayer des nappes de 600 mm |
| Profilés | diamètre du trou central | taraudage M8 ou M6 |
| Distributeur, antenne, caméra de veille, servomoteur, boîtiers | hauteur et pied du distributeur, fixation de l'antenne, trous de la carte, bras du servomoteur, bossages | cales, platine d'antenne, plots, manivelle, platine |

Changer une cote dans `materiel/station/cao/parametres.py` puis relancer les scripts refait pièces, plans et
nomenclature.

## 10. Ce que le modèle a vérifié

- **Collisions** : aucune entre les 100 éléments, cage ouverte ou fermée, ni dans la variante « distributeur ».
- **Rotation** : sur ± 190°, aucune pièce de la tête ne rencontre une pièce fixe, sauf le doigt de butée et le
  coulisseau, qui sont faits pour.
- **Masses** : tête 10,2 kg avec la cage, 10,8 kg avec le distributeur garni ; partie fixe 4,4 kg.

### Tenue au vent

Le calcul prend, pour douze directions de vent, la surface réellement exposée de chaque pièce (ce qui est masqué ne
compte pas) et lui donne son coefficient de traînée : 2 pour un profilé carré, 1,2 ailleurs. Le pire est le vent de
trois quarts : 0,39 m² de surface de traînée, contre 0,33 de face et 0,21 de côté.

| Vent | Poussée | Renversement | Dans le tube, au ras de la bride | Roulement le plus chargé | Dans le mât, au plateau haut | Traction sur une ancre |
|---|---|---|---|---|---|---|
| 60 km/h | 66 N | 49 N·m | 38 N·m | 243 N | 28 N·m | 32 N |
| 80 km/h | 117 N | 87 N·m | 67 N·m | 431 N | 50 N·m | 97 N |
| 100 km/h | 183 N | 136 N·m | 104 N·m | 674 N | 79 N·m | 181 N |
| 130 km/h | 310 N | 230 N·m | 177 N·m | 1 139 N | 133 N·m | 341 N |

Marges, c'est-à-dire limite d'élasticité divisée par l'effort :

| Vent | Tube d'acier | Roulements et leurs bagues | Mât | Pattes du pied | Ancres |
|---|---|---|---|---|---|
| 80 km/h | 4,6 | 8,1 | 5,7 | 4,2 | 10 |
| 100 km/h | 2,9 | 5,2 | 3,7 | 3,0 | 5,5 |
| 130 km/h | 1,7 | 3,1 | 2,2 | 1,9 | 2,9 |

- Limites prises : 306 N·m pour le tube au fond de son filet (acier à 195 MPa), 3 500 N pour une bague imprimée,
  288 N·m pour le mât, 35 MPa pour le contreplaqué, 1 000 N pour une ancre à visser.
- **Sans ancres la station bascule vers 47 km/h** : le poids ne retient que 30 N·m. Si le sol refuse les ancres, lester
  chaque patte : 9 kg pour tenir 80 km/h, 17 kg pour 100 km/h.
- La station peut donc rester montée dans les coups de vent de la saison. Le premier à céder serait le tube d'acier,
  qui plierait sans casser vers 140 à 170 km/h selon les rafales ; si plus de 130 km/h sont annoncés, la coucher
  reste prudent.
- Ce calcul remplace celui de la première version (plateau tournant du commerce), où trois points étaient à leur
  limite à 100 km/h et où il fallait coucher la station avant une tempête.

Ce que le calcul ne dit pas : les rafales secouent plus qu'un vent régulier (compter un tiers de marge en moins) ; les
coefficients de traînée sont ceux des formes simples ; le module de flexion du profilé est à lire sur sa fiche. Et le
modèle ne dit rien de la tenue des pièces imprimées au soleil et au gel, de l'étanchéité des nacelles, du
comportement de la poulie imprimée sous la courroie dans la poussière, de la réaction des frelons à la jupe.

## 11. Ce qui reste à faire

1. La table d'essai (dossier, § 11) : c'est elle qui dit si la suite vaut la dépense.
2. Mesurer les pièces du § 9, corriger les paramètres, refaire les fichiers.
3. Imprimer d'abord une nacelle, les deux bagues, la poulie fixe et la table du moteur : ce sont les pièces qui
   peuvent demander une retouche.
4. Écrire le programme du superviseur (§ 6) et le logiciel de la station (dossier, § 6).

## 12. Refaire les fichiers

```
cd materiel/station/cao
pip install cadquery ezdxf matplotlib numba
python3 station.py        # vérifications, STL, STEP, DXF, bilan.json   (≈ 2 min)
python3 nomenclature.py   # NOMENCLATURE.md
python3 plans.py          # plans et vues                                (≈ 5 min)
python3 cablage.py        # schéma de câblage
python3 commande.py       # docs/COMMANDE_STATION.md
```
