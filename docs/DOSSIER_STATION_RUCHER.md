# Dossier : station de rucher autonome — solaire, plateau tournant, 4G

Demande (5 décembre 2026) : garder le panneau solaire, le plateau tournant et la 4G, et pousser l'analyse complète.
Ce dossier prolonge `ETUDE_STEREO.md` (les deux caméras, la portée, l'étalonnage) et `ETUDE_STATION_RUCHER.md` (le mât
à quatre caméras). Il chiffre tout ce qui entoure les caméras : énergie, mécanique, liaison, logiciel, pose,
entretien, budget, risques, essais.

**Rien n'a été essayé sur du matériel.** Les chiffres viennent de trois programmes du dépôt, à relancer quand une
hypothèse change (§ 13), et de prix relevés le 5 décembre 2026. Ce qui est estimé est marqué « est. ».

> **6 décembre : la station a été reprise de zéro** pour un modèle dix fois moins cher, sans plateau tournant ni
> stéréo : `BALISE_APPAT.md` (≈ 210 € ; trois balises placent le nid à 25 m à 400 m, comme la station de ce dossier).

## Réponse courte

- **C'est faisable pour environ 1 280 €** (fourchette 1 200 à 1 350 €), en trois étages : table d'essai ≈ 550 €, mât
  tournant ≈ 235 €, autonomie ≈ 495 €. Ma première estimation (800 €) était trop basse d'un tiers.
- **Solaire : panneau de 100 W et batterie LiFePO4 de 30 Ah**, et non 50 W et 20 Ah comme je l'avais écrit : avec
  50 W la station perd un quart de ses heures d'observation en novembre. La station s'arrête la nuit ; elle consomme
  alors moins de 0,4 W.
- **Plateau : un plateau lent suffit, à condition de savoir où pointer avant que le frelon parte.** Le plus simple
  est de reconnaître le frelon pendant qu'il se sert (point de peinture ou tag) : la barre a tout le repas pour se
  tourner. Un à trois nids sont alors mesurés en 2 à 5 heures quand les frelons font la navette régulièrement
  (jusqu'à 8 heures s'ils sont peu assidus), là où une barre fixe ne mesure jamais le deuxième nid. Les frelons sans
  marque sont servis entre deux repas par des tours de recherche.
- **4G : 4 à 12 Mo par mois**, donc un forfait à 2 € par mois ou une carte prépayée de 12 € pour dix ans. Alertes
  par un service de notification sans compte ni serveur ; aucune image du paysage n'est gardée ni envoyée.
- **Les vrais risques ne sont pas là** : la fréquentation de l'appât, le kit de quatre caméras sur Raspberry Pi 5, et
  mes hypothèses sur le vol du frelon. Les trois se lèvent pour ≈ 550 €, avant d'acheter le reste (§ 11).

## 1. Ce que la station doit faire

| Besoin | Critère |
|---|---|
| Tourner seule de mars à novembre, sans secteur | observer plus de 99 % des heures de vol des frelons |
| Donner la direction de chaque nid | à 2-3° près, après une vingtaine de vols suivis |
| Donner la distance | par le chrono du tag et la vitesse mesurée (`ETUDE_STEREO.md`) |
| Plusieurs nids | tous mesurés dans la journée, sans personne |
| Prévenir | premier frelon, nid mesuré, panne : sur le téléphone en moins d'un quart d'heure |
| Peu d'entretien | un passage de dix minutes tous les un à deux jours (l'appât commande) |
| Discrétion | rien du paysage ni des passants n'est gardé ou envoyé |

## 2. Vue d'ensemble

```
   N
   ↑                    ruches  ▓ ▓ ▓ ▓
                                  ·
                                  ·   20 à 40 m, hors des lignes de vol des abeilles
                                  ·
                               [ mât ]     tête tournante : barre, caméras, appât,
                                  │        Raspberry, modem, récepteur de tags, moteur
                                  │
                                  │   5 à 10 m, deux fils de 2,5 mm²
                                  │
                         [ panneau de 100 W ]   face au sud, bas (bord haut à 0,5 m) ;
                         [ batterie, régulateur ]   coffret à l'ombre du panneau
```

```
           [ appât ] ◄─ caméra d'appât (couleur)            1,1 m
               │
      ┌────────┴────────┐   boîtier blanc sous une plaque d'ombre : Raspberry Pi 5,
      │   électronique  │   modem 4G et GNSS, récepteur de tags, convertisseur 5 V,
      └────────┬────────┘   pilote du moteur
     [T]──[G]──┼──[G]──[T]  barre de 1 m, quatre caméras synchronisées          0,4 m
               │
           [ moteur ]       dans la tête, axe vers le bas
      ═════════╪═════════   roulement à plateau : tout ce qui est au-dessus tourne
          [ moignon ]       fixe ; boucle de câble (2 fils), butées à ± 190°
            /  |  \         trépied et piquets
```

Trois ensembles :

| Ensemble | Contenu | Pourquoi là |
|---|---|---|
| **Tête tournante** (≈ 3 kg) | barre et caméras, caméra d'appât, appât, Raspberry Pi 5, modem, récepteur de tags, moteur et son pilote, convertisseur 12 V → 5 V | les nappes des caméras ne supportent pas de tourner ; tout ce qui leur est relié tourne donc avec elles |
| **Pied fixe** | trépied, moignon d'axe, roulement, butées, capteur d'index | — |
| **Coin énergie**, à 5-10 m | panneau sur châssis ancré, batterie, régulateur, fusibles | le panneau ne doit ni masquer la barre ni être ombré par le mât ; la batterie est à l'ombre du panneau |

Seuls **deux fils** (le 12 V) passent de la partie fixe à la partie tournante. Une boucle de câble souple et des
butées à ± 190° suffisent : pas de collecteur tournant, pas de signal fragile dans l'axe.

