# Balise d'appât : la station reprise de zéro, dix fois moins chère

Demande (6 décembre 2026) : un modèle efficace et moins cher, même s'il n'y a pas ou moins de caméras, quitte à
fabriquer une carte sur mesure ; reprendre de zéro.

Ce document repart de la question — que faut-il vraiment mesurer pour trouver un nid ? — au lieu de repartir de la
station à plateau tournant (`DOSSIER_STATION_RUCHER.md`, `CONCEPTION_STATION.md`, ≈ 2 000 €). Il compare les principes
possibles, chiffre le meilleur par simulation, puis le dessine pièce par pièce.

**Rien n'a été essayé sur du matériel.** Les chiffres viennent de deux programmes du dépôt (§ 13), du modèle 3D et de
prix relevés le 6 décembre 2026. Ce qui est estimé est marqué « est. ».

![vue d'ensemble](../materiel/balise/plans/vue_ensemble.png)

## Réponse courte

- **Une « balise d'appât » à ≈ 210 € de pièces**, sans moteur ni réglage : le pot à mèche de la méthode classique sur
  un piquet, une caméra au-dessus pour reconnaître les frelons marqués et chronométrer leurs absences, un œil grand
  angle tourné vers le ciel pour noter la direction de chaque départ, un panneau de 6 W qui sert de toit, la 4G.
  2,2 kg, onze pièces à imprimer, quatre fils.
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
- **L'inconnue principale** : la simulation suppose qu'un frelon qui repart prend le cap du nid dès qu'il a fini sa
  boucle, à quelques mètres du pot. C'est ce que suppose aussi la méthode à la main, mais je n'ai trouvé aucune
  mesure faite à 10 m. L'essai coûte ≈ 60 € : l'œil seul, posé près d'un pot à mèche fréquenté (§ 11).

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

Tout tient sur un **longeron**, un tube carré d'aluminium de 20 mm long de 680 mm, que deux colliers à vis serrent
sur un piquet de clôture, un poteau ou un trépied. Les pièces imprimées s'y enfilent par des fourreaux et se bloquent
par des vis de pression : rien à percer, hauteurs réglables. La balise se porte d'une main et se déplace en cinq
minutes, ce qui compte puisque la méthode consiste à observer depuis plusieurs endroits.

| Ensemble | Contenu | Pourquoi ainsi |
|---|---|---|
| **Pot** | pot à miel de 500 g à couvercle percé, mèche, dans une coupelle ; **plateau de pose** blanc de Ø 150 posé sur le couvercle | le pot de la méthode classique ; le plateau blanc donne à la caméra un fond uni, et se retire pour remplir |
| **Tête** | boîtier de 200 × 96 × 42 mm sous le panneau : carte, accus, convertisseur ; la **caméra d'appât** regarde par le fond, 285 mm au-dessus du plateau | l'électronique est à l'ombre et au sec ; à 285 mm le plateau entier est dans l'image (279 × 209 mm avec un objectif de 3,6 mm, à vérifier) |
| **Panneau** | 5,5 V, 6 W, 225 × 195 mm, verre et cadre d'aluminium, incliné à 30° face au sud | il sert de toit au pot (la pluie dilue l'appât) et d'ombre au boîtier ; l'eau tombe au-delà du plateau |
| **Œil** | Raspberry Pi Zero 2 W debout dans un corps de Ø 66, caméra IMX219 de 200° sous un dôme de Ø 50, au sommet du longeron, à 1,82 m | rien ne dépasse au-dessus de lui : il voit tout l'horizon ; le câble descend dans le tube |

Hauteurs depuis le sol : plateau de pose 1 200 mm, objectif de la caméra d'appât 1 483 mm, haut du longeron 1 720 mm,
objectif de l'œil 1 820 mm. Le pot est à 140 mm en avant du longeron.

Détails qui comptent :

- **L'objectif de l'œil dépasse de 6 mm le plan de pose du dôme**, dans une cuvette qui descend la caméra : la bague
  du dôme, biseautée, et ses vis à tête fraisée ne cachent rien de l'horizon.
