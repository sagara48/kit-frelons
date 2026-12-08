# Balise d'appât : la station reprise de zéro, dix fois moins chère

Demande (6 décembre 2026) : un modèle efficace et moins cher, même s'il n'y a pas ou moins de caméras, quitte à
fabriquer une carte sur mesure ; reprendre de zéro.

Ce document repart de la question — que faut-il vraiment mesurer pour trouver un nid ? — au lieu de repartir de la
station à plateau tournant (`DOSSIER_STATION_RUCHER.md`, `CONCEPTION_STATION.md`, ≈ 2 000 €). Il compare les principes
possibles, chiffre le meilleur par simulation, puis le dessine pièce par pièce.

**Rien n'a été essayé sur du matériel.** Les chiffres viennent de deux programmes du dépôt (§ 15), du modèle 3D et de
prix relevés le 6 décembre 2026. Ce qui est estimé est marqué « est. ».

![vue d'ensemble](../materiel/balise/plans/vue_ensemble.png)

## Réponse courte

- **Une « balise d'appât » à ≈ 210 € de pièces**, sans moteur ni réglage : le pot à mèche de la méthode classique sur
  un piquet, une caméra au-dessus pour reconnaître les frelons marqués et chronométrer leurs absences, un œil grand
  angle tourné vers le ciel pour noter la direction de chaque départ, un panneau de 6 W qui sert de toit, la 4G.
  2,3 kg, onze pièces à imprimer, quatre fils.
- **Ce qu'elle donne seule** : la direction du nid à 2,4-3° près, c'est-à-dire aussi bien qu'un bon observateur, mais
  pour tous les vols et sans personne ; la distance par le chrono, avec une vitesse supposée, donc à 60-75 m près pour
  un nid à 400 m. Le nid est placé à 60-80 m du vrai.
- **Ce qu'elles donnent à plusieurs** : deux balises écartées de 250 m placent le nid à ≈ 40 m, trois à ≈ 25 m. C'est
  ce que faisait la station à plateau (22 m), pour le tiers du prix et sans rien qui tourne.
- **L'œil est ce qui compte.** Trois balises sans œil, au chrono seul, placent le nid à 120-200 m et se trompent de
  plus de 700 m une fois sur cinq. Supprimer toutes les caméras n'est donc pas la bonne économie ; la bonne est de
  supprimer le plateau, la stéréo et les 11 W qui demandaient 115 W de panneau.
- **Pas de carte sur mesure** : une carte du commerce à ≈ 50 € porte déjà le processeur, la 4G, le chargeur solaire,
  la jauge, le lecteur de carte SD et le connecteur de caméra. À l'unité, la refaire coûterait plus cher (§ 12).
- **Ce qu'on perd** : la vitesse de chaque frelon, que seule la stéréo mesurait ; c'est elle qui donnait la distance à
  12-20 m près avec une seule station. On la remplace par une deuxième et une troisième balise.
- **Ou bien on la retrouve autrement** (§ 13) : une « porte de vitesse », un second œil posé à 50 m sur la ligne de
  vol, date le passage de chaque frelon. La distance passe de 58 m à 12 m près, et **une seule balise place alors le
  nid à 26 m**, comme trois balises ou comme la station à plateau.
- **L'inconnue principale** : la simulation suppose qu'un frelon qui repart prend le cap du nid dès qu'il a fini sa
  boucle, à quelques mètres du pot. C'est ce que suppose aussi la méthode à la main, mais je n'ai trouvé aucune
  mesure faite à 10 m. L'essai coûte ≈ 60 € : l'œil seul, posé près d'un pot à mèche fréquenté (§ 11).
- **Un zoom** (une seconde caméra à focale plus longue, la « lunette » du § 13) suit le frelon jusqu'à 65 à 150 m au
  lieu de 11. La distance n'y gagne rien. La direction y gagne selon ce que fait le frelon : 0,3 à 0,5° si son détour
  dure tout le trajet, presque moitié moins d'erreur (1,0 à 1,4° au lieu de ≈ 2°) si le détour est local, ou si le
  frelon tarde à prendre son cap. Focale moyenne (≈ 62 à 108 €), pas un téléobjectif.
- **Version retenue et dessinée** (§ 14) : la balise, une lunette de 8 mm qui pivote autour du longeron (à la main
  d'abord, puis par un petit moteur pour suivre plusieurs directions) et une porte de vitesse sur un fer planté.
  ≈ 470 € en quatre étapes, chacune décidée sur l'essai de la précédente ; dix pièces à imprimer de plus.

## 1. D'où venait le prix de la station à plateau

| Poste de la station à plateau | Prix | Ce qu'il achetait |
|---|---|---|
| Quatre caméras synchronisées, Raspberry Pi 5 | ≈ 500 € | la position du frelon en 3D, donc sa **vitesse** (c'est elle qui rend la distance précise), et un suivi jusqu'à 100 m |
| Plateau tournant, axe, mât, pied, visserie | ≈ 500 € | pointer les longues focales vers chaque nid ; tenir 10 kg au vent |
| Panneau de 115 W, batterie de 30 Ah, régulateur, 4G | ≈ 590 € | nourrir 11 W toute la journée |
| Électronique de la tête | ≈ 180 € | moteur, superviseur, convertisseurs |
| Compléments (cage, distributeur, antenne, veille) | ≈ 240 € | — |

La méthode que les associations enseignent demande beaucoup moins : un pot à mèche, la direction dans laquelle le
frelon repart, et le temps qu'il met à revenir (100 à 120 m par minute d'absence selon les guides bavarois et
suisse), le tout depuis deux ou trois endroits. La balise automatise exactement cela, et rien d'autre.

## 2. Les principes comparés

| Principe | Ce qu'il donne | Limite | Coût | Verdict |
|---|---|---|---|---|
| **Caméra au-dessus du pot** | qui est là (point de peinture), heures d'arrivée et de départ : le chrono, donc la distance | la vitesse est supposée | ≈ 5 € (elle vient avec la carte) | **retenu** |
| **Œil grand angle vers le ciel** | la direction de chaque départ et de chaque arrivée, tout autour, sans pointage | suit le frelon sur ≈ 11 m ; il lui faut du ciel derrière le frelon | ≈ 55 € avec son Raspberry Pi Zero | **retenu** |
| Deux yeux écartés d'un mètre (stéréo courte) | le cap réel du vol et la vitesse sur les dix premiers mètres | la vitesse près du pot n'est pas la vitesse de route ; deux ordinateurs, un étalonnage | + ≈ 55 € | plus tard, si l'essai montre que la boucle de départ gêne |
| Caméra orientable (un petit moteur ne tourne que la caméra, 20 g) | suivi jusqu'à 35-45 m dans un secteur | il faut savoir où pointer ; un mécanisme dehors ; gain de 0,3 à 0,5° seulement | + ≈ 40 € | non |
| Portique optique autour du pot (barrières infrarouges) | le secteur par lequel le frelon quitte le pot | à 20 cm du pot la direction ne dit rien du nid (boucle de départ, décollage face au vent) | ≈ 20 € | non |
| Couronne de photodiodes qui écoutent le battement des ailes | un frelon dans un secteur du ciel, sans caméra | à 3 m, un frelon ne retire qu'un dix-millième de la lumière d'un secteur de 25° (est.) : mesurable, mais pas mieux qu'une caméra, et c'est une carte analogique à 16 voies à inventer | > 100 € (est.) | non |
| Radar Doppler à 24 GHz | une vitesse radiale | porte à quelques mètres sur un insecte (est.) ; pas de direction | ≈ 10 € | non |
| Pesée du pot | les posés et les envols | un frelon pèse quelques dixièmes de gramme ; le vent appuie bien plus | ≈ 10 € | non |
| Tunnel à capteur de couleur | lit le point de peinture sans caméra | oblige le frelon à passer par un trou : comportement inconnu ; la caméra coûte moins | ≈ 10 € | non |
| Récepteur de tags au pot | présence et chrono d'un frelon tagué | il faut poser un tag ; le toit du kit, sur un trépied, le fait déjà | 0 € | déjà dans le kit |

Hivora Sense (Allemagne, phase pilote 2026) suit la même pente : une petite carte à caméra (Seeed XIAO ESP32-S3
Sense) posée sur un pot à mèche, 30 à 40 € de pièces, plus de 200 exemplaires annoncés sur le terrain. Son site
annonce qu'elle note le cap de départ et le temps de retour d'un frelon marqué ; le guide de montage ne dit pas
comment le cap est mesuré et laisse l'alimentation « ouverte ». La balise reprend l'idée et y ajoute un œil fait pour
la direction, l'énergie et la 4G.

## 3. Ce que dit la simulation

`npx tsx scripts/sim_balise.ts 300 400` (dans `appli/`). Même modèle de vol et mêmes hypothèses que `sim_stereo.ts`,
pour que les chiffres se comparent à ceux de `ETUDE_STEREO.md` : vitesses du radar harmonique, boucle d'orientation de
1 à 2,5 m au départ, écart de 6° d'un vol à l'autre, détour de 3° commun à tous les vols d'un site, zigzag de 10°.
Erreurs médianes, et entre parenthèses la valeur tenue 8 fois sur 10.

### L'œil

| Œil | Un point de l'image à 10 m | Frelon perdu, de dos | de profil | Départs suivis jusqu'à |
|---|---|---|---|---|
| IMX219, objectif de 200° (retenu, flou moyen) | 13 mm | 10 m | 14 m | 10,9 m |
| le même, objectif plus net | 13 mm | 13 m | 19 m | 14,3 m |
| le même, objectif moins net | 13 mm | 8 m | 11 m | 8,5 m |
| caméra HQ de 12 Mpx, objectif de 190° (+ ≈ 45 €) | 11 mm | 16 m | 22 m | 17,4 m |

Le frelon lointain est plus petit qu'un point de l'image, et l'objectif l'étale sur plusieurs points : la portée
dépend surtout de la netteté de l'objectif au bord du champ, là où passent les frelons. C'est la première chose à
mesurer (§ 11). Conséquence utile, tant que l'objectif étale un point sur plus de deux : lire le capteur en
1640 × 1232, points regroupés par quatre, ne coûte presque rien en portée et divise le calcul par quatre.

### Direction, distance, zone à fouiller (nid à 400 m)

| | Direction | Distance | Zone à fouiller |
|---|---|---|---|
| À la main : dix départs suivis à l'œil vers 32 m, cap lu à ± 5° | 3,1° (6,1°) | 73 m (196 m) | 3,3 ha |
| Balise, un frelon marqué, 10 départs et 10 arrivées | 2,9° (5,3°) | 73 m (196 m) | 2,9 ha |
| Balise, trois frelons marqués, 30 départs et 30 arrivées (une demi-journée) | 2,4° (4,5°) | 58 m (125 m) | 1,6 ha |
| Station à plateau (`ETUDE_STEREO.md`), sans tag | 1,8 à 2,6° | 20 m (40 m) | 0,4 à 0,5 ha |

- **La direction ne dépend presque pas de l'œil** : entre l'objectif le moins net (8,5 m de suivi) et la caméra HQ
  (17 m), elle passe de 3,0° à 2,9°. Ce qui la limite est le détour commun à tous les vols d'un site (haie, relief),
  que rien ne moyenne. C'est pourquoi un œil bon marché suffit.
- **La distance n'est pas meilleure qu'à la main**, puisque la vitesse est supposée. Elle s'améliore un peu avec
  plusieurs frelons marqués (leurs vitesses se moyennent).

### Une, deux ou trois balises

Position du nid donnée par l'estimation unique de l'appli (`calc/estim.ts`), balises écartées de 250 m :

| Nid à | Une balise | Deux | Trois | Station à plateau (une) |
|---|---|---|---|---|
| 200 m | 35 m (66 m) | 19 m (32 m) | 14 m (20 m) | — |
| 400 m | 61 m (123 m) | 37 m (63 m) | 25 m (39 m) | 22 m (34 m) |
| 800 m | 127 m (235 m) | 79 m (136 m) | 58 m (100 m) | 40 m (60 m) |

(Trois frelons marqués, 30 départs et 30 arrivées par balise. Avec un seul frelon et vingt vols : 77 m, 44 m et 27 m
à 400 m. À 800 m, trois balises écartées de 400 m font 50 m. Station à plateau : longues focales et chrono du tag.)

- **Trois balises valent la station à plateau à 400 m** (25 m contre 22 m) et restent derrière elle à 800 m (50 à
  58 m contre 40 m), pour ≈ 630 € au lieu de 2 000 €.
- **Sans œil, les balises ne servent pas à placer le nid** : trois anneaux de chrono seuls donnent 123 m (711 m) à
  400 m. Le chrono dit « à peu près à cette distance » ; il ne remplace pas une direction.
- **Une seule balise déplacée** fait le même travail que trois, en trois fois plus de jours.

### Ce qui abîme le résultat

| Cas (nid à 400 m) | Direction, 20 vols | 60 vols | Position, une balise | trois balises |
|---|---|---|---|---|
| Hypothèses de base | 2,9° (5,3°) | 2,4° (4,5°) | 61 m | 25 m |
| Boucles de départ toutes décalées de 1 m du même côté (vent), sans correction | 3,3° (6,0°) | 2,7° (5,0°) | | |
| les mêmes, de 2 m, sans correction | 4,0° (7,0°) | 3,6° (6,3°) | | |
| les mêmes, de 2 m, avec la correction | 2,9° (5,8°) | 2,3° (4,7°) | | |
| Arbres jusqu'à 10° au-dessus de l'horizon tout autour | 3,6° (6,0°) | 2,4° (4,6°) | | |
| Arbres jusqu'à 20° | 4,9° (9,2°) | 3,3° (5,9°) | | |
| Frelons deux fois moins réguliers (écarts et détour doublés) | 6,1° (11,2°) | 5,1° (9,4°) | 78 m | 51 m |

- **La correction de la boucle** : un œil seul ne connaît pas la distance de ce qu'il voit, sauf tout près, où la
  taille de la tache la donne à 20 % près (jusqu'à 5 m). Il sait donc où le frelon a quitté sa boucle et corrige
  l'azimut final. Sans effet quand les boucles n'ont pas de côté préféré, elle annule le biais quand le vent les
  pousse toutes du même côté.
- **Il faut du ciel.** Sous l'horizon le frelon se confond avec le paysage. Le guide suisse demande de toute façon un
  terrain dégagé et un pot surélevé sur un piquet.
- **Le détour commun** (un frelon contourne une haie ou suit un chemin) est la vraie limite, pour la balise comme pour
  l'observateur. Plusieurs balises le diluent : leurs détours ne sont pas les mêmes.

## 4. La balise

![profil coté](../materiel/balise/plans/plan_profil.png)

Tout tient sur un **longeron**, un tube carré d'aluminium de 20 mm long de 800 mm, que deux colliers à vis serrent
sur un piquet de clôture, un poteau ou un trépied. Les pièces imprimées s'y enfilent par des fourreaux et se bloquent
par des vis de pression : rien à percer, hauteurs réglables. La balise se porte d'une main et se déplace en cinq
minutes, ce qui compte puisque la méthode consiste à observer depuis plusieurs endroits.

Le tube est coupé 120 mm plus long que la balise seule ne le demande : c'est, sous l'œil, la place du pivot de la
lunette (§ 14), que les figures montrent montée. Sans elle, rien d'autre ne change.

| Ensemble | Contenu | Pourquoi ainsi |
|---|---|---|
| **Pot** | pot à miel de 500 g à couvercle percé, mèche, dans une coupelle ; **plateau de pose** blanc de Ø 150 posé sur le couvercle | le pot de la méthode classique ; le plateau blanc donne à la caméra un fond uni, et se retire pour remplir |
| **Tête** | boîtier de 200 × 96 × 42 mm sous le panneau : carte, accus, convertisseur ; la **caméra d'appât** regarde par le fond, 285 mm au-dessus du plateau | l'électronique est à l'ombre et au sec ; à 285 mm le plateau entier est dans l'image (279 × 209 mm avec un objectif de 3,6 mm, à vérifier) |
| **Panneau** | 5,5 V, 6 W, 225 × 195 mm, verre et cadre d'aluminium, incliné à 30° face au sud | il sert de toit au pot (la pluie dilue l'appât) et d'ombre au boîtier ; l'eau tombe au-delà du plateau |
| **Œil** | Raspberry Pi Zero 2 W debout dans un corps de Ø 66, caméra IMX219 de 200° sous un dôme de Ø 50, au sommet du longeron, à 1,94 m | rien ne dépasse au-dessus de lui : il voit tout l'horizon ; le câble descend dans le tube |

Hauteurs depuis le sol : plateau de pose 1 200 mm, objectif de la caméra d'appât 1 483 mm, haut du longeron 1 840 mm,
objectif de l'œil 1 940 mm. Le pot est à 140 mm en avant du longeron.

Détails qui comptent :

- **L'objectif de l'œil dépasse de 6 mm le plan de pose du dôme**, dans une cuvette qui descend la caméra : la bague
  du dôme, biseautée, et ses vis à tête fraisée ne cachent rien de l'horizon.
- **Le nord sans boussole** : le panneau regarde le sud, à l'œil. Le logiciel recale ensuite l'azimut sur le soleil,
  qu'il voit passer chaque jour et dont la position se calcule à l'heure et au lieu (prévu à 1° près dans la
  simulation ; une boussole de téléphone fait 5°).
- **Deux consoles imprimées couchées sur le flanc** : les couches sont dans le plan des efforts, sans support.
- **Vent** : 0,066 m² de face, soit 37 N à 100 km/h et 57 N·m au pied du piquet (0,077 m², 44 N et 68 N·m avec la
  lunette). C'est le piquet qui tient ; rien à calculer de plus.
- **Masse** : 2,3 kg avec le pot plein (0,6 kg de pièces imprimées, 0,46 kg de panneau, 0,7 kg de pot) ; 2,8 kg avec
  la lunette et son moteur.

![la tête ouverte](../materiel/balise/plans/vue_tete.png)

## 5. Électronique

![câblage](../materiel/balise/plans/cablage.png)

Les deux blocs de droite, la lunette et le moteur de son pivot, sont décrits au § 14 ; la balise seule s'arrête à
l'œil.

| Module | Rôle |
|---|---|
| **Carte Waveshare ESP32-S3-SIM7670G-4G** | le cerveau qui veille : caméra d'appât, chrono, 4G, Bluetooth vers l'appli, carte SD, charge solaire, jauge des accus ; elle allume l'œil quand il le faut |
| Caméra d'appât (OV2640 ou OV5640, livrée avec la carte) | 800 × 600 : 2,9 points par millimètre, un point de peinture de 3 mm couvre 9 points |
| **Raspberry Pi Zero 2 W + caméra IMX219 de 200°** | l'œil : suit les départs, donne un azimut par vol |
| Convertisseur 5 V à coupure vraie (Pololu U3V70F5) | alimente l'œil depuis les accus ; éteint, il ne laisse rien passer |
| Trois accus 18650 en parallèle (un sur la carte, deux dans un support), fusible de 3 A | 37 Wh |
| Panneau 5,5 V, 6 W | sur l'entrée solaire de la carte, réglée d'origine pour 5 à 6 V |

- **Pourquoi la version SIM7670G et non A7670E** (6 $ de moins) : la première reçoit aussi la bande des 700 MHz, sur
  laquelle Free couvre les campagnes. Avec une carte SIM d'Orange, de SFR ou de Bouygues, l'A7670E convient (bande
  des 800 MHz). À vérifier au rucher avec un téléphone avant d'acheter, comme pour la grosse station.
- **Pourquoi deux processeurs** : la carte ESP32 consomme ≈ 0,25 W (hyp.) et sait tout faire sauf suivre une tache
  d'un ou deux points à dix images par seconde sur 2 à 8 millions de points. Le Raspberry Pi Zero le fait, mais
  consomme ≈ 2,4 W (hyp.) : il ne s'allume que pendant les repas (§ 6).
- **Quatre fils montent à l'œil** : 5 V, masse, et une liaison série dans chaque sens.
- **À relever sur le schéma de la carte avant de câbler** : les broches libres (une sortie pour la commande du
  convertisseur, deux pour la liaison série), le courant de charge, la présence d'une coupure en cas de décharge
  profonde. La fiche du fabricant ne donne pas ces points en clair.
- **Accus au lithium et gel** : ils ne doivent pas être chargés sous 0 °C. La carte ne semble pas avoir de sonde de
  température : avant mars et après octobre, rentrer la balise ou accepter l'usure.
- **Sans 4G** : la même balise marche avec une carte à caméra à 15 €, un petit chargeur solaire et une
  synchronisation par Bluetooth quand on passe ; on perd les alertes. ≈ 40 € de moins (est.).

## 6. Énergie

`npx tsx scripts/calc_balise.ts` (hypothèses de consommation à mesurer sur table ; soleil de
`sim_station_energie.ts`, avec 20 % de pertes pour un chargeur simple et un panneau qui sert de toit).

| Wh par jour | mars | avr. | mai | juin | juil. | août | sept. | oct. | nov. |
|---|---|---|---|---|---|---|---|---|---|
| Heures de vol (hyp.) | 6 | 8 | 11 | 13 | 13 | 13 | 11 | 8 | 6 |
| Panneau de 6 W | 15,0 | 21,3 | 23,8 | 25,6 | 25,8 | 22,9 | 18,7 | 11,3 | 6,3 |
| Base : carte, caméra d'appât, 4G | 2,1 | 2,6 | 3,3 | 3,8 | 3,8 | 3,8 | 3,3 | 2,6 | 2,1 |
| Œil à la demande, 8 visites par heure | 4,3 | 5,4 | 5,4 | 5,4 | 5,4 | 5,4 | 5,4 | 5,4 | 4,3 |
| **Reste** | 8,6 | 13,3 | 15,2 | 16,4 | 16,6 | 13,7 | 10,1 | 3,3 | −0,1 |
| Œil allumé tout le temps de vol | 14,4 | 19,2 | 26,4 | 31,2 | 31,2 | 31,2 | 26,4 | 19,2 | 14,4 |
| Reste, avec deux panneaux | 13,5 | 20,8 | 18,0 | 16,2 | 16,5 | 10,8 | 7,8 | 0,8 | −3,9 |

- **L'œil ne s'ouvre que quand un frelon est à table.** La caméra d'appât voit le frelon se poser ; la carte allume
  le Raspberry Pi, qui démarre en ≈ 25 s pendant que le frelon se sert (40 à 90 s) et suit son départ. Passé
  60 départs dans la journée, la direction ne s'améliore plus (§ 3) : l'œil se repose. Il coûte alors 5,4 Wh par
  jour au plus, et un panneau de 6 W suffit de mars à octobre.
- **Allumé en continu** (pour voir aussi les arrivées), il lui faut un deuxième panneau en parallèle (+ ≈ 12 €). La
  simulation dit que les arrivées n'apportent presque rien : 2,3° sans elles, 2,4° avec.
- **Accus** : 29 Wh utilisables, soit 9 jours sans soleil en base seule, 3 jours et demi avec l'œil à la demande.
- **Novembre** est à l'équilibre : réduire le quota de départs ou ajouter le deuxième panneau.

## 7. Logiciel

Rien n'est écrit. Répartition prévue :

| Où | Quoi |
|---|---|
| **Carte ESP32-S3** (ESP-IDF, comme l'écran de la voiture) | une à deux images par seconde du plateau ; taches sombres de la taille d'un frelon sur le fond blanc ; couleur du point de peinture (blanc, jaune, bleu, rose, rouge) à l'endroit du thorax ; un automate par couleur (arrivé, parti, absent depuis…) ; distance par `estRoundtrip` ; journal sur la carte SD ; marche et arrêt de l'œil ; 4G toutes les demi-heures et à chaque alerte ; Bluetooth vers l'appli, sur le modèle du portatif |
| **Raspberry Pi Zero 2 W** (Python) | image du ciel dix fois par seconde ; fond glissant et points qui bougent ; pistes ; pour chaque départ signalé par la carte : l'azimut du point où le frelon est perdu, corrigé du point de sortie de la boucle ; recalage du nord sur le soleil ; enregistrement brut à la demande, pour régler le suivi sur de vrais vols |
| **Appli** | un écran « Balise » : état, frelons vus, direction et distance de chaque nid avec leur précision, versées dans l'estimation unique comme un relèvement et un anneau (`versLigne`, `versAnneau`) ; plusieurs balises se combinent sans rien de plus |

- **Plusieurs nids** : les caps se rangent en groupes (`directionsNids`, déjà écrit pour la station à plateau). Les
  départs vus par la balise sont plus dispersés (11° au lieu de 6 à 8°). Simulé au § 13 (« Suivre dans plusieurs
  directions ») : l'œil seul sépare deux nids dès 45° d'écart ; avec une lunette qui pivote, dès 25 à 35°.
- **Frelons sans marque** : leurs départs comptent pour la direction ; seul le chrono demande une marque
  (`ETUDE_CHRONO_SANS_MARQUE.md` pour ce qu'on peut en tirer sans elle).
- **Frelon asiatique ou européen** : c'est la caméra d'appât, en couleur et de près, qui tranche (pattes jaunes,
  thorax noir). L'œil ne voit qu'un point.
- **Vie privée** : l'œil regarde le ciel et ne garde que des pistes ; la caméra d'appât ne voit que le plateau. Aucune
  image du paysage n'est gardée ni envoyée.
- **Données** : ≈ 10 Mo par mois (événements, une trentaine de liaisons par jour, une douzaine de vignettes) : le
  forfait à 2 € ou la carte prépayée du dossier (§ 5.4) conviennent.

### Comment l'œil suit un frelon

L'œil ne bouge pas et ne vise rien. Il photographie tout le ciel dix fois par seconde ; c'est le logiciel qui relie,
d'une image à la suivante, les points qui se déplacent. La figure montre un départ tiré de la simulation, tel que
l'œil le verrait (à gauche) et vu de dessus (à droite) : celui des douze départs d'un site dont l'erreur de cap est la
médiane.

![le suivi d'un départ par l'œil](../materiel/balise/plans/suivi_oeil.png)

1. **Le départ est annoncé.** La caméra d'appât voit le frelon quitter le plateau : elle donne l'instant à l'œil, et
   la couleur de la marque s'il en porte une. L'œil, allumé quand le frelon s'est posé (§ 6), est prêt quand il repart.
2. **Ce qui bouge.** L'œil garde une image moyenne du ciel des dernières secondes (le « fond glissant ») et la
   soustrait de chaque nouvelle image. Ciel, nuages lents, branches immobiles s'effacent ; restent de petites taches
   sombres. Une tache compte si son ombre dépasse cinq fois le bruit de l'image.
3. **La piste.** Le frelon décolle sous l'œil, hors de sa vue. Il apparaît au bord du disque, juste au-dessus de
   l'horizon, entre une demi-seconde et quatre secondes après le décollage : tout près, donc en grosse tache (14 à 27
   points de long dans l'exemple). Cette tache ouvre une piste ; à chaque image, la tache la plus proche de l'endroit
   où sa vitesse la place prolonge la piste. Pendant la boucle, elle saute jusqu'à un dixième du disque d'une image à
   l'autre (8 % en médiane), mais c'est alors la plus grosse tache du ciel ; en fin de piste elle ne se déplace
   presque plus (0,15 % du disque par image). Un trou de plus d'une seconde ferme la piste.
4. **La distance, tant qu'il est près.** À moins de 5 m, la tache s'étend sur 4 points ou plus : sa longueur donne
   l'éloignement, à 20 % près (hypothèse). L'œil situe donc le frelon dans l'espace pendant sa boucle et à sa sortie.
5. **La perte.** Vers 11 m (de 10 à 15 m selon qu'il se présente de dos ou de travers), la tache ne fait plus que
   deux points et se noie dans le bruit. Le frelon file alors presque dans l'axe du regard : l'azimut de ses derniers
   points (moyenne des quatre dixièmes de seconde qui précèdent la perte) est celui de l'endroit où il a disparu.
6. **Le cap du vol.** Ce n'est pas tout à fait cet azimut : le frelon n'est pas parti de l'œil, mais de la sortie de
   sa boucle, à quelques mètres de là. Le cap retenu est la droite qui va de la sortie de boucle (étape 4) au point de
   perte, supposé à 10 m dans l'azimut des derniers points. Dans l'exemple : 65° sans correction, 68° corrigé, nid à
   75°.
7. **La direction du nid.** Un départ seul se trompe couramment de 10° (zigzag, écart d'un vol à l'autre, erreur sur
   la sortie de boucle) : les douze de la figure s'étalent de 57 à 97°, et leur moyenne tombe à 76°. C'est la moyenne
   de 20 à 60 départs, et des arrivées quand l'œil reste allumé, qui donne les 2,4 à 2,9° du § 3. Le nord vient du
   passage du soleil dans l'image.

Un départ est suivi trois à dix secondes, soit 30 à 90 images. Ce que l'œil ne fait pas :

- **Il ne reconnaît rien** : un point est un point. Le lien avec un frelon, et avec *ce* frelon marqué, c'est l'heure
  du décollage donnée par la caméra d'appât. Une piste qui ne naît pas au bord du disque, en grosse tache, dans les
  secondes qui suivent un décollage (oiseau, autre insecte, feuille) est écartée.
- **Il n'accompagne pas le frelon jusqu'au nid** : il donne une direction. La distance vient du chrono des absences
  (§ 3), affiné par la porte de vitesse (§ 13).

Ce que la simulation ne contient pas : **le chaînage lui-même**. Elle suppose que toutes les images où le frelon
dépasse le seuil sont rattachées à sa piste, et à elle seule (`voir`, `dernierMorceau` et `capDepart` dans
`sim_balise.ts`). Deux frelons qui décollent ensemble, des feuilles agitées devant l'horizon, un ciel pommelé, les
sauts d'une image à l'autre pendant la boucle : rien de cela n'est simulé. De même, la distance y est tirée de la
taille d'une seule tache ; un vrai suivi la lisserait sur plusieurs images. C'est l'objet des étapes 1 et 2 du § 11
et de l'enregistrement brut prévu sur le Raspberry Pi.

## 8. Liste de commande

Prix TTC relevés le 6 décembre 2026 ; « est. » = estimation. Port non compté (≈ 25 € sur l'ensemble).

| Qté | Pièce | Prix | |
|---|---|---|---|
| 1 | Carte Waveshare ESP32-S3-SIM7670G-4G (avec caméra, étui, antenne GNSS) | 59,00 € | relevé chez openelab.io (en rupture ce jour) ; 42,21 € chez Waveshare, hors port et taxes |
| 1 | Raspberry Pi Zero 2 W | 19,80 € | relevé chez Kubii, **en rupture** sans date ; 18,66 € chez TME, en rupture aussi |
| 1 | Caméra Waveshare IMX219-200 (200°, 0,87 mm) | ≈ 27 € | est. d'après 23,07 £ chez RobotShop UK |
| 1 | Nappe pour Pi Zero, 22 vers 15 points, 73 mm | ≈ 3 € | est. |
| 1 | Carte microSD de 32 Go (œil) | ≈ 8 € | est. |
| 1 | Panneau solaire Waveshare 5,5 V 6 W (réf. 24166) | ≈ 12 € | est. d'après 9,99 $ chez Waveshare |
| 3 | Accus Samsung INR18650-35E | 7,77 € | relevé chez NKON : 2,59 € pièce |
| 1 | Support pour deux accus 18650 en parallèle, porte-fusible et fusible de 3 A | ≈ 5 € | est. |
| 1 | Convertisseur Pololu U3V70F5 | ≈ 22 € | est. d'après 22,95 $ chez Pololu ; 9,59 £ en promotion chez RobotShop UK |
| 1 | Dôme acrylique de Ø 50 à collerette | ≈ 6 € | est. |
| 1 | Verre rond de Ø 20 × 1,5 (fenêtre de la caméra d'appât) | ≈ 2 € | est. |
| 1 | Tube carré d'aluminium 20 × 20 × 1,5, 1 m | ≈ 6 € | est. |
| — | Vis inox M3 et M4, inserts à chaud, deux colliers à vis, fil, joint de mousse | ≈ 12 € | est. |
| 0,6 kg | Filament ASA clair | ≈ 18 € | est. à 30 € le kilo |
| | **Total** | **≈ 208 €** | dont 87 € relevés |

Variantes :

| | Prix |
|---|---|
| Balise sans œil (chrono et alertes seulement) | ≈ 110 € |
| Balise complète | ≈ 210 € |
| Deuxième panneau, pour l'œil en continu | + ≈ 12 € |
| Lunette de 8 mm sur son pivot, tournée à la main (§ 14) | + ≈ 140 € |
| Moteur du pivot, pour suivre plusieurs directions (§ 14) | + ≈ 30 € |
| Porte de vitesse : un second œil sur un tube d'un mètre, avec une batterie USB (§ 13 et § 14) | + ≈ 90 € (est.) |
| **Version retenue** : balise, lunette motorisée et porte de vitesse (§ 14) | ≈ 470 € |
| Antenne 4G extérieure, si la couverture est faible | + ≈ 6 € (est.) |
| Trois balises | ≈ 630 € |
| Station à plateau (`COMMANDE_STATION.md`) | ≈ 2 000 € |

Par saison : la carte SIM, le sirop, la peinture de marquage. Le pot, son couvercle et la mèche viennent de la
miellerie.

## 9. Pièces à imprimer

![pièces](../materiel/balise/plans/pieces_imprimees.png)

Onze pièces, ≈ 0,6 kg d'ASA, toutes dans `materiel/balise/stl` (posées comme sur le plateau) et `step`. La lunette
en ajoute sept et la porte de vitesse trois (§ 14).

| Pièce | Encombrement en place (mm) | Masse | Pose |
|---|---|---|---|
| `console_tete` | 130 × 40 × 60 | 65 g | couchée sur un flanc |
| `console_pot` | 186 × 40 × 60 | 88 g | couchée sur un flanc |
| `coupelle_pot` | 96 × 96 × 28 | 27 g | fond sur le plateau |
| `plateau_pose` (blanc) | 150 × 150 × 10 | 43 g | dessus contre le plateau, pour une surface lisse |
| `boitier` | 204 × 96 × 42 | 106 g | fond sur le plateau |
| `couvercle` (blanc) | 215 × 101 × 32 | 65 g | dessous sur le plateau, crochets en l'air |
| `appui_panneau` | 71 × 40 × 72 | 66 g | couché sur un flanc |
| `mors_panneau` | 26 × 40 × 26 | 8 g | couché sur un flanc |
| `corps_oeil` | 80 × 80 × 126 | 113 g | debout, fourreau en bas |
| `cuvette_oeil` | 62 × 62 × 20 | 13 g | fond sur le plateau |
| `bague_dome` | 80 × 80 × 5 | 9 g | retournée |

Le modèle est paramétrique (`materiel/balise/cao/cotes.py`) : diamètre du pot, taille du panneau, hauteur de
l'objectif se changent en une ligne. Contrôle fait par le modèle : aucune pièce n'en pénètre une autre.

**À mesurer à la réception, avant d'imprimer** : la carte (longueur, épaisseur avec son support d'accu, place du
connecteur de caméra) ; le panneau (225 × 195 × 17,6 annoncés) ; le dôme (Ø 50, collerette de Ø 60) ; la caméra de
l'œil (hauteur de l'objectif, 18 mm supposés ; entraxe des trous, 21 × 12,5 supposés) ; le pot (Ø 88, hauteur 113).

## 10. Montage, pose, réglage

1. **Imprimer**, poser les inserts à chaud : M4 dans les fourreaux et les bras des consoles, M3 dans les poteaux du
   boîtier et la collerette de l'œil.
2. **Longeron** : couper le tube à 800 mm ; percer un trou de Ø 9 dans la face avant, à 466 mm du bas (passage du
   câble de l'œil vers le boîtier).
3. **Œil** : Raspberry Pi dans ses glissières, nappe vers la cuvette, caméra vissée sur ses quatre plots, quatre fils
   descendus dans le tube ; dôme, joint, bague et trois vis. Un sachet déshydratant dans le corps.
4. **Tête** : verre collé dans son lamage, sous le boîtier ; boîtier vissé sur sa console par deux vis M4, de
   l'intérieur ; caméra d'appât dans son berceau, objectif dans le trou, un point de colle ; carte dans son étui et
   support d'accus tenus par de la mousse adhésive ; convertisseur ; fils. Couvercle sur un joint de mousse.
5. **Panneau** : arête basse dans les deux crochets du couvercle, arête haute sur l'appui ; mors et sa vis.
6. **Pot** : couvercle percé à Ø 8, mèche (lavette ou éponge) qui touche le fond ; coupelle vissée sur sa console ;
   plateau de pose sur le couvercle.
7. **Pose** : à 20 m des ruches, en terrain dégagé, sur un piquet ; deux colliers autour du piquet et du longeron ;
   panneau vers le sud ; plateau à 1,2 m.
8. **Mise en route par l'appli** (Bluetooth) : position de la balise prise sur le téléphone, heure, carte SIM.
9. **Marquer** les frelons qui reviennent régulièrement, un point de couleur sur le thorax, une couleur par frelon,
   comme dans la méthode à la main. Sirop liquide seulement : avec une pâte le séjour au nid s'allonge et fausse le
   chrono.

## 11. Essais par étapes, et ce qui reste inconnu

| Étape | Dépense | Ce qu'on apprend | Seuil pour continuer |
|---|---|---|---|
| **1. L'œil seul**, cet hiver | ≈ 60 € (Pi Zero, caméra, carte SD), sur une batterie USB | cadence réelle sur le Pi Zero ; netteté au bord du champ ; portée sur une bille noire de 25 mm pendue sous le drone, dont la télémétrie donne la distance | 10 images par seconde en 1640 × 1232 ; bille suivie à 8 m sur fond de ciel |
| **2. Le même œil près d'un pot fréquenté**, une heure ou deux sur sa batterie USB | rien de plus | **le frelon prend-il le cap du nid dans les dix premiers mètres ?** dispersion réelle des départs ; enregistrements pour régler le suivi | cap moyen de vingt départs à moins de 10° d'une direction connue (nid déjà trouvé, ou relevé à la main) |
| **3. La carte et la caméra d'appât** | ≈ 60 € | lecture des points de peinture sur des photos de frelons marqués ; consommation de jour et en sommeil ; 4G au rucher | 9 points sur 10 reconnus ; moins de 0,4 W de jour, moins de 0,02 W en sommeil |
| **4. Une balise complète** | le reste, ≈ 90 € | direction et chrono sans personne ; taux de départs accrochés ; tenue dehors | direction stable à 5° près d'un jour à l'autre, et juste sur le premier nid trouvé |
| **5. Deux autres balises** | ≈ 420 € | la position à trois, comparée aux nids trouvés | — |

L'étape 1 peut se faire dès maintenant ; l'étape 2 attend les frelons (les fondatrices viennent au sirop dès le
printemps). Si elle échoue, rien d'autre n'a été acheté. Avec une lunette posée à côté de l'œil (≈ 62 € de plus
pour la courte, ≈ 110 € pour celle de 8 mm qui a été retenue), l'étape 2 dit aussi si le cap vu à 60 m est le même
que le cap vu à 10 m. La suite — lunette sur son pivot, moteur, porte de vitesse — a ses propres essais au § 14.

Ce que les calculs ne disent pas :

- **Le comportement au départ.** Les guides notent qu'un frelon relâché décrit des cercles ou des huit avant de
  prendre son cap, et que les insectes suivent volontiers haies, ruisseaux et chemins. Si le cap ne se fixe qu'au-delà
  de 15 m, un œil qui porte à 11 m ne suffit pas : la direction passe de 2,5° à 4,6-5,2°. Deux parades sont simulées
  au § 13 (« Avec un zoom ») : laisser l'œil allumé pour voir aussi les arrivées, puis ajouter une lunette courte
  (≈ 62 €, qui suit le frelon jusqu'à 65 m).
- **Le fond.** Ciel uni, la portée tient ; ciel pommelé, feuilles qui bougent, autres insectes : plus de fausses
  pistes. Le tri se fait par le lien avec un départ vu à l'appât, pas par la forme.
- **La lecture des marques** par une petite carte, en plein air, sous un toit : à voir sur photos.
- **La tenue dehors** : buée sous le dôme, chaleur du Raspberry Pi dans son corps fermé (≈ 15 °C au-dessus de l'air
  en marche continue au soleil, d'après un calcul sommaire), ASA au soleil, accus au gel.
- **La rupture de stock du Raspberry Pi Zero 2 W**, sans date de retour le jour du relevé.

## 12. Et une carte sur mesure ?

Elle porterait le processeur, le module 4G, le chargeur, les connecteurs des deux caméras et le convertisseur de
l'œil. En cinq exemplaires montés, il faut compter plus de 100 € pièce (est.), des semaines de délai et une partie
radio à réussir du premier coup, là où la carte du commerce coûte ≈ 50 € et se remplace en quelques jours. Le calcul
s'inverse vers dix à vingt balises (une association, un groupement de défense sanitaire) : une carte unique à ≈ 45 €
(est.) ferait alors gagner ≈ 30 € et une heure de câblage par balise. À revoir quand une première balise aura fait
ses preuves.

La même logique écarte, pour l'instant, l'œil sur microcontrôleur seul (≈ 30 € au lieu de ≈ 90 €) : c'est possible
si l'essai montre que 5 images par seconde sur un million de points suffisent, mais le réglage du suivi demande
d'abord des enregistrements de vrais vols, que le Raspberry Pi sait faire et pas lui.

## 13. Améliorer la distance et la précision

Question (6 décembre, suite) : en partant de cette base, que peut-on gagner sur la distance et sur la précision ?

Pour un nid à 400 m, la balise seule se trompe de 58 m en distance et de 2,4° en direction, soit 17 m en travers.
C'est donc la distance qu'il faut soigner. Elle repose sur deux suppositions : la vitesse du frelon, qui varie d'un
tiers d'un frelon à l'autre, et son séjour au nid.

| Amélioration (nid à 400 m, trois frelons marqués, 30 départs et 30 arrivées) | Coût | Distance | Nid placé à |
|---|---|---|---|
| Balise seule (rappel) | — | 58 m (125 m) | 61 m (123 m) |
| Règle de distance étalonnée, six frelons marqués (dix vols chacun dans chaque sens) | rien | 33 m (63 m) | 43 m (69 m) |
| la même, dix frelons marqués | rien | 26 m (48 m) | — |
| **Porte de vitesse à 50 m** (un second œil) | ≈ 90 € (est.) | **12 m (25 m)** | **26 m (38 m)** |
| Deux portes, à 50 et 100 m | ≈ 180 € (est.) | 13 m (24 m) | 25 m (40 m) |
| Porte faite d'un téléphone posé au sol, le temps d'une séance | rien | 13 m (25 m) | 26 m (38 m) |
| Porte, un seul frelon marqué et 20 vols | | 21 m (35 m) | 34 m (52 m) |
| le même frelon avec un tag | un tag | 13 m (24 m) | 26 m (39 m) |
| Porte, et deux autres balises à 250 m | ≈ 720 € en tout | — | 20 m (32 m) |
| Lunette de 16 mm ajoutée à la balise (un zoom, voir plus bas) | ≈ 155 € | inchangée | 62 m (119 m), contre 62 m (120 m) sans elle sur les mêmes vols |
| Station à plateau (rappel) | ≈ 2 000 € | 12 à 20 m | 22 m (34 m) |

### La porte de vitesse

- **Ce que c'est** : un second œil (les trois mêmes pièces imprimées, un Raspberry Pi Zero et sa caméra de 200°) sur
  un tube d'un mètre planté à 50 m du pot, dans la direction que la balise a trouvée le premier jour. Il regarde le
  ciel et note l'instant où chaque frelon passe au plus près de son zénith.
- **Ce qu'on en tire** : la balise sait quand un frelon marqué quitte le pot et quand il y revient ; le temps entre le
  pot et la porte, sur une longueur mesurée au décamètre, donne sa vitesse à l'aller et au retour. La distance du nid
  devient (absence − séjour au nid) ÷ (1/vitesse d'aller + 1/vitesse de retour), avec des vitesses mesurées.
- **Ce que dit la simulation** (`HYP='{"porteM":50}'`) : 94 % des départs et 98 % des arrivées sont datés, les
  vitesses sont justes à 4 % près, la distance passe de 58 m à 12 m près.
- **Un téléphone posé au sol** fait la même porte le temps d'une séance : son champ est plus étroit, il ne date que
  6 passages sur 10, et cela suffit (13 m). Il ne sert pas à la direction (2,8° contre 2,3° pour un œil).
- **L'œil d'une deuxième balise** peut servir de porte à la première avant d'aller à son propre poste : rien à acheter.

| Nid à | Balise seule | Balise et sa porte | Porte, et deux autres balises | Station à plateau |
|---|---|---|---|---|
| 200 m | 35 m (66 m) | 16 m (23 m) | — | — |
| 400 m | 61 m (123 m) | 26 m (38 m) | 20 m (32 m) | 22 m (34 m) |
| 800 m | 127 m (235 m) | 45 m (73 m) | 36 m (55 m) | 40 m (60 m) |

Ce qu'elle suppose, et ce qui la met en défaut :

- **Le frelon vole près du rucher comme en route.** Entre le pot et une porte à 50 m, il démarre ou il freine : la
  vitesse lue est 3 à 4 % trop basse avec mes hypothèses (une seconde et demie pour prendre sa vitesse, freinage à
  12 m). Si en réalité il lui faut le double, une porte à 50 m lit 10 à 15 % trop bas et la distance est fausse de
  38 m ; à 100 m, de 18 m. **Deux portes, à 50 et 100 m, n'ont pas ce défaut** : la vitesse est prise entre elles, en
  plein vol (12 à 13 m dans les deux cas). Une seule porte posée à 50 m puis à 100 m, en deux séances, revient au
  même : c'est la différence des deux temps qui compte (non simulé à part).
- **Le frelon passe à moins d'une douzaine de mètres au-dessus de la porte.** Plus haut, l'œil de 200° ne le voit
  plus ; le téléphone, lui, porte à 80 m mais voit moins large.
- **Quand plusieurs frelons volent en même temps.** La porte ne lit pas les marques : elle date des passages. La
  balise, elle, sait quel frelon marqué part et à quel instant, et voit aussi partir les autres. Trois façons de
  rendre un passage à son frelon, comparées dans `sim_porte_trafic.ts` (trois frelons marqués, dix départs chacun,
  des frelons sans marque sur la même ligne de vol, la porte datant 94 % des passages). Erreur médiane sur la
  vitesse, puis part des frelons marqués mal mesurés (vitesse fausse de plus de 15 %) :

  | Frelons sans marque sur la même ligne | Départs isolés | Le premier passage qui suit le départ | Les départs isolés seulement | Les délais empilés |
  |---|---|---|---|---|
  | 30 départs par heure (2 ou 3 frelons) | 53 % | 2 %, 1 % mal mesurés | 2 %, 3 % sans mesure | 2 %, aucun |
  | 120 par heure (9 frelons) | 20 % | 2 %, 7 % | 3 %, 48 % sans mesure | 2 %, 1 % |
  | 300 par heure (23 frelons) | 4 % | 4 %, 23 % | 96 % sans mesure | 2 %, 3 % |
  | 600 par heure (45 frelons) | 1 % | 14 %, 49 % | aucune mesure | 2 %, 7 % |
  | 1 200 par heure (90 frelons) | 1 % | 45 %, 76 % | aucune mesure | 2 %, 14 % |

  Rendre le passage au frelon qui vient de partir ne tient que pour quelques frelons. Ne garder que les départs
  isolés (aucun autre départ à moins de 20 s) est juste, mais il n'en reste plus dès une dizaine de frelons. La bonne
  méthode est d'**empiler les délais** : pour un frelon marqué, on relève les délais entre chacun de ses départs et
  tous les passages qui suivent. Les vrais tombent au même endroit, parce que sa vitesse change peu d'un vol à
  l'autre ; les faux s'étalent ; on prend le sommet. Elle tient jusqu'à une vingtaine de frelons du même nid sur le
  pot (3 % de frelons mal mesurés) et encore à 45 (7 %). Vingt départs par frelon au lieu de dix divisent ces ratés
  par deux ou trois ; un téléphone, qui ne date que 6 passages sur 10, les double ; des frelons moins réguliers (10 %
  d'un vol à l'autre) les doublent ou les triplent. Les frelons des autres nids ne comptent pas : ils ne passent pas
  au-dessus de la porte. Les arrivées se traitent de la même façon (non simulé à part).
- **Les arrivées doivent être vues** : pendant une séance de porte, l'œil de la balise reste allumé. Sans les
  arrivées, la vitesse de retour reste supposée et la distance retombe à 29 m (60 m).
- **Les horloges** de la balise et de la porte sont accordées à 0,05 s près (Wi-Fi entre les deux, ou un module
  d'horloge à 3 €) ; la porte est repérée au décamètre, et son azimut par l'œil de la balise sur une lampe posée
  dessus au crépuscule.
- **Frelons deux fois moins réguliers** : 73 % des départs datés, distance à 15 m près, nid à 41 m.

### Sans rien acheter

- **Étalonner la règle de distance.** Le chrono suppose des vitesses moyennes ; or un frelon lent pèse plus dans les
  durées qu'un frelon rapide, et la distance sort trop grande de 13 % en moyenne. Une règle apprise sur les nids
  déjà trouvés (« tant de mètres par seconde d'absence », ce que font les guides avec leurs 100 à 120 m par minute)
  n'a pas ce biais : l'appli sait déjà apprendre ses réglages sur les nids trouvés.
- **Marquer plus de frelons.** Un observateur en suit un ou deux ; la caméra les suit tous. Avec la règle
  étalonnée : 46 m à trois frelons, 33 m à six, 26 m à dix. Cinq couleurs en deux points (thorax et abdomen) font
  vingt-cinq marques.
- **Mesurer le séjour au nid.** Le guide suisse compte 25 à 30 s avec du sirop ; l'appli en suppose 55. Chaque
  seconde d'écart déplace le nid de 2,5 m, et aucune simulation ne voit cette erreur puisqu'elle connaît la vraie
  valeur. Un seul frelon porteur d'un tag la mesure (le tag chronomètre lui-même ses trajets et ses séjours au nid) ;
  le premier nid trouvé aussi, puisque avec la porte tout le reste est connu.

### La direction

- **Elle ne bouge presque pas** : 2,4° avec l'œil, 2,3° par la porte, 2,2° avec la caméra HQ qui porte à 17 m.
  Ce qui la limite est le détour commun à tous les vols d'un site, que la simulation fixe à 3° par hypothèse.
  Mieux voir ne le corrige pas, tant que ce détour dure tout le trajet ; s'il est local, voir plus loin le corrige
  (« Avec un zoom », plus bas).
- **Ce qui l'améliore est un autre point de vue** : chaque balise a son propre détour. Avec la porte, trois balises
  placent le nid à 20 m à 400 m et à 36 m à 800 m.
- **Pour un nid lointain**, avancer la balise de 300 à 400 m sur la ligne : toutes les erreurs diminuent avec la
  distance (16 m pour un nid à 200 m).

### Avec un zoom : la lunette

Question (6 décembre, suite) : et avec un zoom ?

Un objectif plus long voit plus loin, mais dans une fenêtre : la portée grandit comme la focale, le champ rétrécit
d'autant. Il ne peut donc pas remplacer l'œil, qui doit voir tous les départs, tout autour, sans rien pointer. Il s'y
ajoute : une seconde caméra, la « lunette », sur le même longeron, tournée à la main vers la direction que l'œil a
trouvée sur les dix premiers départs. Trois versions simulées (`HYP='{"lunetteMm":16}'` ; objectifs supposés aussi
nets que celui de la caméra HQ du § 3) :

| Lunette | Champ | Frelon perdu, de dos à de profil | Prix, avec son Raspberry Pi |
|---|---|---|---|
| **Courte** : Camera Module 3 (4,74 mm), mise au point bloquée à l'infini | 66° × 41° (68° × 42° dans le calcul) | 57 à 81 m | ≈ 62 € |
| **Longue** : caméra HQ et objectif de 16 mm | 22° × 17° | 173 à 248 m | ≈ 155 € |
| **Longue qui suit le frelon** : 25 mm sur deux axes motorisés (la poursuite de `ETUDE_POURSUITE.md`), borne haute | 14° × 11°, déplacé avec le frelon | 270 à 388 m | ≈ 250 € (est.) |

Résultat pour un nid à 400 m. À gauche de « contre », la balise avec sa lunette ; à droite, l'œil seul sur les mêmes
vols. La dernière colonne est le cas à 30 départs.

| | Départ suivi jusqu'à | Écart d'un départ | Direction, 30 départs | 60 départs et 60 arrivées | Nid placé, une balise |
|---|---|---|---|---|---|
| Œil seul (rappel) | 11 m | 11,5° | | | |
| Lunette courte | 65 m | 7,2° | 2,4° (4,6°) contre 2,5° (4,9°) | 2,0° (4,2°) contre 2,0° (4,1°) | 66 m contre 70 m |
| Lunette longue | 152 m | 5,0° | 2,1° (4,2°) contre 2,5° (4,7°) | 2,3° (4,4°) contre 2,2° (4,3°) | 69 m contre 68 m |
| Lunette qui suit le frelon | 148 m | 5,8° | 2,0° (3,9°) contre 2,4° (4,5°) | 2,1° (3,9°) contre 2,2° (4,2°) | 65 m contre 65 m |
| Arbres jusqu'à 10°, lunette courte | 34 m | 8,5° | 2,4° (4,8°) contre 2,4° (5,1°) | 2,2° (4,3°) contre 2,1° (4,3°) | 68 m contre 69 m |
| Arbres jusqu'à 10°, lunette longue | 36 m | 6,6° | 2,5° (4,9°) contre 2,5° (4,7°) | 2,4° (4,8°) contre 2,5° (4,4°) | 69 m contre 68 m |

- **Chaque vol est mieux mesuré, le nid n'est pas mieux placé.** L'écart d'un départ tombe de 11,5° à 5-7°, mais la
  direction gagne au plus 0,4° avec 30 départs, rien avec 120 vols, et le nid reste à 65-70 m du vrai. Deux raisons.
  Ce qui limite la direction est commun à tous les vols d'un site : le détour (3° par hypothèse), le nord (1°),
  l'index de la lunette (1°). Et ce qui limite la position d'une balise est la distance (≈ 60 m), qu'un zoom ne
  touche pas.
- **Trois balises, chacune avec sa lunette longue** (250 m d'écart, 30 départs et 30 arrivées) : 24 m (39 m) contre
  27 m (39 m) sans elles sur les mêmes vols ; avec des lunettes qui suivent le frelon, 22 m (36 m) contre 24 m
  (38 m). Deux à trois mètres pour plus de 450 €.
- **L'horizon coupe avant l'optique.** En terrain plat et dégagé, un frelon qui vole entre 4 et 12 m de haut
  (hypothèse) passe sous 2,5° de hauteur entre 57 et 240 m : la lunette de 25 mm, qui porterait à 270 m, s'arrête à
  148 m en médiane. Avec des arbres à 10° tout autour, toutes s'arrêtent vers 35 m.
- **Une lunette longue perd des vols** : son champ de 22° en laisse sortir par le côté un sur huit à un sur six ;
  ceux-là gardent le cap donné par l'œil.
- **Un zoom ne donne pas la distance.** Dans l'axe du vol, une caméra seule voit le frelon rapetisser, pas avancer.
  Tirer sa vitesse de la taille de la tache demanderait de connaître la taille vraie de l'insecte et son attitude, et
  vu de dos il ne montre pas sa longueur. Non simulé ; je n'en attends pas mieux que 15 à 20 %, quand la porte de
  vitesse donne 4 %.
- **Le zoom numérique** (lire une fenêtre du capteur sans regrouper les points) n'allonge pas la portée : c'est
  l'objectif qui la fixe (§ 3).

**Pour la direction seule, tout dépend du détour.** Remarque (6 décembre, suite) : le zoom est surtout voulu pour
améliorer la direction et suivre le frelon plus longtemps. Il le suit bien plus longtemps : 65 à 150 m au lieu de
11 m. Si la direction n'en profite presque pas dans le tableau ci-dessus, c'est à cause d'une hypothèse : le détour
de 3° commun à tous les vols d'un site y dure tout le trajet, et voir plus loin ne peut pas l'effacer. Rien ne dit
qu'il dure. Je n'ai trouvé aucune mesure, et l'article du radar harmonique ne compare pas la direction de ses pistes
à celle du nid. Si le détour est local (un obstacle, une haie près du rucher : `"detourM":30`), le frelon suivi plus
loin a repris sa route, et la direction s'améliore franchement.

Ci-dessous la direction vient de la lunette seule dès qu'elle a mesuré huit vols (`"lunetteSeule":true`), et la
lunette est calée sur l'œil par les frelons que les deux voient en même temps (`"lunetteRefDeg":0.2`, hypothèse).
Départs seuls, nid à 400 m ; à droite de « contre », l'œil seul sur les mêmes vols.

| Le détour commun de 3° | Lunette | Départ suivi jusqu'à | Direction, 30 départs | 60 départs |
|---|---|---|---|---|
| dure tout le trajet (base) | 12 mm | 138 m | 2,1° (4,1°) contre 2,6° (5,0°) | 2,0° (4,0°) contre 2,3° (4,4°) |
| s'efface en 100 m | 12 mm | 138 m | 1,7° (3,1°) contre 2,5° (4,7°) | 1,3° (3,2°) contre 2,0° (4,5°) |
| s'efface en 30 m | courte (4,74 mm) | 64 m | 1,4° (2,5°) contre 2,1° (4,2°) | 1,1° (2,2°) contre 1,8° (3,7°) |
| s'efface en 30 m | **8 mm** (43° × 33°) | 96 m | **1,2° (2,4°)** contre 2,2° (4,1°) | **1,0° (2,0°)** contre 1,9° (3,6°) |
| s'efface en 30 m | 12 mm (29° × 22°) | 138 m | 1,4° (2,7°) contre 2,1° (3,9°) | 1,1° (2,4°) contre 1,8° (3,6°) |
| s'efface en 30 m | 16 mm (22° × 17°) | 153 m | 1,6° (2,9°) contre 2,0° (4,3°) | 1,5° (3,1°) contre 1,8° (3,4°) |
| s'efface en 30 m, nord connu à 0,5° | 12 mm | 138 m | 1,2° (2,4°) contre 2,0° (3,9°) | 0,9° (2,0°) contre 1,7° (3,4°) |
| s'efface en 30 m, arbres jusqu'à 10° | 12 mm | 35 m | 2,2° (4,4°) contre 2,3° (4,2°) | 2,0° (3,9°) contre 1,8° (3,7°) |

- **Si le détour est local, la direction est presque deux fois meilleure** : 1,0 à 1,4° au lieu de 1,8 à 2,2°, soit
  7 à 10 m en travers à 400 m au lieu de 13 à 15 m, et une bande à fouiller plus étroite de 40 % (2,0 à 2,5° tenus
  8 fois sur 10, au lieu de 3,6 à 4,2°). S'il dure tout le trajet, le gain est de 0,3 à 0,5°.
- **La bonne focale est moyenne.** De 4,74 à 12 mm les résultats se tiennent à 0,2° près, ce qui est le bruit de la
  simulation ; 8 mm sur la caméra HQ (champ de 43°, suivi jusqu'à ≈ 100 m) est le meilleur compromis. À 16 mm le
  champ se resserre, un vol sur huit sort par le côté, et l'horizon coupe de toute façon vers 150 m.
- **Suivre plus loin encore** ne se fait pas d'un seul poste avec une caméra. Les équipes du radar harmonique, qui
  suivent un frelon sur 96 m en moyenne, trouvent le nid en déplaçant leur radar 3 ± 2 fois : on avance le poste
  sur la ligne (la balise se déplace en cinq minutes), ou c'est le travail du tag.
- **Il faut alors soigner le nord.** Le détour effacé, ce qui reste est le nord de l'œil (1° par hypothèse) : connu
  à 0,5°, la direction descend à 0,9° avec 60 départs.
- **Il faut du ciel** : avec des arbres à 10°, le suivi s'arrête à 35 m et le gain disparaît.
- **L'œil relais fait presque aussi bien, et donne la distance.** La porte de vitesse à 50 m est une autre façon de
  suivre plus loin : le frelon est revu au-dessus d'elle. Détour local, départs seuls : direction 1,5° (3,1°) avec
  30 départs et 1,4° (2,8°) avec 60, et le nid placé à 36 m puis 30 m au lieu de ≈ 60 m. À 100 m elle fait moins
  bien (1,8° et 1,6°) : moins de frelons passent à sa portée.

**Pourquoi pas un téléobjectif.** Question (6 décembre, suite). Mêmes conditions : détour local de 30 m, départs
seuls, nid à 400 m.

| Lunette | Champ | L'optique porte, de dos, à | Départ suivi jusqu'à | Écart d'un départ | Direction, 30 départs | 60 départs |
|---|---|---|---|---|---|---|
| 8 mm, fixe | 43° × 33° | 87 m | 96 m | 6,0° | 1,2° (2,4°) | 1,0° (2,0°) |
| 16 mm, fixe | 22° × 17° | 173 m | 153 m | 4,5° | 1,6° (2,9°) | 1,5° (3,1°) |
| 25 mm, qui suit le frelon | 14° × 11° | 270 m | 149 m | 5,3° | 1,0° (2,0°) | 0,9° (1,7°) |
| Frelons volant entre 10 et 30 m de haut : 8 mm, fixe | | | 103 m | 5,8° | 1,2° (2,2°) | 1,1° (1,9°) |
| les mêmes : 16 mm, fixe | | | 203 m | 3,8° | 1,2° (2,4°) | 1,1° (2,2°) |
| les mêmes : 25 mm, qui suit le frelon | | | 306 m | 3,0° | 0,9° (1,5°) | 0,8° (1,5°) |

- **Fixe, il fait moins bien que le 8 mm.** Son champ de 22° laisse sortir un vol sur huit, et il faut le viser à
  mieux que 10° sur la foi des dix premiers départs.
- **Il n'a d'intérêt que s'il suit le frelon**, donc sur deux axes motorisés, avec le logiciel de poursuite et la
  consommation qui vont avec : c'est la tête de la station à plateau. Il ne gagne alors que 0,1 à 0,2° sur le 8 mm
  fixe.
- **L'horizon coupe avant lui.** Une optique bonne pour 270 m suit le frelon jusqu'à 149 m, parce qu'un frelon qui
  vole entre 4 et 12 m de haut (hypothèse) passe sous l'horizon. S'il vole entre 10 et 30 m, le téléobjectif
  motorisé le suit jusqu'à 306 m, pour 0,3° de mieux.
- **Vers 1°, ce n'est plus l'optique qui limite**, mais le nord de la balise (1° par hypothèse) et le nombre de vols.
  Un vol suivi trois fois plus loin n'est mesuré que deux fois mieux (3,0° au lieu de 5,8°) : l'écart propre à chaque
  vol (6° par hypothèse) ne s'efface qu'en approchant du nid.
- **Ce que le premier essai dira** : la hauteur du frelon au moment où la lunette le perd. S'il est encore à plus de
  10° au-dessus de l'horizon, c'est l'optique qui manque et une focale plus longue se discute ; s'il est près de
  l'horizon, elle ne servirait à rien.

**Et un objectif à zoom motorisé.** Question (6 décembre, suite). C'est la bonne réponse au problème du champ : large
au départ, serré à mesure que le frelon s'éloigne et se rapproche de l'axe, sans tourelle
(`"lunetteMm":5,"lunetteZoomMm":50`). La simulation suppose un zoom parfait : il prend à chaque image la focale la
plus longue qui garde le frelon dans les sept dixièmes du champ, et ne perd qu'une image sur cinq pendant ses
mouvements. C'est une borne haute. Détour local de 30 m, départs seuls, nid à 400 m :

| Lunette | Départ suivi jusqu'à | Vols sortis par le côté | Écart d'un départ | Direction, 30 départs | 60 départs |
|---|---|---|---|---|---|
| 8 mm, fixe (rappel) | 96 m | 1 % | 6,0° | 1,2° (2,4°) | 1,0° (2,0°) |
| 25 mm sur tourelle (rappel) | 149 m | aucun | 5,3° | 1,0° (2,0°) | 0,9° (1,7°) |
| Zoom motorisé de 2,8 à 12 mm | 115 m | aucun | 5,7° | 1,1° (2,2°) | 1,0° (1,8°) |
| Zoom motorisé de 5 à 50 mm | 138 m | aucun | 5,5° | 1,1° (2,1°) | 0,9° (1,8°) |
| le même, frelons volant entre 10 et 30 m | 306 m | aucun | 4,0° | 1,0° (1,8°) | 0,9° (1,6°) |
| le même, détour qui dure tout le trajet | 136 m | aucun | 6,0° | 1,8° (3,6°), contre 2,4° (4,5°) pour l'œil seul | 1,8° (3,5°), contre 2,1° (4,2°) |

- **Il vaut le téléobjectif sur tourelle, sans la tourelle** : aucun vol perdu, suivi jusqu'à 138 m. Mais il ne
  gagne que 0,1° sur le 8 mm fixe, pour les mêmes raisons : l'horizon, puis le nord.
- **Ce que la simulation ne compte pas.** Pendant que le zoom bouge, toute l'image change d'échelle, et le suivi,
  qui repose sur un fond fixe, est aveugle : il faut zoomer par paliers. La mise au point bouge avec la focale : il
  faut une table focale-mise au point suivie en aveugle, la mise au point automatique étant trop lente (4 à 20 s
  d'après la notice d'Arducam, quand un départ dure une trentaine de secondes). L'axe optique se déplace avec le
  zoom : pour un cap à 0,2° près, il faut l'étalonner palier par palier.
- **Ce qui se vend** (relevé le 6 décembre 2026). La caméra PTZ d'Arducam pour Raspberry Pi (capteur de la caméra
  HQ, zoom et mise au point motorisés, tourelle à deux servos) zoome de 4,38 à 10,71 mm : pas plus loin que le 8 ou
  le 12 mm fixe. Ses servos sont donnés à 1° près, trop peu pour y lire un cap. 261 $ chez RobotShop. Les zooms
  motorisés de Kurokesu vont de 5,3 à 130 mm (kit à 330 € sans caméra, en précommande) ; ils sont prévus pour des
  capteurs de 1/2,7 pouce et 5 Mpx, plus petits que celui de la caméra HQ.
- **Avis** : pas dans la première version. Si l'essai montre des frelons perdus haut au-dessus de l'horizon, donc
  une optique trop courte, c'est le zoom motorisé qu'il faudra regarder, plutôt qu'une tourelle.

**Et une caméra motorisée sur tous les axes, avec son zoom.** Question (6 décembre, suite). C'est la version
complète : une tourelle à deux axes et une longue focale, qui gardent le frelon au centre de l'image jusqu'à ce
qu'il disparaisse (`"lunetteMm":50,"lunetteSuit":true,"limiteM":390`, suivi supposé parfait). Détour local de 30 m
sauf mention, départs seuls, nid à 400 m :

| Cas | Départ suivi jusqu'à | Écart d'un départ | Direction, 30 départs | 60 départs |
|---|---|---|---|---|
| 8 mm, fixe (rappel) | 96 m | 6,0° | 1,2° (2,4°) | 1,0° (2,0°) |
| 50 mm sur tourelle, frelons volant entre 4 et 12 m (base) | 150 m | 5,3° | 1,1° (2,1°) | 0,9° (1,8°) |
| la même, frelons volant entre 10 et 30 m | 390 m : jusqu'au nid | 2,1° | 0,7° (1,5°) | 0,7° (1,4°) |
| la même, et le nord connu à 0,5° | 390 m | 2,1° | 0,5° (1,0°) | 0,4° (0,8°) |
| vol bas, détour qui dure tout le trajet | 149 m | 5,8° | 1,9° (3,8°), contre 2,6° (4,6°) pour l'œil seul | 1,9° (3,6°), contre 2,3° (4,3°) |

- **Tout dépend de la hauteur de vol.** Si le frelon vole bas, l'horizon l'arrête à 150 m comme les autres, et la
  tourelle ne fait pas mieux qu'un zoom motorisé sur un support fixe. S'il vole assez haut pour rester sur fond de
  ciel, elle le suit jusqu'au voisinage du nid : direction à 0,7°, soit 5 m en travers à 400 m, et à 0,4-0,5° si
  le nord est soigné. La zone à fouiller passe de 1,4 ha à 0,3-0,5 ha, et la piste s'arrête près de l'arbre du nid.
- **Elle ne donne toujours pas la distance** : une seule caméra, pas de vitesse. La bande à fouiller reste longue
  de 120 à 250 m ; c'est la porte de vitesse qui la raccourcit.
- **C'est ce qu'on a écarté en quittant la station à plateau** : une mécanique précise (un cap lu au dixième de
  degré demande des moteurs pas à pas et des réducteurs sans jeu, pas des servos donnés à 1°), un calculateur plus
  gros pour asservir, de l'énergie, de l'étanchéité.
- **Ou l'acheter toute faite.** Un dôme PTZ de vidéosurveillance réunit tout cela dans un boîtier étanche : zoom de
  25 fois, de 4,8 à 120 mm (champ de 52° à 2,7°), rotation jusqu'à 350° par seconde, 4 Mpx. Relevé le 6 décembre
  2026 : 590 € pour un Dahua et 800 € pour un Hikvision chez LDLC (derniers prix affichés), 18 à 24 W de
  consommation chez Abus. Rien ne dit qu'il sache suivre un frelon : la vidéo sort comprimée (un point de deux à
  quatre pixels y survit-il ?), la commande passe par le réseau avec son retard, la position renvoyée n'est pas
  garantie au dixième de degré, et 20 W demandent un panneau de 30 à 50 W. C'est une expérience à part entière,
  pas un ajout à la balise.
- **Avis.** À ne décider qu'après l'essai de l'œil et d'une lunette fixe, qui dira à quelle hauteur les frelons
  partent et si le détour est local. S'ils volent bas, ou si l'horizon est bouché, une tourelle n'apporte rien de
  plus qu'un 8 mm fixe. S'ils volent haut au-dessus d'un horizon dégagé, c'est elle qui suit le plus loin, et un
  dôme d'occasion est la façon la moins chère d'essayer.

**Autre cas où elle sert : un frelon qui tarde à prendre son cap.** Tout ce qui précède suppose que le frelon prend
le cap du nid dès la sortie de sa boucle ; c'est l'inconnue principale (§ 11). S'il erre d'abord (`"erranceDeg":40` :
zigzag de 40° à la sortie de la boucle, qui retombe à 10° en 15 ou 30 m), l'œil, qui le perd à 11 m, ne voit que
l'errance :

| Le frelon erre sur | Œil seul, 30 départs | avec la lunette courte | avec la lunette longue | Œil seul, 30 départs et 30 arrivées | avec la lunette courte |
|---|---|---|---|---|---|
| 15 m | 4,6° (9,3°) | **2,8° (5,5°)** | 3,3° (6,5°) | 2,5° (5,2°) | 2,3° (4,3°) |
| 30 m | 5,2° (10,2°) | **3,0° (5,7°)** | 3,7° (9,2°) | 3,0° (5,3°) | 2,3° (4,3°) |

- L'œil seul passe de 2,5° à 4,6-5,2°, et le nid de 70 m à 82-84 m du vrai.
- **Première parade, presque gratuite : voir aussi les arrivées.** Le frelon qui arrive vole droit vers le pot
  (hypothèse, elle aussi à vérifier). Œil allumé en continu, donc deuxième panneau (≈ 12 €), la direction revient à
  2,5-3,0°.
- **Deuxième parade : la lunette courte.** 2,8-3,0° avec les départs seuls, 2,3° avec les arrivées ; le nid revient à
  69-72 m.
- **Pas la lunette longue** : un vol errant sur cinq sort de son champ, et elle fait moins bien que la courte.

**Suivre dans plusieurs directions.** Remarque (6 décembre, suite) : il y a souvent plusieurs nids, donc plusieurs
directions à suivre en même temps.

- **L'œil le fait déjà.** Il voit tout le tour d'horizon : chaque départ reçoit son cap, quelle que soit sa
  direction, et l'appli range les caps en groupes, un par nid (`directionsNids`).
- **La lunette fixe et la porte ne regardent qu'une ligne.** Il en faut une par direction, ou bien :
- **Une lunette qui pivote** (`"lunettePivot":true`) : la même lunette de 8 mm, sur un seul axe motorisé. À chaque
  départ, l'œil annonce le cap à une dizaine de degrés près ; la lunette, qui en voit 43, se tourne de ce côté et
  reprend le frelon. Ce n'est pas une tourelle de poursuite : elle ne bouge plus pendant le vol, et sa mécanique n'a
  pas à être précise, puisque son azimut est recalé à chaque vol sur l'œil par le frelon que les deux voient en même
  temps (hypothèse : à 0,2° près). ≈ 30 € de plus pour le moteur, son pilote et sa courroie, une fois la lunette
  sur son pivot (dessinée au § 14). Elle ne suit qu'un frelon à la fois ; les autres gardent le cap de l'œil.

Plusieurs nids à 400 m autour du même pot, 30 départs vers chacun (`NIDS='[0,45]'`) :

| Nids | Œil seul : tous trouvés, et eux seuls | Direction de chaque nid | Avec la lunette qui pivote | Direction de chaque nid |
|---|---|---|---|---|
| Deux, écartés de 25° | sur 16 % des sites | confondus | 92 % | 2,1° (4,4°) |
| Deux, écartés de 35° | 75 % | 4,1° (7,2°) | 100 % | 2,0° (3,7°) |
| Deux, écartés de 45° | 98 % | 2,7° (5,2°) | 100 % | 1,9° (3,7°) |
| Deux, écartés de 60° | 99 % | 2,7° (5,0°) | 100 % | 1,9° (3,7°) |
| Deux, écartés de 90° | 100 % | 2,5° (4,9°) | 100 % | 1,9° (3,7°) |
| Trois, écartés de 70° et 90° | 99 % | 2,6° (4,9°) | 100 % | 2,0° (3,7°) |
| Quatre, écartés de 80 à 100° | 99 % | 2,5° (5,0°) | 100 % | 2,1° (3,9°) |
| Deux, écartés de 60°, détour local | 100 % | 2,3° (4,5°) | 100 % | 1,2° (2,3°) |

- **L'œil seul sépare deux nids dès 45° d'écart.** À 35° il échoue une fois sur quatre, à 25° presque toujours : ses
  caps sont dispersés de 11° d'un départ à l'autre.
- **La lunette qui pivote les sépare dès 25 à 35°**, et donne chaque direction à 2° au lieu de 2,7° (1,2° au lieu de
  2,3° si le détour est local). Pour plusieurs directions, c'est la version à retenir : un seul zoom, un moteur
  simple.
- **Pour la distance**, la porte de vitesse reste sur une ligne : une par nid (≈ 90 € chacune, ou un téléphone), ou
  la même déplacée d'une séance à l'autre. À partir de deux ou trois nids, une deuxième balise devient le meilleur
  achat : elle sert toutes les directions à la fois (§ 3 : deux balises placent un nid à 37 m, trois à 25 m). Savoir
  quels caps vont ensemble d'une balise à l'autre, quand il y a plusieurs nids, reste à démêler par le chrono de
  chaque groupe : non simulé.
- **Non simulé non plus** : le moteur de la lunette et son temps de rotation (le frelon met deux à quatre secondes
  à sortir de sa boucle, ce qui laisse le temps de tourner), ni deux départs au même instant dans deux directions.

**Avis.** Pour placer le nid, la porte de vitesse reste le premier achat (≈ 90 € : 61 m → 26 m). Pour la direction,
la lunette vaut le pari là où l'horizon est dégagé : ≈ 62 € pour la courte, ≈ 108 € pour la caméra HQ et un objectif
de 8 mm. Si le pari est perdu elle ne coûte que son prix : dans les cas simulés, la courte et la moyenne ne font
jamais moins bien que l'œil à plus de 0,2° près, et elles couvrent aussi le frelon qui erre. La longue et la
motorisée sont à écarter, sauf si l'essai montre des frelons perdus haut au-dessus de l'horizon ; c'est alors un
objectif à zoom motorisé qu'il faudra regarder. Surtout, la lunette mesure elle-même ce qu'on ignore : posée avec l'œil dès l'essai de
l'étape 2 (§ 11), elle donne pour chaque départ le cap vu à 10 m et le cap vu à 60 m ou plus. S'ils diffèrent, le
détour est local (ou le frelon erre) et elle se justifie ; s'ils sont égaux, on l'enlève. S'il y a plusieurs nids,
elle se monte sur un axe et pivote vers chaque départ.

Si on la construit : un second Raspberry Pi Zero (une seule prise de caméra par carte), le logiciel de l'œil (en
2304 × 1296 pour la courte), deux fils de plus dans le longeron. À la demande, elle consomme autant que l'œil
(5,4 Wh par jour) : un panneau suffit de mars à septembre, il en faut deux en octobre et novembre. Celle de 8 mm est
dessinée au § 14, sur un pivot ; netteté à 60 m à mesurer. Prix relevés le 6 décembre 2026 : Camera Module 3 à 30,90 € et caméra
HQ à 58,50 € chez Kubii, objectif de 16 mm à 64,95 € chez Elektor (68,90 € chez Gotronic) ; objectifs CS de 8, 12,
16 ou 25 mm à 18,95 € affichés chez Kubii (prix à vérifier pour le 8 mm) ; Raspberry Pi Zero 2 W, carte microSD et
nappe comme au § 8.

### Ce qui n'apporte rien

- Un meilleur œil ou la caméra HQ : la direction ne change pas.
- Un téléobjectif, fixe ou sur tourelle, plutôt qu'une focale moyenne ; un objectif à zoom motorisé ne gagne que
  0,1° sur le 8 mm fixe. Tout zoom là où des arbres bouchent l'horizon. Aucun zoom ne change la distance.
- Un œil qui verrait aussi vers le bas (« 540° » : tout autour, plus le haut et le bas). L'œil de 200° voit déjà les
  360° du tour d'horizon et tout le ciel, jusqu'à 10° sous l'horizon. Dans la simulation, les frelons suivis sont
  entre 5° et 25° au-dessus de l'horizon, et masquer les 10° du bas ne change pas la direction (2,4°). Plus bas, ce
  n'est pas le champ qui manque mais le fond : contre le sol ou les arbres, le frelon se perd en quelques mètres. La
  seule chose utile sous l'horizon est le pot, et il a sa caméra, plus proche. Il faudrait deux capteurs dos à dos,
  donc un second ordinateur (≈ 55 €), pour rien de mesurable.
- Le tag sans la porte : il mesure des durées, pas la vitesse.
- Une deuxième balise en plus de la porte : 25 m au lieu de 26 m. La troisième compte (20 m).

## 14. La version retenue : lunette sur pivot et porte de vitesse

Décision (6 décembre, suite : « fais au mieux ») : les variantes du § 13 sont tranchées et dessinées. La balise des
§ 4 à 10 ne change pas, sauf son tube, coupé à 800 mm au lieu de 680 pour garder sous l'œil la place d'un pivot. On
y ajoute, dans cet ordre :

| Étape | Ce qu'on ajoute | Dépense | Ce que la simulation en attend (nid à 400 m, § 3 et § 13) |
|---|---|---|---|
| A | la balise, en commençant par l'œil seul (§ 11) | ≈ 210 € | direction à 2,4-3° ; nid placé à 60-80 m |
| B | **la lunette** : caméra HQ et objectif de 8 mm sur un pivot, tournée à la main | + ≈ 140 € | frelon suivi jusqu'à ≈ 96 m au lieu de 11 ; direction à 1,0-1,2° si le détour est local, 2,0-2,4° s'il dure tout le trajet |
| C | **le moteur du pivot** | + ≈ 30 € | plusieurs directions à la fois : deux nids séparés dès 25 à 35° d'écart, chacun à ≈ 2° |
| D | **la porte de vitesse** | + ≈ 90 € | distance à 12 m près au lieu de 58 ; nid placé à 26 m |

≈ 470 € en tout. Chaque étape se décide sur le résultat de la précédente (essais en fin de paragraphe) : la lunette
ne se justifie que si le cap vu à 60 m diffère du cap vu à 10 m, son moteur que s'il y a plusieurs nids.

Écartés (§ 13) : le téléobjectif, l'objectif à zoom motorisé, la tourelle sur deux axes et le dôme de
vidéosurveillance. Ils ne gagnent rien de mesurable tant que les frelons volent bas ; c'est la lunette fixe qui dira
à quelle hauteur ils partent.

**Rien de ce paragraphe n'a été construit.** Les pièces sont dessinées et contrôlées par le modèle ; les cotes des
pièces du commerce sont à mesurer avant d'imprimer, le logiciel reste à écrire.

### La lunette et son pivot

![la lunette, capot ôté](../materiel/balise/plans/vue_lunette.png)

Elle se monte sur le longeron entre le mors du panneau et l'œil, et tourne autour de lui. L'œil reste au sommet :
rien ne lui cache le ciel.

| Élément | Comment | Pourquoi ainsi |
|---|---|---|
| **Manchon** (fixe) | enfilé sur le tube, serré par deux vis de pression ; il porte les roulements, la platine du moteur et le plot de butée | rien à percer pour le tenir ; il se règle en hauteur comme les autres fourreaux |
| **Couronne** (tourne) | sur deux roulements à billes de 35 × 47 × 7, retenue par un circlips ; deux bras ; 88 dents de courroie imprimées dans la masse | le tube carré de 20 passe au milieu : il faut un alésage de 35 ; pas de poulie à acheter ni à aléser |
| **Berceau** | vissé par-dessous sur le bras sud ; la caméra HQ sur quatre plots, levée de 18° | champ de 1,5° à 34,5° au-dessus de l'horizon, large de 43° : rien de la balise n'y entre |
| **Raspberry Pi Zero 2 W** | debout sur le bras nord, relié à la caméra par une nappe de 150 mm | il tourne avec la caméra : aucune nappe ne traverse le pivot, seulement deux fils |
| **Capot** (tourne) | toit de Ø 128, jupe qui descend jusqu'à la courroie, courte visière au-dessus de l'objectif ; trois vis | abrite caméra, carte, courroie et poulie ; s'imprime retourné, sans support |
| **Chapeau** (fixe) et rebord | le chapeau, serré sur le tube sous l'œil, coiffe un rebord collé autour du trou du toit | chicane : l'eau du tube et du toit ne tombe pas dans le pivot |
| **Butée** | une dent sous la jupe du capot rencontre un plot de la platine : course de ±174° | les fils ne peuvent pas s'enrouler ; les 12° perdus, au nord, restent dans le champ de 43° |

![la lunette en coupe](../materiel/balise/plans/plan_lunette.png)

Hauteurs depuis le sol : dessous du manchon 1 690 mm (à 650 mm du bas du tube), courroie 1 706, dessus des bras
1 731, centre de la caméra 1 756, toit du capot 1 789, dessus du chapeau 1 807, soit 1 mm sous le corps de l'œil ;
objectif de l'œil 1 940.

**À la main d'abord.** Sans moteur ni courroie, une vis M4 de 50 mm à bouton traverse une encoche de la jupe et
bloque la couronne sur le manchon. On tourne le capot vers la direction que donne l'appli, à la boussole du
téléphone : 10° d'erreur ne gênent pas, puisque le champ en couvre 43 et que l'azimut exact de la lunette est recalé
par le logiciel sur les frelons que l'œil et elle voient en même temps (hypothèse du § 13 : à 0,2° près). C'est la
version de l'essai : une direction à la fois.

![le pivot et son moteur](../materiel/balise/plans/vue_pivot.png)

**Motorisée ensuite**, pour suivre plusieurs directions (§ 13) :

- **Moteur pas à pas NEMA 17 plat** (20 mm d'épaisseur, 1 A, 16 N·cm) pendu sous la platine du manchon, au nord,
  l'arbre vers le haut ; la platine lui sert de toit. Poulie de 20 dents montée moyeu en bas, courroie GT2 fermée de
  200 mm, couronne de 88 dents : 4,4 tours de moteur pour un tour de lunette, 0,41° par pas entier. L'entraxe est de
  40,0 mm ; quatre lumières laissent 3 mm de chaque côté pour tendre la courroie.
- **Pilote Pololu DRV8834** dans le boîtier, près de la caméra d'appât : prévu pour 2,5 à 10,8 V, il marche sur le
  5 V du convertisseur. Réglé à 0,5 A par phase (tension de référence de 0,25 V). Trois fils viennent de la carte
  (pas, sens, sommeil) ; les quatre fils du moteur, longs de 400 mm, descendent le long du tube et entrent par un
  troisième trou de la paroi arrière du boîtier.
- **Ce qu'il fait** : à chaque départ, l'œil annonce le cap à une dizaine de degrés près ; la carte tourne la lunette
  de ce côté, puis endort le pilote. Un quart de tour demande 220 pas entiers : moins d'une seconde à 400 pas par
  seconde (hypothèse, à vérifier sous 5 V), quand le frelon met deux à quatre secondes à sortir de sa boucle.
- **Pas de capteur de position** : à la mise sous tension, la lunette va en butée à courant réduit et compte ses pas
  depuis là. Quelques degrés de précision suffisent, pour la même raison qu'à la main.
- **Sans courant**, la lunette tient par le couple de détente du moteur, multiplié par 4,4, et par le frottement des
  joints des roulements. À vérifier au vent : la visière fait girouette.

**Câblage** (figure du § 5). Le 5 V et la masse de la lunette sont repiqués dans le tube sur ceux de l'œil et sortent
par un trou de Ø 6 percé dans la face nord, à 725 mm du bas, sous le capot ; 12 cm de fil souple en boucle suivent la
rotation. Les deux Raspberry Pi se parlent par Wi-Fi (heure du départ, cap, recalage) ; à défaut, deux fils de plus
dans la boucle pour une liaison série. Le même convertisseur allume l'œil et la lunette.

**Énergie.** À la demande, la lunette consomme autant que l'œil, 5,4 Wh par jour (§ 13) : un panneau suffit de mars à
septembre, il en faut deux en octobre et novembre. Le moteur ne compte pas : une soixantaine de mouvements d'une
seconde à ≈ 3,5 W, soit moins de 0,1 Wh par jour. En pointe, deux Raspberry Pi et le moteur demandent ≈ 1,5 A sous
5 V, soit ≈ 2,3 A aux accus (est.) : le fusible de 3 A et le courant que le convertisseur peut fournir sont à
vérifier sur table.

### La porte, sur un fer planté

![la porte de vitesse](../materiel/balise/plans/vue_porte.png)

C'est le second œil du § 13, sur un pied qui se plante en une minute :

- **Un fer à béton de 12**, long de 800 mm, enfoncé de moitié à 50 m du pot, dans la direction que la balise a
  trouvée. Pas de trépied, rien à lester.
- **Un tube carré de 20, long d'un mètre**, enfilé sur le fer. Une douille imprimée le centre en bas ; un bouchon,
  goupillé par une vis M4 à 350 mm du bas, repose sur le bout du fer et porte le tout, 60 mm au-dessus du sol.
- **L'œil** en haut du tube : les trois mêmes pièces imprimées et la même électronique que sur la balise. Objectif à
  1,16 m du sol.
- **Une batterie USB de 10 000 mAh** debout dans un berceau serré sur le tube, sanglée ; son câble entre dans le
  tube par un trou de Ø 9 et monte au Raspberry Pi. À 2,4 W (hyp.), elle tient une douzaine d'heures : une séance.
- 0,75 kg, batterie comprise.

### Pièces à imprimer

![pièces de la lunette et de la porte](../materiel/balise/plans/pieces_lunette.png)

Sept pièces pour la lunette (≈ 0,22 kg d'ASA) et trois pour la porte, en plus des trois de son œil ; dans
`materiel/balise/stl` et `step` comme les autres (la couronne dentée n'a que son STL).

| Pièce | Encombrement en place (mm) | Masse | Pose |
|---|---|---|---|
| `manchon_pivot` | 99 × 64 × 52 | 33 g | debout, platine sur le plateau |
| `couronne_lunette` | 104 × 68 × 30 | 36 g | retournée, bras sur le plateau |
| `berceau_lunette` | 30 × 57 × 56 | 22 g | semelle sur le plateau |
| `porte_pi` | 17 × 68 × 56 | 12 g | semelle sur le plateau |
| `capot_lunette` | 149 × 128 × 91 | 104 g | retourné, toit sur le plateau |
| `larmier` (le rebord du toit) | 38 × 38 × 6 | 2 g | à plat |
| `chapeau_pivot` | 56 × 56 × 16 | 12 g | retourné, jupe en l'air |
| `douille_piquet` | 24 × 24 × 43 | 8 g | collerette sur le plateau |
| `bouchon_piquet` | 17 × 17 × 50 | 10 g | debout |
| `berceau_batterie` | 54 × 76 × 60 | 47 g | debout, tablette sur le plateau |

Le `boitier` de la balise reçoit un troisième trou dans sa paroi arrière, pour le câble du moteur (à boucher tant
qu'il n'y a pas de moteur).

Contrôles faits par le modèle : aucune pièce n'en pénètre une autre, ni lunette à l'arrêt, ni sur sa course (de
−170° à +170° par pas de 20°) ; à 180° la dent du capot touche bien le plot ; aucun rayon du bord du champ, parti
d'une lentille frontale de Ø 26, ne rencontre le capot (il y en avait quatre avec une visière plus longue de 11 mm).
La balise complète pèse 2,8 kg, dont 0,27 kg qui tourne ; 0,077 m² de face, soit 44 N à 100 km/h et 68 N·m au pied
du piquet.

### Liste de commande

Prix TTC relevés le 6 décembre 2026 ; « est. » = estimation ; port non compté.

| Qté | Lunette sur son pivot, à la main | Prix | |
|---|---|---|---|
| 1 | Caméra HQ Raspberry Pi | 58,50 € | relevé chez Kubii (§ 13) |
| 1 | Objectif CS de 8 mm | 18,95 € | prix affiché chez Kubii pour la série de 8 à 25 mm : à vérifier pour le 8 mm |
| 1 | Raspberry Pi Zero 2 W | 19,80 € | comme au § 8 : en rupture le jour du relevé |
| 1 | Nappe pour Pi Zero, 22 vers 15 points, 150 mm | ≈ 4 € | est. |
| 1 | Carte microSD de 32 Go | ≈ 8 € | est. |
| 2 | Roulements 61807-2RS (ancien nom : 6807-2RS), 35 × 47 × 7 | ≈ 16 € | est. à 8 € pièce en qualité courante ; 16,95 € pièce relevé chez materiel-velo.com, en rupture |
| 1 | Circlips extérieur de 35 | ≈ 1 € | est. |
| — | Vis M2,5, M3 et M4, dix inserts M3, trois inserts M4, vis M4 de 50 à bouton | ≈ 5 € | est. |
| 0,22 kg | Filament ASA | ≈ 7 € | est. |
| | **Total** | **≈ 140 €** | dont 97 € relevés |

| Qté | Moteur du pivot | Prix | |
|---|---|---|---|
| 1 | Moteur pas à pas NEMA 17 plat, 42 × 42 × 20 mm, arbre de Ø 5 (17HS08-1004S) | ≈ 10 € | est. d'après 7,99 $ chez StepperOnline, hors port et taxes |
| 1 | Pilote Pololu DRV8834 | ≈ 11 € | est. d'après 9,95 $ chez Pololu ; 9,60 £ chez The Pi Hut |
| 1 | Courroie GT2 fermée de 200 mm, large de 6 | 2,75 € | relevé chez TinyTronics ; ≈ 1,35 € chez DigiKey |
| 1 | Poulie GT2 de 20 dents, alésage de 5 | ≈ 3 € | est. |
| — | Condensateur de 100 µF, quatre vis M3 × 8, fil | ≈ 3 € | est. |
| | **Total** | **≈ 30 €** | |

Porte de vitesse, ≈ 90 € (est.) : Raspberry Pi Zero 2 W, caméra IMX219-200, nappe, carte microSD et dôme comme au
§ 8 (≈ 64 €) ; un tube d'un mètre (≈ 6 €), une batterie USB (≈ 12 €), un fer à béton, une vis M4 de 30 et son
écrou, 0,2 kg de filament (≈ 10 €).

### Montage

Lunette, avant de monter l'œil : tout s'enfile par le haut du tube.

1. **Imprimer** les sept pièces ; poser les inserts : M4 dans le manchon (deux) et la couronne (un) ; M3 sous le
   berceau (quatre) et sur ses joues (deux), sous le porte-carte (deux) et sur sa colonne (un), dans le chapeau (un).
2. **Tube** : en plus du trou de Ø 9 (§ 10), un trou de Ø 6 dans la face arrière, à 725 mm du bas.
3. **Sur table** : un roulement dans chaque siège de la couronne ; berceau et porte-carte vissés par-dessous les bras
   (six vis M3 × 10) ; caméra HQ, son pied de trépied ôté, sur les quatre plots du dosseret (vis M2,5 × 8) ;
   Raspberry Pi sur les siens (vis M2,5 × 6) ; nappe, pliée derrière le berceau. Mise au point sur un objet à 60 m,
   bagues bloquées.
4. **Manchon** enfilé sur le tube, la patte du moteur au nord, son dessous à 650 mm du bas du tube ; deux vis de
   pression. Avec moteur : le visser sous la patte (quatre vis M3 × 8), poulie moyeu en bas, et passer la courroie
   autour du manchon avant la couronne.
5. **Couronne** équipée descendue sur le manchon ; circlips. Avec moteur : courroie sur la couronne et la poulie,
   reculer le moteur pour la tendre, serrer. Sans moteur : vis de blocage.
6. **Fils** : les deux fils sortis du tube, 12 cm de mou, soudés aux pastilles 5 V et masse du Raspberry Pi.
7. **Capot** enfilé par le haut, trois vis M3 × 8 ; rebord collé autour du trou ; chapeau descendu à 2 mm du rebord,
   serré.
8. **Œil** : étape 3 du § 10. Pour rouvrir la lunette, il faut le déposer (deux vis) : le capot ne sort que par le
   haut.

Porte de vitesse :

1. **Tube** d'un mètre : percer à Ø 4,5 de part en part à 350 mm du bas, et à Ø 9 dans une face à 635 mm du bas.
2. **Bouchon** poussé par le bas jusqu'en face des trous, vis M4 × 30 et écrou ; douille dans le bout du tube.
3. **Œil** monté en haut comme sur la balise ; son câble USB sort par le trou de Ø 9.
4. **Berceau** de la batterie serré sur le tube, tablette à 460 mm du bas ; batterie, sangle.
5. **Au rucher** : planter le fer de 400 mm, enfiler le tube, relever la distance au pot au décamètre.

### Ce qui reste à vérifier

À mesurer à la réception, avant d'imprimer (`cotes.py`) : la caméra HQ (carte de 38, trous au pas de 30, saillie de
sa monture) ; l'objectif de 8 mm (Ø 30 × 32 supposés ; le capot accepte jusqu'à Ø 36) ; le moteur (carré de 42,3,
arbre de 20) ; la poulie (hauteur de 16, denture à 8 mm du bas) ; la batterie USB (140 × 70 × 18 supposés).

Ce que le dessin ne dit pas :

- **L'ajustement des roulements** sur une portée et dans des sièges imprimés : à retoucher après une première
  impression, comme l'engrènement de la courroie sur des dents imprimées.
- **La cadence de la lunette.** La portée simulée (87 m de dos) suppose la pleine définition de la caméra HQ
  (4056 × 3040) à dix images par seconde. Ce qu'un Raspberry Pi Zero 2 W en tire n'est pas mesuré ; à défaut, il
  lira une fenêtre autour du frelon, ou l'image réduite de moitié, avec une portée réduite d'autant.
- **La pluie.** L'objectif regarde à 18° vers le haut et son champ monte à 34,5° : la visière s'arrête 3 mm devant
  lui, plus longue elle entrerait dans l'image (`rayons_arretes` dans `balise.py`). Elle abrite le corps de
  l'objectif, pas sa lentille : par vent, des gouttes l'atteindront. Les frelons ne volent pas sous la pluie, mais
  les traces restent.
- **La tenue au vent sans courant**, la buée sous le capot, la chaleur du Raspberry Pi dans un capot fermé en haut.
- **Le logiciel** : suivi dans la lunette, recalage sur l'œil, commande du moteur, dialogue entre les deux
  Raspberry Pi ; rien n'est écrit, et le moteur n'est pas dans la simulation (§ 13).
- **Les broches libres de la carte** : trois de plus pour le moteur (§ 5).

Essais, à la suite de ceux du § 11 :

| Essai | Dépense | Ce qu'on apprend | Seuil pour continuer |
|---|---|---|---|
| **L1. La lunette sur table**, cet hiver, avec l'œil (étape 1 du § 11) | ≈ 110 € (caméra HQ, objectif, Pi Zero, nappe, carte) | cadence en pleine définition ; netteté ; portée sur la bille noire de 25 mm pendue sous le drone | bille suivie à 60 m sur fond de ciel, à 5 images par seconde au moins |
| **L2. Œil et lunette près d'un pot fréquenté** (étape 2 du § 11), lunette posée sur un pied ou sur son pivot, tournée à la main | ≈ 30 € (pivot) | le cap vu à 60 m est-il celui vu à 10 m ? hauteur de vol ; part des vols qui sortent du champ | caps différents de plus de 2° en moyenne : la lunette reste ; égaux : on l'enlève |
| **L3. Le moteur**, s'il y a plusieurs nids | ≈ 30 € | temps de rotation sous 5 V ; tenue au vent ; frelons repris après rotation | deux tiers des départs repris par la lunette |
| **L4. La porte de vitesse**, une séance | ≈ 90 € (ou l'œil d'une deuxième balise) | part des passages datés ; vitesse à l'aller et au retour | distance du premier nid trouvé juste à 20 m près |

## 15. Refaire les calculs

```
cd appli
npx tsx scripts/sim_balise.ts 300 400                 # direction et position, nid à 400 m (≈ 4 min)
RAPIDE=1 HYP='{"ventBoucleM":2}' npx tsx scripts/sim_balise.ts 300 400    # sans les balises multiples, autre hypothèse
HYP='{"porteM":50}' npx tsx scripts/sim_balise.ts 300 400                 # avec une porte de vitesse à 50 m
RAPIDE=1 HYP='{"porteM":50,"porte2M":100,"demarrageS":3,"freinageM":24}' npx tsx scripts/sim_balise.ts 300 400   # deux portes, frelons lents à démarrer
RAPIDE=1 HYP='{"porteM":50,"porteType":"telephone","porteHautM":0.1}' npx tsx scripts/sim_balise.ts 300 400      # un téléphone pour porte
RAPIDE=1 HYP='{"etalonne":true}' CAS='[[60,60,6,"six frelons"]]' npx tsx scripts/sim_balise.ts 300 400         # règle étalonnée, six frelons
RAPIDE=1 HYP='{"lunetteMm":16}' CAS='[[30,0,3,"30 départs"],[60,60,6,"60 et 60"]]' npx tsx scripts/sim_balise.ts 300 400   # lunette longue (zoom)
RAPIDE=1 HYP='{"lunetteMm":4.74,"lunettePixelUm":1.4,"lunettePx":[4608,2592]}' CAS='[[30,0,3,"30 départs"]]' npx tsx scripts/sim_balise.ts 300 400   # lunette courte
RAPIDE=1 HYP='{"lunetteMm":25,"lunetteSuit":true}' CAS='[[30,0,3,"30 départs"]]' npx tsx scripts/sim_balise.ts 300 400   # lunette qui suit le frelon
RAPIDE=1 HYP='{"erranceDeg":40,"erranceM":15,"lunetteMm":4.74,"lunettePixelUm":1.4,"lunettePx":[4608,2592]}' CAS='[[30,0,3,"30 départs"],[30,30,3,"30 et 30"]]' npx tsx scripts/sim_balise.ts 300 400   # frelon qui erre sur 15 m
RAPIDE=1 HYP='{"lunetteMm":8,"detourM":30,"lunetteSeule":true,"lunetteRefDeg":0.2}' CAS='[[30,0,3,"30 départs"],[60,0,6,"60 départs"]]' npx tsx scripts/sim_balise.ts 300 400   # détour local, lunette de 8 mm
RAPIDE=1 HYP='{"porteM":50,"detourM":30}' CAS='[[30,0,3,"30 départs"],[60,0,6,"60 départs"]]' npx tsx scripts/sim_balise.ts 300 400   # détour local, œil relais à 50 m
RAPIDE=1 HYP='{"lunetteMm":25,"lunetteSuit":true,"hauteur":[10,30],"detourM":30,"lunetteSeule":true,"lunetteRefDeg":0.2}' CAS='[[30,0,3,"30 départs"]]' npx tsx scripts/sim_balise.ts 300 400   # téléobjectif motorisé, frelons qui volent haut
RAPIDE=1 HYP='{"lunetteMm":5,"lunetteZoomMm":50,"detourM":30,"lunetteSeule":true,"lunetteRefDeg":0.2}' CAS='[[30,0,3,"30 départs"],[60,0,6,"60 départs"]]' npx tsx scripts/sim_balise.ts 300 400   # objectif à zoom motorisé de 5 à 50 mm
RAPIDE=1 HYP='{"lunetteMm":50,"lunetteSuit":true,"limiteM":390,"hauteur":[10,30],"detourM":30,"lunetteSeule":true,"lunetteRefDeg":0.2}' CAS='[[30,0,3,"30 départs"]]' npx tsx scripts/sim_balise.ts 300 400   # caméra motorisée sur tous les axes, frelons qui volent haut
npx tsx scripts/calc_balise.ts                        # énergie, images, données
npx tsx scripts/sim_porte_trafic.ts                   # la porte de vitesse quand plusieurs frelons volent en même temps
NIDS='[0,45]' HYP='{"lunetteMm":8,"lunettePivot":true,"lunetteRefDeg":0.2}' npx tsx scripts/sim_balise.ts 300 400   # deux nids écartés de 45° : œil seul, puis lunette qui pivote
TRACE=1 npx tsx scripts/sim_balise.ts 300 400 > ../materiel/balise/plans/trace_oeil.json   # douze départs vus par l'œil : la figure du suivi (§ 7)

cd ../materiel/balise/cao                             # CadQuery 2.8, numba, matplotlib
python3 balise.py                                     # contrôles (collisions, course de la lunette), STL, STEP, bilan.json (≈ 2 min)
python3 plans_balise.py                               # plans et images de la balise, de la lunette et de la porte
```

## Sources

- Méthode du pot à mèche, 120 m par minute d'absence, marquage, triangulation, mise en garde sur les repères du
  paysage : bienen.ch, en collaboration avec CABI, *Nestsuche mit Dochtgläsern* —
  https://bienen.ch/wp-content/uploads/2024/08/anleitung_nestsuche_mit_dochtglaesern.pdf
- 100 m par minute, triangulation depuis deux ou trois postes : Bayerische Landesanstalt für Weinbau und Gartenbau —
  https://www.lwg.bayern.de/mam/cms06/bienen/dateien/vespa-velutina_multiplikatoren_2023.pdf
- Hivora Sense : https://hivora.eu/en/ ; guide de montage :
  https://hivora.discourse.group/t/build-guide-hivora-sense-wick-bait-station/19
- Carte ESP32-S3-SIM7670G-4G : https://docs.waveshare.com/ESP32-S3-SIM7670G-4G ;
  https://www.waveshare.com/product/iot-communication/esp32-s3-sim7670g-4g.htm ;
  https://openelab.io/a/s/products/waveshare-esp32-s3-sim7670g-4g-development-board
- Raspberry Pi Zero 2 W : https://kubii.com/en/nano-computers/3455-raspberry-pi-zero-2-w-wh.html ;
  https://www.tme.eu/fr/details/sc0721/raspberry-pi-mini-ordinateurs/raspberry-pi/raspberry-pi-zero-2-w-with-header/
- Caméra IMX219-200 : https://www.waveshare.com/imx219-160-camera.htm?sku=16974 ;
  https://uk.robotshop.com/products/waveshare-imx219-200-camera-200-fov-applicable-for-jetson-nano
- Panneau 5,5 V 6 W : https://www.waveshare.com/product/modules/solar-panel-5.5v-6w.htm
- Convertisseur : https://www.pololu.com/product/2891
- Accus : https://www.nkon.nl/en/samsung-inr18650-35e.html
- Lunette (§ 13) : Camera Module 3, https://www.kubii.com/en/cameras-sensors/3878-camera-module-v3-raspberry-pi-3272496313699.html ;
  caméra HQ, https://kubii.com/en/cameras-sensors/2950-official-hq-camera-c-to-cs-mount-5056561800127.html ;
  objectif de 16 mm, https://www.elektor.com/products/16-mm-c-mount-lens-10-mp-for-raspberry-pi-hq-camera-module et
  https://gotronic.fr/download-product-page/33799 ; objectifs CS de 8 à 25 mm,
  https://kubii.com/en/objectives-supports/2983-cs-lens-for-official-hq-camera-raspberry-pi-3272496311473.html
- Zooms motorisés (§ 13) : Arducam, https://docs.arducam.com/Raspberry-Pi-Camera/Pan-Tilt-Zoom-Camera/PTZ/ et
  https://www.robotshop.com/products/arducam-imx477-12mp-ptz-camera-w-metal-pan-tilt-base-for-raspberry-pi-jetson-b0167b12 ;
  Kurokesu, https://www.kurokesu.com/shop/L085-DEVKIT
- Dômes PTZ (§ 13) : https://www.ldlc.com/fr-be/fiche/PB00660751.html ; https://www.ldlc.com/fiche/PB00545011.html ;
  https://www.abus.com/ch_fr/Archives/IP-PTZ-4-MPx-25x ;
  https://www.uniview.com/fr/Products/PTZ_Cameras/Prime_Series/Prime_Series/IPC6424SR-X25-VF/
- Pivot de la lunette (§ 14) : moteur 17HS08-1004S,
  https://www.omc-stepperonline.com/nema-17-bipolar-1-8deg-16ncm-22-6oz-in-1a-3-7v-42x42x20mm-4-wires.html ;
  pilote DRV8834, https://www.pololu.com/product/2134 et
  https://thepihut.com/products/drv8834-low-voltage-stepper-motor-driver-carrier ; courroie GT2 fermée de 200 mm,
  https://www.tinytronics.nl/en/mechanics-and-actuators/parts/timing-belts/gt2-timing-belt-6mm-200mm-closed et
  https://www.digikey.nl/nl/products/detail/olimex-ltd/GT2-BELT200-6MM/21662478 ; roulement 61807-2RS,
  https://www.materiel-velo.com/1864046-roulement-de-moyeux-blackbearing-b5-acier-61807-2rs.html
- Radar harmonique (pistes de 96 ± 62 m, nids trouvés en 3 ± 2 positions du radar ; la direction des pistes n'y est
  pas comparée à celle du nid) : Lioy et al., 2021 — https://pmc.ncbi.nlm.nih.gov/articles/PMC8190064
- Vitesses de vol, longueur des suivis à l'œil : voir les sources de `ETUDE_STEREO.md`.