> **Depuis, la station a été dessinée pièce par pièce** : `CONCEPTION_STATION.md` (plans, fichiers de fabrication,
> câblage) et `COMMANDE_STATION.md` (liste d'achat). Trois chiffres de ce dossier en sortent corrigés : la tête pèse
> 10 kg et non 3, le câble passe dans l'axe au lieu de faire une boucle, et le budget complet est d'environ 2 000 €.

### Résolution et qualité d'image

`npx tsx scripts/calc_station.ts`, § 9. Un frelon de 28 mm vu par les caméras de la barre (1280 × 800 points) :

| Distance | Grand champ, 2,8 mm | Longue focale, 12 mm |
|---|---|---|
| 5 m | 5 points de long | 22 points |
| 10 m | 2,6 points | 11 points |
| 20 m | 1,3 point | 5,6 points |
| 50 m | moins d'un point | 2,2 points |
| 100 m | — | 1,1 point |

- **C'est assez pour ce qu'on leur demande** : repérer un point sombre sur le ciel et le placer en 3D. Repérage
  jusqu'à 16-27 m en grand champ et 69-118 m en longue focale (modèle de contraste de `ETUDE_STEREO.md`, § 5) ;
  profondeur à 9 cm près à 10 m en grand champ, à 29 cm à 50 m et 1,2 m à 100 m en longue focale.
- **Ce n'est pas assez pour reconnaître l'insecte** au-delà de quelques mètres : un point ou deux n'ont pas de forme.
  Le tri se fait par la taille réelle (la stéréo donne la distance), par la trajectoire (elle part de l'appât ou y
  arrive, à 4-7 m/s) et par la caméra d'appât.
- **La caméra d'appât a de la marge** : à 30 cm, 12 points par millimètre ; un point de peinture de 3 mm couvre
  35 points, le frelon 330.
- **Plus de points n'apporterait presque rien** : la direction du nid est limitée par la dispersion des vols (6° d'un
  vol à l'autre), pas par l'image ; passer de 12 à 16 mm ne fait gagner que 0,3° dans la simulation. Et des points de
  3 µm derrière un objectif M12 ouvert à F2 sont déjà près de ce que l'optique sépare.
- **Ce qui compte plus que le nombre de points** : l'obturateur global et la prise au même instant (un frelon avance
  de 11 cm entre deux images) ; un capteur noir et blanc (pas de filtre de couleur, donc plus de lumière) ; une pose
  courte (1 ms au plus pour un point de filé à 20 m en longue focale).
- **Trois points de qualité à vérifier sur table** : la netteté réelle des objectifs M12 à 15 € ; l'absence de filtre
  infrarouge sur les objectifs d'origine (au-dessus de l'herbe, l'infrarouge peut éclaircir le dessous du frelon et
  réduire le contraste : essayer avec et sans filtre) ; la tenue de la mise au point au chaud (porte-objectifs en
  métal de préférence).

### Ce qui améliorerait encore l'image

`calc_station.ts`, § 10. Aucune technologie ne règle tout. Trois leviers réels, du moins cher au plus cher :

| Levier | Ce qu'il apporte | Limite | Coût |
|---|---|---|---|
| **Accumulation des images** le long de la trajectoire prévue (logiciel) | portée × 1,4 à 2 avec les mêmes caméras (4 à 16 images) | il faut bien prédire le vol ; à écrire | rien |
| **Poursuite au téléobjectif** : la barre suit le frelon (un axe de site en plus du plateau) et les longues focales s'allongent | repérage jusqu'à 144-246 m avec des 25 mm sur les caméras du kit ; 176-299 m avec 35 mm et 251-427 m avec 50 mm sur caméra Global Shutter | simulée dans `ETUDE_POURSUITE.md` : le suivi double (88 → 171 m) mais la position du nid n'y gagne presque rien (22 → 20-21 m à 400 m), car l'horizon coupe vers 175 m et l'erreur qui reste vient de la distance et des détours du frelon. **À ne pas construire maintenant** | ≈ 100 à 150 € (est.) |
| **Marque rétro-réfléchissante et éclair infrarouge** à côté de chaque objectif | seul le frelon marqué brille : plus de confusion avec une mouche ou un oiseau, et suivi possible devant des arbres | courte portée : 10-23 m en grand champ, 20-54 m en longue focale selon la marque ; elle doit être visible d'en dessous | ≈ 50 € (est.) |

- **La marque rétro-réfléchissante est une technique publiée.** Avec une caméra à obturateur global, des flashs et une
  bande de tissu réfléchissant de 8 × 4 mm (5 mg) collée sur des bourdons, Smith et al. (2021) détectent la marque
  jusqu'à 35 m en plein jour ; mon calcul donne 36 m pour la même bande. Le suivi « Fast Lock-On » (Vo-Doan et al.,
  2024) garde un capteur braqué sur une pastille de 3 mm éclairée en infrarouge, et l'a embarqué sous un drone pour
  suivre une abeille : c'est du matériel de laboratoire. Les caméras du kit s'y prêtent (capteur sensible au proche
  infrarouge, commande d'éclair intégrée, objectifs d'origine sans filtre infrarouge).
- **Pour le nid lui-même**, une caméra thermique le voit dans certains cas à 30 m, surtout avant le lever du soleil
  et sans feuillage devant (Lioy et al., 2021) : utile pour les derniers mètres, pas pour la station.
- **Sans intérêt ici** : la caméra à événements (elle ne voit pas mieux un point pâle plus petit qu'un point
  d'image), le radar et le lidar (prix, portée ou sécurité), et davantage de points sur le capteur (§ précédent).
- **Conséquence pour la construction** : prévoir dès le dessin de la tête la place d'un axe de site et d'un éclairage
  à côté de chaque objectif ; rien à changer dans la commande.

## 3. Énergie

### 3.1 Ce que consomme la station

`npx tsx scripts/calc_station.ts` (hypothèses, à mesurer au wattmètre) :

| Poste | Puissance |
|---|---|
| Raspberry Pi 5 en traitement | 6 W |
| 4 caméras et carte de synchronisation | 1,5 W |
| Caméra d'appât (et caméra de veille en option) | 0,6 W |
| Modem 4G (150 mA en moyenne) | 0,75 W |
| Récepteur de tags, capteurs | 0,15 W |
| Pertes du convertisseur (rendement 90 %) | 1,0 W |
| Plateau : 400 pointages de 2 s par jour | 0,2 W en moyenne |
| **En marche** | **≈ 10 W** (la simulation prend 11 W) |
| **À l'arrêt** : régulateur, convertisseur à vide, horloge | **≈ 0,4 W** |

Soit ≈ 137 Wh par jour en été pour 13 heures de marche (147 Wh avec les 11 W de la simulation), et 72 Wh en mars et
en novembre.

**L'arrêt de nuit fait tout.** Un Raspberry Pi 5 « éteint » consomme encore 1 à 2 W avec ses réglages d'origine ;
avec `POWER_OFF_ON_HALT=1` il tombe vers 0,01 W, et son horloge interne le rallume à l'heure écrite dans
`/sys/class/rtc/rtc0/wakealarm`. À vérifier sur table : ce réglage coupe le 3,3 V, ce que certaines cartes
d'extension supportent mal, et un utilisateur au moins rapporte qu'il n'a pas eu d'effet chez lui.

### 3.2 Ce que donne le soleil

Production d'un panneau, d'après PVGIS (Lyon, plein sud, 30°, 14 % de pertes), relevée de 5 % pour un site de moyenne
montagne mieux ensoleillé, puis réduite de 10 % (régulateur, câbles, salissure) et des matins de gel où la batterie
refuse la charge. **À refaire dans PVGIS avec les coordonnées du rucher.**

| | mars | avr. | mai | juin | juil. | août | sept. | oct. | nov. |
|---|---|---|---|---|---|---|---|---|---|
| Heures de vol par jour (hyp.) | 6 | 8 | 11 | 13 | 13 | 13 | 11 | 8 | 6 |
| Consommation (Wh par jour) | 72 | 94 | 126 | 147 | 147 | 147 | 126 | 94 | 72 |
| Production de 100 W (Wh par jour) | 281 | 399 | 447 | 480 | 483 | 429 | 352 | 211 | 118 |
| Production ÷ consommation | 3,9 | 4,2 | 3,5 | 3,3 | 3,3 | 2,9 | 2,8 | 2,2 | 1,6 |

L'été est large. **C'est novembre qui dimensionne** : avec 50 W le rapport tombe à 0,8, la station ne peut pas tenir.

### 3.3 Simulation d'une saison

`npx tsx scripts/sim_station_energie.ts 300` : 300 saisons de mars à novembre, heure par heure. Les jours gris
s'enchaînent (un jour couvert en appelle un autre, et ne donne que 10 % d'un jour clair). Part des heures de vol
réellement observées :