- **Le nord sans boussole** : le panneau regarde le sud, à l'œil. Le logiciel recale ensuite l'azimut sur le soleil,
  qu'il voit passer chaque jour et dont la position se calcule à l'heure et au lieu (prévu à 1° près dans la
  simulation ; une boussole de téléphone fait 5°).
- **Deux consoles imprimées couchées sur le flanc** : les couches sont dans le plan des efforts, sans support.
- **Vent** : 0,063 m² de face, soit 36 N à 100 km/h et 52 N·m au pied du piquet. C'est le piquet qui tient ; rien
  à calculer de plus.
- **Masse** : 2,2 kg avec le pot plein (0,6 kg de pièces imprimées, 0,46 kg de panneau, 0,7 kg de pot).

![la tête ouverte](../materiel/balise/plans/vue_tete.png)

## 5. Électronique

![câblage](../materiel/balise/plans/cablage.png)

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
  départs vus par la balise sont plus dispersés (11° au lieu de 6 à 8°) : il faudra plus de vols, ou des nids plus
  écartés, pour les séparer. Non simulé ici.
- **Frelons sans marque** : leurs départs comptent pour la direction ; seul le chrono demande une marque
  (`ETUDE_CHRONO_SANS_MARQUE.md` pour ce qu'on peut en tirer sans elle).
- **Frelon asiatique ou européen** : c'est la caméra d'appât, en couleur et de près, qui tranche (pattes jaunes,
  thorax noir). L'œil ne voit qu'un point.
- **Vie privée** : l'œil regarde le ciel et ne garde que des pistes ; la caméra d'appât ne voit que le plateau. Aucune
  image du paysage n'est gardée ni envoyée.
- **Données** : ≈ 10 Mo par mois (événements, une trentaine de liaisons par jour, une douzaine de vignettes) : le
  forfait à 2 € ou la carte prépayée du dossier (§ 5.4) conviennent.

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
| Antenne 4G extérieure, si la couverture est faible | + ≈ 6 € (est.) |
| Trois balises | ≈ 630 € |
| Station à plateau (`COMMANDE_STATION.md`) | ≈ 2 000 € |

Par saison : la carte SIM, le sirop, la peinture de marquage. Le pot, son couvercle et la mèche viennent de la
miellerie.

## 9. Pièces à imprimer

![pièces](../materiel/balise/plans/pieces_imprimees.png)

Onze pièces, ≈ 0,6 kg d'ASA, toutes dans `materiel/balise/stl` (posées comme sur le plateau) et `step`.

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
2. **Longeron** : couper le tube à 680 mm ; percer un trou de Ø 9 dans la face avant, à 466 mm du bas (passage du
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
printemps). Si elle échoue, rien d'autre n'a été acheté.

Ce que les calculs ne disent pas :

- **Le comportement au départ.** Les guides notent qu'un frelon relâché décrit des cercles ou des huit avant de
  prendre son cap, et que les insectes suivent volontiers haies, ruisseaux et chemins. Si le cap ne se fixe qu'au-delà
  de 15 m, un œil qui porte à 11 m ne suffit pas : il faudra la caméra HQ (17 m), ou deux yeux.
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

## 13. Refaire les calculs

```
cd appli
npx tsx scripts/sim_balise.ts 300 400                 # direction et position, nid à 400 m (≈ 4 min)
RAPIDE=1 HYP='{"ventBoucleM":2}' npx tsx scripts/sim_balise.ts 300 400    # sans les balises multiples, autre hypothèse
npx tsx scripts/calc_balise.ts                        # énergie, images, données

cd ../materiel/balise/cao                             # CadQuery 2.8, numba, matplotlib
python3 balise.py                                     # contrôles, STL, STEP, bilan.json
python3 plans_balise.py                               # plans et images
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
- Vitesses de vol, longueur des suivis à l'œil : voir les sources de `ETUDE_STEREO.md`.