| Panneau, batterie | Saison | Octobre | Novembre | Batterie au plus bas (1 saison sur 10) |
|---|---|---|---|---|
| 50 W, 20 Ah (ma première estimation) | 97,2 % | 93,9 % | 77,7 % | 14 % : elle touche le plancher |
| 80 W, 30 Ah | 99,9 % | 99,9 % | 99,2 % | 15 % |
| 100 W, 20 Ah | 100 % | 100 % | 99,7 % | 17 % |
| **100 W, 30 Ah** | **100 %** | **100 %** | **99,9 %** | **39 %** |
| 100 W, 50 Ah | 100 % | 100 % | 100 % | 67 % |
| 150 W, 30 Ah | 100 % | 100 % | 100 % | 82 % |

Cas défavorable (`HYP='{"pleinW":14,"vol":[0,0,8,10,13,15,15,14,12.5,10,8,0]}'` : 14 W au lieu de 11, et des journées
de vol plus longues) :

| Panneau, batterie | Saison | Octobre | Novembre |
|---|---|---|---|
| 50 W, 20 Ah | 86,6 % | 68,6 % | 44,6 % |
| 80 W, 30 Ah | 97,6 % | 95,3 % | 79,4 % |
| **100 W, 30 Ah** | 99,1 % | 98,6 % | 90,5 % |
| 150 W, 30 Ah | 99,9 % | 100 % | 99,3 % |

### 3.4 Choix

- **Panneau de 100 W** (≈ 1,19 × 0,54 m, 7,5 kg). 80 W passerait dans le cas normal, pas dans le cas défavorable,
  pour un écart de prix faible.
- **Batterie LiFePO4 12,8 V 30 Ah** (384 Wh) : avec 20 Ah la batterie descend à 17 %, avec 30 Ah elle reste au-dessus
  de 39 %. Cette marge couvre le vieillissement et une semaine grise de novembre.
- **150 W** si la consommation mesurée sur table dépasse 12 W, ou si l'emplacement est ombragé une partie du jour.
- **Batterie avec coupure de charge au froid** : une LiFePO4 ne doit pas être chargée sous 0 °C. Les matins de gel de
  mars et de novembre sont comptés dans la simulation.
- **Régulateur MPPT Victron SmartSolar 75/10** : il diffuse tension, courant et production en Bluetooth (« lecture
  instantanée », chiffrée). Le Raspberry devrait pouvoir les lire sans fil supplémentaire (à vérifier) ; sinon un
  capteur de tension et de courant à 3 € sur l'arrivée 12 V de la tête.
- **Inclinaison de 40-45°** plutôt que 30° : elle favorise octobre et novembre, où la marge est la plus faible (à
  chiffrer dans PVGIS).

### 3.5 Règle de marche selon la batterie

| Batterie | Marche |
|---|---|
| plus de 50 % | tout le créneau de vol |
| 25 à 50 % | les heures du milieu de journée (60 % du créneau) |
| moins de 25 % | arrêt propre ; réveil de cinq minutes à midi pour donner des nouvelles ; reprise à 35 % |

Avec 100 W et 30 Ah cette règle ne coûte presque rien (99,5 % des heures de novembre au lieu de 99,9 %) et la
batterie ne descend plus sous 45 %. Elle sert surtout de filet : dans le cas défavorable elle évite la coupure
brutale (un à quatre jours d'arrêt propre par saison). Un arrêt propre protège aussi la carte mémoire.

### 3.6 Câblage

- Deux fils de 2,5 mm² entre le coffret et le mât : 0,13 V de chute à 0,9 A sur 10 m, 0,42 V à 3 A.
- Un fusible au plus près de la batterie sur chaque départ ; coffret à l'ombre du panneau.
- Conversion 12 V → 5,1 V 5 A dans la tête. Le Raspberry Pi 5 attend une alimentation qui s'annonce en USB-C ;
  alimenté autrement, il faut lui dire que 5 A sont disponibles pour qu'il ne bride pas ses ports USB (réglage à
  valider sur table).
- En hiver : tête démontée, batterie rangée au sec à mi-charge.
- Si un autre appareil du rucher a déjà sa liaison et sa batterie (une balance connectée par exemple), garder les
  deux alimentations séparées : la station dort l'hiver, l'autre non. Le forfait et le service de notification
  peuvent être les mêmes.

## 4. Plateau tournant

### 4.1 À quoi il sert

- **Plusieurs nids** : une barre fixe ne voit au long que les vols qui passent dans les 18° de ses longues focales.
- **Pointage sans personne** : personne n'est là pour tourner la barre vers le couloir de vol.
- **Meilleure direction** : la barre reste centrée sur le couloir (2,2 à 2,5° d'erreur médiane, contre 2,6 à 3,7°
  avec une barre fixe pointée à la main à 10° près).

### 4.2 Savoir où pointer : quatre politiques simulées

`npx tsx scripts/sim_station_plateau.ts 300` : journées de 10 heures, 1 à 3 nids à 400 m dans des directions
quelconques, 1 à 6 frelons par nid qui font la navette. Un vol est suivi « au long » s'il passe dans les ± 9° des
longues focales, « au court » dans les ± 34° du grand champ. Un nid est **mesuré** quand il a 20 vols suivis au long.

| Politique | Principe | Matériel en plus |
|---|---|---|
| **Barre fixe** | pointée à la main vers le premier nid, à ± 10° | aucun (pas de plateau) |
| **Tours et stations** | un tour en six secteurs pour trouver les couloirs, puis 20 minutes sur chacun, à tour de rôle ; un nouveau tour toutes les deux heures | plateau |
| **Frelons marqués** (pré-pointage) | la caméra d'appât lit le point de peinture du frelon qui se sert, ou le récepteur reconnaît son tag ; la barre se tourne pendant le repas vers le couloir de ce frelon. S'il n'en a pas encore : vers le couloir d'un autre frelon, puis vers un secteur pas encore essayé pour lui | plateau |
| **À la volée** | une caméra de veille au sommet du mât voit partir chaque frelon ; le plateau s'y tourne en une seconde | plateau rapide et caméra de veille |

Part des journées où **tous** les nids sont mesurés, et heure médiane à laquelle c'est fait :

| Navette soutenue (≈ 8 visites par heure et par frelon) | Frelons marqués | À la volée | Tours et stations | Barre fixe |
|---|---|---|---|---|
| 1 nid, 1 frelon | 100 % en 2,1 h | 100 % en 1,6 h | 100 % en 2,7 h | 86 % en 2,1 h |
| 1 nid, 3 frelons | 100 % en 0,9 h | 100 % en 0,6 h | 100 % en 1,2 h | 93 % en 0,8 h |
| 2 nids, 1 frelon chacun | 100 % en 3,5 h | 100 % en 2,8 h | 91 % en 5,4 h | jamais |
| 2 nids, 3 frelons chacun | 100 % en 1,4 h | 100 % en 1,0 h | 100 % en 1,9 h | jamais |
| 3 nids, 1 frelon chacun | 100 % en 4,5 h | 100 % en 3,6 h | 81 % en 7,2 h | jamais |
| 3 nids, 3 frelons chacun | 100 % en 1,7 h | 100 % en 1,4 h | 100 % en 2,6 h | jamais |

| Frelons peu assidus (≈ 4 visites par heure) | Frelons marqués | À la volée | Tours et stations | Barre fixe |
|---|---|---|---|---|
| 1 nid, 1 frelon | 100 % en 4,4 h | 100 % en 3,4 h | 85 % en 6,6 h | 74 % en 4,2 h |
| 1 nid, 3 frelons | 100 % en 1,7 h | 100 % en 1,1 h | 100 % en 2,0 h | 91 % en 1,5 h |
| 2 nids, 1 frelon chacun | 98 % en 7,1 h | 100 % en 5,7 h | 10 % | jamais |
| 2 nids, 3 frelons chacun | 100 % en 2,8 h | 100 % en 1,8 h | 94 % en 4,4 h | jamais |
| 3 nids, 1 frelon chacun | 90 % en 8,2 h | 99 % en 6,8 h | jamais | jamais |
| 3 nids, 3 frelons chacun | 100 % en 3,3 h | 100 % en 2,3 h | 91 % en 5,4 h | jamais |

Ce que j'en retiens :

1. **Sans plateau, pas de deuxième nid.** Et même pour un seul nid la barre fixe échoue une fois sur sept à une fois
   sur quatre, quand elle a été mal pointée au départ.
2. **Le plateau seul (tours et stations) suffit dès qu'il y a trois frelons par nid.** Avec un seul frelon par nid il
   perd son temps à regarder ailleurs ; une journée ne lui suffit plus. Une station qui reste plusieurs jours finit
   quand même le travail, puisque les vols s'additionnent d'un jour à l'autre.
3. **Savoir où pointer avant le départ change tout** : les cas difficiles passent de « jamais » à 90-100 %.
4. **La marque de peinture fait presque aussi bien que la caméra de veille**, sans matériel. La caméra de veille
   gagne un quart à un tiers du temps, à condition d'accrocher trois départs sur quatre (c'est une hypothèse) ; si
   elle n'en accroche que 40 % (`HYP='{"accrochage":0.4}'`), elle ne fait pas mieux que les marques, et moins bien
   dans le cas le plus dur (46 % contre 90 %).
5. **Nids à 800 m** (`HYP='{"distM":800}'`) : les délais s'allongent de 10 à 40 % (les navettes sont plus longues) ;
   « tours et stations » souffre le plus (68 % et 46 % pour deux et trois nids à un frelon).

Quand **la moitié seulement des frelons sont marqués** (`HYP='{"marques":0.5}'`), la barre sert les frelons sans
marque entre deux repas : un secteur de recherche de 5 minutes, puis 20 minutes sur un de leurs couloirs.

| Moitié des frelons marqués | Marques et tours combinés | Tours et stations seuls |
|---|---|---|
| 1 nid, 1 frelon, navette soutenue | 100 % en 3,6 h | 100 % en 2,7 h |
| 2 nids, 1 frelon chacun, navette soutenue | 100 % en 4,7 h | 91 % en 5,4 h |
| 3 nids, 1 frelon chacun, navette soutenue | 99 % en 6,0 h | 81 % en 7,2 h |
| 2 nids, 1 frelon chacun, peu assidus | 64 % en 8,4 h | 10 % |
| 3 nids, 3 frelons chacun, peu assidus | 100 % en 4,4 h | 91 % en 5,4 h |

Avec un seul nid et un seul frelon, la combinaison est plus lente que « tours et stations » seul : une fois sur deux
ce frelon n'est pas marqué, et la règle de repos simulée ici est plus fruste que la vraie politique de tours. La
station réelle reprendra « tours et stations » tel quel entre deux repas.

Marquer les frelons présents à chaque passage (un point de peinture, comme dans la méthode à la main) est donc le
réglage le plus rentable de la station. Un frelon tagué est reconnu par radio, sans peinture.

### 4.3 Conséquence pour la mécanique

Avec le pré-pointage, le plateau a tout le repas pour tourner (40 à 90 secondes) : **un plateau lent et simple
suffit**. Le pointage à la volée demande un demi-tour en une seconde environ ; le motoréducteur retenu y serait à sa
limite (plus de 1 000 tr/min au moteur). Je dimensionne donc pour le lent ; la caméra de veille reste une évolution
possible, avec un réducteur plus court.

| | Plateau lent (retenu) | Plateau rapide (à la volée) |
|---|---|---|
| Vitesse, accélération en sortie | 60 °/s, 60 °/s² | 240 °/s, 600 °/s² |
| 90°, 180°, 350° | 2,5 s, 4,0 s, 6,8 s | 0,8 s, 1,1 s, 1,9 s |
| Couple en sortie | 0,11 N·m | 1,07 N·m |
| Régime du moteur (réduction 26,85) | 270 tr/min | 1 070 tr/min |

### 4.4 Mécanique retenue

- **Tête** : 2,9 kg, inertie 0,10 kg·m² autour de l'axe (la barre et ses caméras en font les neuf dixièmes).
  *Conception détaillée : 10,2 kg et 0,21 kg·m², avec le portique, les plateaux et les boîtiers garnis ; 0,22 N·m
  suffisent encore pour accélérer à 60 °/s². Une courroie (rapport 4) s'ajoute au réducteur : 107,4:1 en tout, et le
  moteur n'est plus dans l'axe. La tête ne repose plus sur un roulement à plateau mais sur un tube d'acier fixe et
  deux roulements à billes. Il n'a pas d'arbre arrière : pas de codeur. Voir `CONCEPTION_STATION.md`, § 3.*
- **Moteur pas à pas à réducteur planétaire 26,85:1**, dans la tête, axe vers le bas, accouplé à un moignon fixe du
  pied. La tête repose sur un roulement à plateau ; le moteur ne porte rien.
- **Tenue moteur coupé** : ≈ 0,5 N·m (couple de cran × réduction). Un vent de 60 km/h sur une tête mal équilibrée
  (0,01 m² à 0,3 m de l'axe) donne 0,6 N·m. Donc : tête symétrique au vent, et un courant de maintien réduit pendant
  un suivi (≈ 1 W), coupé le reste du temps.
- **Butées à ± 190°** et capteur d'index au milieu : tout azimut est atteignable, la boucle de câble ne s'enroule pas.
- **Usure** : 400 pointages par jour, ≈ 110 000 par saison. Rien pour un réducteur et un roulement.
- **Pièces à usiner ou à imprimer** : bride du moteur, moignon, support du roulement, supports de caméras.

**Connaître l'azimut de la barre** (c'est lui qui devient la direction du nid) :

1. Comptage des pas depuis l'index : 0,004° par micropas, mais le jeu du réducteur est de l'ordre du degré.
2. Approche de la cible toujours par le même côté : le jeu se retrouve toujours du même côté.
3. **Recalage sur le paysage à chaque arrêt** : les caméras reconnaissent la ligne d'horizon et les repères fixes
   appris à la pose. Un point d'image vaut 0,06° en grand champ et 0,014° en longue focale : c'est la mesure fine.
4. Un codeur sur l'arbre arrière du moteur détecte les pas perdus (gel, câble accroché) : arrêt et alerte.

**Aplomb** : un axe penché de 1° fausse le cap de 0,27° au plus pour un frelon vu à 15° au-dessus de l'horizon ; de
0,05° avec un axe réglé à 0,2° au niveau à bulle. L'étalonnage (§ 8) mesure ce qui reste.

### 4.5 Caméra de veille (option, à valider avant d'y croire)

Un très grand angle au sommet du mât, tourné vers le ciel, qui voit partir chaque frelon. D'après le même calcul de
contraste que pour la barre, un capteur de 5 millions de points derrière un objectif de 1 mm repère un frelon jusqu'à
12 m de dos et 21 m de profil ; une caméra du kit (OV9281) avec un objectif de 0,9 mm, 5 à 9 m seulement. Un très
grand angle fera moins bien que ce calcul (bords sombres, déformation). Inconnue principale : à quelle distance le
frelon a fini ses boucles de départ et pris son cap. Je propose de construire sans elle, et de la poser en
observatrice (elle enregistre, elle ne commande rien) pour mesurer son taux d'accrochage réel.

## 5. Liaison 4G

### 5.1 Ce qui passe par la 4G

| Sens | Quoi | Quand |
|---|---|---|
| Station → téléphone | alertes : premier frelon, espèce, nid mesuré, appât vide, batterie, panne, déplacement de la station | tout de suite |
| Station → téléphone | battement : batterie, visites, vols suivis, état des nids | tous les quarts d'heure |
| Station → appli | résultats : un relèvement et un anneau de distance par nid, avec leur précision | à chaque mise à jour |
| Téléphone → station | ordres : étalonner, recommencer un tour, ouvrir l'accès de dépannage, s'arrêter | lus à chaque battement |

Jamais par la 4G : les images des caméras de la barre, et les mises à jour du système.

### 5.2 Matériel

Carte Waveshare SIM7600G-H 4G HAT (B) : 4G, repli 3G et 2G, GNSS, antennes fournies ; 75,99 $ chez le fabricant,
≈ 78 € en France. Le GNSS donne l'heure exacte, la position du mât pour la carte, et la position de la station si
elle est déplacée.

### 5.3 Volume de données

| Façon de faire | Par jour | Par mois | Par saison (9 mois) |
|---|---|---|---|
| Un appel chiffré neuf à chaque battement (6 ko) | 412 ko | 12,4 Mo | 111 Mo |
| Connexion gardée ouverte (0,6 ko par battement) | 131 ko | 3,9 Mo | 35 Mo |

Avec 52 battements, 4 alertes à vignette de 20 ko et un résumé du soir de 20 ko par jour (hypothèses, à mesurer sur
une semaine). Un plafond de 40 Mo par mois est programmé dans la station : au-delà, elle n'envoie plus que les alertes.

### 5.4 Carte SIM

| | Forfait Free à 2 € | Carte 1NCE |
|---|---|---|
| Prix | 2 € par mois (0 € pour un abonné Freebox), sans engagement | 12 € une fois, pour 10 ans |
| Données | 50 Mo par mois, puis 0,05 € par Mo | 500 Mo en tout, à 1 Mbit/s au plus ; recharge de 500 Mo pour 10 € |
| SMS | illimités, vers et depuis un téléphone | 250 en tout, seulement entre la carte et la plateforme du fournisseur |
| Pour la station | 4 à 12 Mo par mois : large. Ordres possibles par SMS depuis le téléphone | 35 à 111 Mo par saison : 4 à 14 saisons. Pas de SMS depuis le téléphone |
| À vérifier | couverture de l'opérateur au rucher | couverture des réseaux partenaires au rucher ; compte client à ouvrir |

Les deux conviennent. Le forfait à 2 € est le plus simple (un vrai numéro, des SMS) ; la carte 1NCE est la moins
chère sur plusieurs années. Le choix dépend d'abord de l'opérateur qui passe au rucher.

### 5.5 Alertes et résultats : ntfy

ntfy est un service de notification par simple requête HTTP : la station publie sur un « sujet », le téléphone y est
abonné. Pas d'inscription : le nom du sujet tient lieu de mot de passe. Il sera donc long, tiré au hasard, et **rangé
hors du dépôt**, comme les clés. L'application ntfy du téléphone affiche les alertes ; plus tard l'appli du kit lira
le même sujet pour mettre la carte à jour. Si le service public ne convenait plus, le même logiciel s'héberge soi-même.

### 5.6 Dépannage à distance

Les réseaux mobiles ne laissent pas entrer de connexion : la station ne peut qu'appeler. Pour ouvrir une session à
distance, un réseau privé de type Tailscale est démarré **seulement sur ordre**, pour 30 minutes, puis coupé (laissé
allumé, il consommerait le forfait). Ouvrir un compte chez un tel service passe par une identité existante, donc une
adresse e-mail : c'est une décision du propriétaire (règle du dépôt), pas un réglage par défaut. Sans ce service, le
dépannage se fait sur place en Wi-Fi, comme pour l'écran de la voiture.

### 5.7 Sécurité

- Aucun port ouvert ; la station appelle, elle n'écoute pas.
- Secrets hors du dépôt, dans un fichier local de la station : sujet ntfy, clé du réseau privé, numéro autorisé à
  envoyer des ordres par SMS. Les ordres par SMS restent anodins (état, réveil, ouverture de l'accès).
- Rien de personnel sur la carte mémoire. Station volée : changer le sujet, révoquer la clé.
- Mises à jour du logiciel en Wi-Fi seulement, à la main.
- Sans réseau, la station continue ; les messages attendent dans une file et partent au retour du réseau.

## 6. Logiciel de la station

| Service | Rôle |
|---|---|
| Capture | image de 5120 × 800 points des quatre caméras, 45 fois par seconde |
| Détection | ce qui bouge sur fond de ciel ; taille réelle par la stéréo (trie mouches, abeilles, oiseaux) |
| Suivi 3D | **les fonctions de `appli/src/calc/stereo.ts`, exécutées telles quelles par Node** : un seul fichier pour l'appli, les simulations et la station |
| Plateau | choix de la cible (§ 4.2), moteur, index, recalage sur le paysage |
| Appât | caméra couleur : espèce, points de peinture, visites, état de l'appât |
| Tags | le Raspberry parle au récepteur E73 comme le fait l'appli (`appli/src/proto/portatif.ts` fait référence ; rien ne change dans le protocole) |
| Distance sans marque (complément) | `appli/src/calc/chronoSansMarque.ts` sur les départs et retours d'un couloir, recalculé toutes les demi-heures |
| Relèvement radio (complément) | `appli/src/calc/lobe.ts` sur le niveau de chaque trame et l'azimut de la tête, pendant les séjours au nid et le soir |
| Énergie | état de la batterie, règle de marche, arrêt propre, heure du réveil |
| Liaison | file de messages, ntfy, plafond de données, Wi-Fi local quand le téléphone est là |
| Journal | base locale : vols, visites, états |

- **Charge de calcul** : 184 Mo d'images brutes par seconde. La détection sur fond de ciel est légère (ordre de
  grandeur : un quart de cœur, à mesurer) ; le reste est négligeable.
- **Ce qui est gardé** : la trajectoire de chaque vol (quelques ko) et une vignette du frelon sur l'appât. Aucune
  image du paysage n'est écrite sur la carte.
- **Robustesse** : système en lecture seule et partition de données à part ; chien de garde matériel du Raspberry ;
  arrêt propre commandé par la règle de marche ; redémarrage du modem s'il ne répond plus.
- **Côté appli** : un écran « Station » (état, alertes, carte). Chaque nid arrive comme un relèvement et un anneau
  (`versLigne`, `versAnneau`) dans l'estimation unique, comme les mesures à la main et celles du drone.
- **Ordre d'écriture** : sur images de synthèse d'abord (détection, suivi, politique du plateau), avant tout matériel.

## 7. Pose et entretien

- **Emplacement** : 20 à 40 m des ruches, terrain dégagé, horizon bas. Panneau au sud du mât, à 5-10 m : son bord
  haut (0,5 m) est vu par la barre à 1° au-dessus de l'horizon, sous la limite de 2,5° prise dans les simulations.
- **Herbe** : la barre est à 0,4 m. Tondre sur 3 à 5 m autour, ou poser une bâche.
- **Vent** (`calc_station.ts`) :

  | Vent | Panneau de 0,64 m² incliné à 40° | Mât |
  |---|---|---|
  | 60 km/h | 164 N, dont 13 kg vers le haut | tient seul |
  | 100 km/h | 456 N, dont 36 kg vers le haut | 24 N·m de renversement pour 20 N·m de retenue : piquets |
  | 130 km/h | 770 N, dont 60 kg vers le haut | piquets |

  Donc quatre ancres à visser pour le châssis du panneau, trois piquets pour le trépied.
  *Conception détaillée : la tête dessinée prend bien plus de vent que cette première estimation, 49 N·m de
  renversement à 60 km/h et 136 N·m à 100 km/h pour 30 N·m de retenue. Les trois ancres sont obligatoires. La tête
  tourne sur un tube d'acier par deux roulements : marge de 2,9 à 100 km/h, de 1,7 à 130 km/h
  (`CONCEPTION_STATION.md`, § 10).*
- **Chaleur** : un boîtier de 200 × 150 × 75 mm qui dissipe 8 W monte de 8 °C à l'ombre. En plein soleil par 35 °C :
  52 °C s'il est blanc (processeur vers 77 °C), 70 °C s'il est sombre (processeur vers 95 °C, il se bride à 80-85 °C).
  Donc boîtier blanc, sous une plaque d'ombre (le plateau de l'appât peut en servir).
- **Pluie, rosée, salissures** : visières en tube devant chaque objectif ; un essuyage à chaque passage. La station
  surveille la netteté de l'horizon et prévient quand une vitre est sale.
- **Animaux** : clôture si le terrain est pâturé.
- **Vol** : couleurs discrètes, câble antivol ; alerte de déplacement (inclinomètre, GNSS) tant que la batterie tient.
- **Appât** : viande ou poisson, un à deux jours ; pot à mèche et sirop, de l'ordre d'une semaine (à valider, et il
  attire d'autres insectes). La station prévient quand les visites chutent. Ce qui tient vraiment une semaine, et
  comment la station compare deux appâts : `ETUDE_APPAT_SEMAINE.md`.
- **Un passage type, dix minutes** : appât, essuyage, point de peinture sur les frelons présents, coup d'œil général.
- **Voisinage** : en France un particulier ne peut filmer que l'intérieur de sa propriété, pas la voie publique ni
  les voisins (CNIL). La station vise le ciel, ne garde aucune image de paysage et n'en envoie aucune ; sur le terrain
  d'un autre, il faut son accord. Je ne suis pas juriste : en cas de doute, demander à la CNIL ou à la mairie.

## 8. Étalonnage

1. **À la pose** : aplomb au niveau à bulle, recherche de l'index, apprentissage du panorama (un tour complet).
2. **Le drone fait le tour du mât** à 40-60 m pendant que le plateau le suit, trois à cinq minutes. Sa position GPS
   est connue à chaque instant : on en tire l'azimut de la barre (0,3 à 0,4°), l'aplomb de l'axe, et le parallélisme
   des deux paires de caméras, sur tout le tour. C'est l'étalonnage sur cible de `ETUDE_STEREO.md` (§ 6,
   `etalonnerSurCible`), étendu au plateau ; le cercle s'ajoute comme un motif de plus aux plans de vol de l'appli
   (`calc/planVol.ts`). À écrire.
3. **Ensuite le paysage garde l'étalonnage** : à chaque arrêt l'horizon recale l'azimut ; l'écart entre l'image de
   gauche et celle de droite sur des repères fixes ne doit pas changer d'un jour à l'autre. S'il change, c'est que le
   parallélisme a bougé (chaleur, choc) : la station corrige, et prévient si l'écart est gros.

## 9. Budget

Prix TTC relevés le 5 décembre 2026 ; « est. » = estimation de ma part.

| Étage 1 — table d'essai (cet hiver) | Prix | |
|---|---|---|
| Raspberry Pi 5, 4 Go | 123,90 € | relevé ; le 2 Go (≈ 84 €) est en rupture partout |
| Refroidisseur, alimentation, pile d'horloge, carte mémoire | ≈ 51 € | relevé |
| Kit Arducam B0267, 4 caméras synchronisées | 279,00 € | relevé ; ≈ 5 semaines de délai |
| 2 objectifs M12 de 12 mm et porte-objectifs | ≈ 40 € | est. |
| 4 nappes de 500 mm | ≈ 20 € | est. |
| Caméra d'appât (Camera Module 3) et sa nappe | 33,42 € | relevé |
| **Sous-total** (détail et boutiques : `COMMANDE_TABLE_ESSAI.md`) | **≈ 550 €** | |

| Étage 2 — mât tournant | Prix | |
|---|---|---|
| Motoréducteur pas à pas 26,85:1 | 64,90 € | relevé |
| Pilote du moteur, capteur d'index, codeur | ≈ 20 € | est. |
| Roulement à plateau, accouplement, pièces usinées ou imprimées | ≈ 40 € | est. |
| Mât, barre, trépied, piquets | ≈ 50 € | est. |
| Boîtier étanche, presse-étoupes, visières, plaque d'ombre | ≈ 45 € | est. |
| Inclinomètre, mesure de courant | ≈ 15 € | est. |
| Récepteur de tags | — | carte E73 du kit |
| **Sous-total** | **≈ 235 €** | |

| Étage 3 — autonomie | Prix | |
|---|---|---|
| Panneau 100 W 12 V | ≈ 90 € | relevé : 59 à 125 € |
| Batterie LiFePO4 12,8 V 30 Ah, coupure de charge au froid | ≈ 150 € | un prix relevé : 154,87 $ |
| Régulateur Victron SmartSolar MPPT 75/10 | 64,25 € | relevé |
| Convertisseur 12 V → 5 V 5 A | ≈ 15 € | est. |
| Câble, fusibles, connecteurs, coffret | ≈ 45 € | est. |
| Châssis du panneau, 4 ancres | ≈ 40 € | est. |
| Modem 4G et GNSS, antennes | ≈ 78 € | relevé |
| Carte SIM | 12 € une fois, ou 2 € par mois | relevé |
| **Sous-total** | **≈ 495 €** | |

**Total : ≈ 1 280 €** (1 200 à 1 350 € selon le panneau et la batterie). *Chiffré pièce par pièce avec les quatre
compléments, le total passe à ≈ 2 000 € : `COMMANDE_STATION.md`.* Caméra de veille en
option : ≈ 30 € (est.). Par saison ensuite : la carte SIM, l'appât, la peinture.

La première estimation (`ETUDE_STATION_RUCHER.md`, 800 €) oubliait le doublement du solaire, le modem au prix réel,
les ancrages, le coffret et la mécanique du plateau.

## 10. Risques

| Risque | Ce que ça coûterait | Parade | Comment le savoir tôt |
|---|---|---|---|
| Les frelons qui chassent au rucher ne viennent pas à l'appât, ou pas régulièrement | la station ne voit rien | appât protéiné en été, sucré en fin de saison ; emplacement entre ruches et lisière | un appât et une caméra d'appât seuls, dès le printemps |
| Le kit de 4 caméras ne tient pas 45 images par seconde sur Raspberry Pi 5, ou pas avec des nappes de 500 mm | tout le suivi | repli : deux caméras Global Shutter (première étude) | étage 1, cet hiver |
| Mes hypothèses sur le vol (dispersion des caps, boucles de départ) sont optimistes | précision et délais moins bons qu'annoncé | plus de vols par nid ; la station reste plusieurs jours | premières semaines de saison |
| La station consomme plus de 11 W | novembre perdu | panneau de 150 W ; régime réduit quand la batterie baisse | wattmètre sur table |
| Le Raspberry ne s'éteint pas vraiment, ou ne se rallume pas | batterie vidée la nuit, ou station morte | chien de garde externe qui coupe et remet le 5 V | sept nuits d'essai sur table |
| Chaleur dans le boîtier | processeur bridé, images perdues | boîtier blanc, plaque d'ombre, dissipateur sur la paroi | un après-midi au soleil, boîtier fermé |
| La caméra d'appât ne lit pas les points de peinture | pas de pré-pointage : retour à « tours et stations » | couleurs franches, deux points par frelon ; tags | sur photos, cet hiver |
| Vent, bétail, vol | station à refaire | ancres, piquets, clôture, antivol, alerte de déplacement | — |
| L'opérateur choisi ne passe pas au rucher | pas d'alertes (la station mesure quand même) | autre opérateur ; antenne plus haute | téléphone sur place avant d'acheter la carte |
| L'appât demande un passage par jour | autonomie limitée par l'entretien | pot à mèche ; alerte « appât » | première saison |

## 11. Essais et calendrier

**Cet hiver, sur table (étage 1, ≈ 550 €)** — chaque essai a un critère :

| Essai | Critère pour continuer |
|---|---|
| Kit de 4 caméras sur Raspberry Pi 5 | 45 images par seconde stables une heure, nappes de 500 mm, les quatre images du même instant |
| Netteté des 12 mm | bille noire de 25 mm nette à 20 m |
| Consommation | moins de 12 W en traitement ; moins de 0,5 W à l'arrêt, régulateur compris |
| Arrêt et réveil | sept nuits de suite sans raté |
| Lecture des marques | 9 points de peinture sur 10 reconnus sur photos de frelons marqués |
| Logiciel sur images de synthèse | les directions de la simulation retrouvées à partir d'images |

**Fin d'hiver, dehors** : portée réelle (bille pendue sous le drone), étalonnage par le tour du drone, premier modem
et une semaine de battements pour mesurer les données.

**Mars-avril (étages 2 et 3)** : mât tournant, solaire, pose au rucher ; premières fondatrices à l'appât (alerte).

**Saison** : premiers nids ; mesure de la dispersion réelle des vols, du taux d'accrochage de la caméra de veille si
elle est posée ; réglages appris sur les nids trouvés.

Si l'étage 1 échoue sur le kit de quatre caméras, on revient aux deux caméras Global Shutter de la première étude
avant d'acheter le reste.

## 12. Ce que ce dossier ne tranche pas

- L'opérateur de la carte SIM : il dépend de la couverture au rucher.
- Viande ou pot à mèche : à essayer (`ETUDE_APPAT_SEMAINE.md`).
- Les compléments du 6 décembre, résumés dans `IDEES_STATION.md` : la distance sans marque
  (`ETUDE_CHRONO_SANS_MARQUE.md`), une antenne directive sur la tête (`ETUDE_STATION_RADIO.md`), une cage de capture
  (`ETUDE_CAGE_CAPTURE.md`). Aucun n'est compté dans le budget ni dans le calendrier de ce dossier.
- La caméra de veille : à poser en observatrice avant de lui confier le plateau.
- Un compte chez un service de réseau privé pour le dépannage à distance : décision du propriétaire.
- Le dessin des pièces (bride, moignon, supports) : à faire après les essais sur table.

## 13. Refaire les calculs

Depuis `appli/` :

| Programme | Ce qu'il donne |
|---|---|
| `npx tsx scripts/sim_station_energie.ts 300` | part des heures de vol observées selon le panneau, la batterie et la règle de marche |
| `npx tsx scripts/sim_station_plateau.ts 300` | délai pour trouver et mesurer les nids selon la politique du plateau |
| `npx tsx scripts/calc_station.ts` | consommation, plateau, vent, câble, chaleur, données, caméra de veille, aplomb, résolution des caméras, pistes d'amélioration |
| `npx tsx scripts/sim_stereo.ts 300 400` | précision de la direction et de la distance (première étude) |

Chaque programme affiche ses hypothèses à la fin ; `HYP='{"…":…}'` en change une. Les plus fragiles : la
consommation (11 W), les heures de vol par mois, le rythme des navettes et les pauses des frelons, la dispersion des
caps (6° d'un vol à l'autre), la part des départs accrochés par une caméra de veille (75 %), la part des marques lues
par la caméra d'appât (95 %).

## Sources

- Arrêt et réveil du Raspberry Pi 5 : https://www.jeffgeerling.com/blog/2023/reducing-raspberry-pi-5s-power-consumption-140x/ ;
  https://www.tomshardware.com/raspberry-pi/how-to-reduce-raspberry-pi-5-4-standby-power-consumption ;
  https://www.raspberrypi.com/documentation/computers/raspberry-pi-5.html ;
  cas où le réglage n'a pas d'effet : https://forums.pimoroni.com/t/pi-5-power-consumption/23959
- Production solaire : PVGIS, Commission européenne, https://re.jrc.ec.europa.eu/pvg_tools/fr/
- Batteries LiFePO4 de 30 Ah, charge au froid : https://www.wattuneed.com/fr/batteries-lithium/20750-batterie-lithium-powerbrick-pb1230-30-ah-128-v-lifepo4-0768563817007.html ;
  https://vxb.com/fr/products/12v-30ah-lifepo4-battery-with-dc-port-compact-size ;
  https://fr.renogy.com/en/products/core-mini-12-8v-200ah-lifepo4-battery-w-low-temperature-protection
- Régulateur Victron, lecture instantanée en Bluetooth :
  https://www.victronenergy.com/media/pg/VictronConnect_Manual/en/stored-trends---instant-readout.html
- Modem : https://www.waveshare.com/sim7600g-h-4g-hat-b.htm
- Cartes SIM : https://mobile.free.fr/fiche-forfait-2-euros ; https://www.1nce.com/en-eu/1nce-connect/pricing ;
  https://www.1nce.com/en-us/1nce-connect/features/500-mb-data-volume
- ntfy : https://docs.ntfy.sh/publish ; https://docs.ntfy.sh/faq/
- CNIL, caméras des particuliers : https://cnil.fr/fr/la-videosurveillance-videoprotection-chez-soi
- Activité des ouvrières de frelon asiatique au fil de la journée (puces RFID) : https://pmc.ncbi.nlm.nih.gov/articles/PMC6106190/
- Marques rétro-réfléchissantes : Smith, Livingstone et Comont, 2021, *Methods in Ecology and Evolution*,
  https://eprints.whiterose.ac.uk/177556/ ; Vo-Doan et al., 2024, *Science Robotics*,
  https://www.biorxiv.org/content/10.1101/2023.12.20.572558.full.pdf ; capteur OV9281 :
  https://www.ovt.com/wp-content/uploads/2022/01/OV9281-OV9282-PB-v1.3-WEB.pdf
- Nids vus en thermique : Lioy et al., 2021, *Insect Science*, https://www.pubmed.gov/32011804/
- Vitesses de vol, kit de caméras, caméras Raspberry Pi : voir `ETUDE_STEREO.md` et `ETUDE_STATION_RUCHER.md`.
- Panneau, régulateur et motoréducteur : prix relevés le 5 décembre 2026 dans des boutiques en ligne françaises, à
  reconfirmer à la commande.
