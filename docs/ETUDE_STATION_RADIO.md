# Station de rucher : une antenne directive sur la tête, pour relever le nid lui-même

Écrit le 6 décembre 2026. Développe l'idée 2 de `IDEES_STATION.md`, déjà annoncée dans `ETUDE_RADIO_TAG.md` (§ 2.2,
« la suite »). Le calcul est écrit, testé et simulé. **Rien n'a tourné sur du matériel** ; la portée réelle des tags
n'est pas mesurée.

## Réponse courte

- **Ce que ça donne** : la direction du nid par la radio, prise pendant que le frelon tagué y est. Elle ne dépend ni
  du fond de ciel ni des détours du frelon.
- **Précision** : 1,1° d'erreur médiane en un séjour au nid, 0,6° en trois, si le trajet radio est direct. En pratique
  ce sont les reflets qui limitent : 3° avec un reflet dix fois plus faible que le trajet direct, 5 à 6° avec un
  reflet quatre fois plus faible. La station annonce donc **± 5°**, soit ± 35 m en travers à 400 m.
- **Avec les caméras** (± 3°) : ± 18 m à 400 m. Surtout, deux directions indépendantes : si elles divergent, l'une
  des deux se trompe, et la station le dit.
- **Ce que ça ne donne pas** : de la portée. Même antenne que le portatif, même distance. La portée viendrait de
  l'écoute à bande étroite, que la station peut accueillir ensuite (§ 6).
- **Sans trajet direct** (nid derrière une butte, un bâtiment), la radio montre l'obstacle qui renvoie le signal, pas
  le nid. Rien dans le signal ne le dit. Seul le désaccord avec les caméras le révèle.
- **Coût** : une antenne panneau de 8,5 dBi (40,90 €, 210 g), un câble court. Aucun firmware à changer.

## 1. Ce qui existe déjà

| Élément | Où | Ce qu'il apporte |
|---|---|---|
| Le tag dit s'il est dans le noir | octet d'état de chaque trame, bit 7 (`docs/protocoles/radio_et_bus.md`) | « noir » en plein jour : le frelon est au nid |
| Niveau de chaque trame | récepteur du portatif, commande `brut 1` : lignes `{"type":"f","tag","rssi","lna","seq","hdg"}` | le Raspberry associe chaque niveau à l'azimut de la tête |
| Azimut de la tête | comptage des pas du moteur, recalé sur le paysage à chaque arrêt (dossier § 4.4) | mieux qu'une boussole ; le jeu du réducteur, de l'ordre du degré, se compense entre l'aller et le retour d'un balayage |
| Ajustement du lobe | firmware 1.9.0 du portatif, `firmware/rx_v2/src/tour.c` | le calcul de la direction, déjà écrit et essayé |
| Rythme du tag dans le noir | deux trames par seconde pendant une heure, puis une toutes les 15 s | le soir, une heure de trames pour des tours complets |

Le récepteur de la station est une carte du portatif : elle reste telle quelle. C'est le Raspberry qui fait le
calcul, parce que c'est lui qui connaît l'azimut.

## 2. Ce que fait la station

**De jour, pendant le séjour au nid.** Le frelon tagué quitte l'appât, la barre le suit comme d'habitude. Quand ses
trames passent à « noir », il est au nid, pour 50 s environ. La tête balaie alors ± 60° de part et d'autre du couloir,
à 8 °/s, et revient sur le couloir quand les trames repassent à « jour » : le frelon met encore une minute à revenir.
Chaque séjour ajoute ses trames aux précédentes.

**Le soir.** Le frelon ne sort plus. Le tag émet encore deux fois par seconde pendant une heure. La tête fait des
tours complets d'une minute, sans rien d'autre à faire : les caméras ne voient plus. Une demi-heure de plus par jour,
soit 5 à 6 Wh sur les 137 de la journée (dossier § 3.1).

**Le calcul** (`appli/src/calc/lobe.ts`) reprend celui du portatif, trame par trame, avec deux changements :

- le niveau au sommet est libre pour chaque passe (séjour ou tour) : le tag ne se présente jamais deux fois pareil,
  et sans cela une passe plus forte tire la direction vers elle (essai : 100° retrouvés exactement, contre 111,5°
  sans ce réglage) ;
- la précision est calculée d'après l'ajustement, mais jamais annoncée sous un plancher : 5° pour l'antenne
  directive, 2° pour la parabole. Ce plancher est une supposition, à remplacer par une mesure (§ 5).

## 3. Simulation

`appli/scripts/sim_station_radio.ts`, 300 essais par ligne. Mêmes hypothèses que l'essai du portatif : une trame
toutes les 500 ms, 10 % perdues, 3 dB de variation d'une trame à l'autre. En plus : 4 dB d'un séjour à l'autre,
azimut de la tête à 0,5° près, 1° de jeu au réducteur (avec 3° de jeu, les résultats changent de 0,1°). « Marge » : niveau au-dessus de la sensibilité quand l'antenne vise le tag.

**Contrôle du portage** : le tour à la main du portatif, refait avec ce calcul.

| Situation | Ce calcul (médiane, 9 fois sur 10) | Essai du firmware (`PARABOLE_PORTATIF.md`) |
|---|---|---|
| Antenne d'origine, tour de 30 s | 1,9°, 4,4° | 1,7°, 4,4° |
| Parabole, tour d'une minute | 0,8°, 1,9° | 0,6°, 1,6° |
| Antenne d'origine, limite de portée | 2,8°, 7,3° | 2,0°, 4,7° |
| Parabole, limite de portée | 1,3°, 3,0° (3 % sans réponse) | 0,8°, 2,2° |

Mêmes ordres de grandeur ; un peu moins bon ici, où la boussole est tirée plus largement et les niveaux arrondis au
décibel.

**De jour** : balayages de ± 60° pendant les séjours au nid, antenne directive.

| Ce que le calcul ignore | Marge | Séjours | Erreur médiane | 9 fois sur 10 | 99 fois sur 100 |
|---|---|---|---|---|---|
| Rien : trajet direct, lobe connu | 25 dB | 1 | 1,1° | 2,6° | 5° |
| | 25 dB | 3 | 0,6° | 1,6° | 3° |
| | 25 dB | 10 | 0,5° | 1,1° | 2° |
| | 8 dB | 3 | 0,9° | 2,3° | 4° |
| | 8 dB | 10 | 0,7° | 1,8° | 3° |
| Ondulation de 3 dB selon l'azimut (reflets diffus) | 25 dB | 10 | 0,7° | 1,7° | 3° |
| Lobe réel décalé de 3° (antenne non étalonnée) | 25 dB | 10 | 3,0° | 3,8° | 4° |
| Un reflet à 40° du nid, 10 dB plus faible | 25 dB | 10 | 2,8° | 4,2° | 6° |
| Un reflet à 40° du nid, 6 dB plus faible | 25 dB | 10 | 5,4° | 7,8° | 10° |
| Pas de trajet direct : seul le reflet à 40° | 25 dB | 10 | 40° | 41° | 42° |

**Le soir** : tours complets d'une minute.

| Antenne | Marge | Tours | Erreur médiane | 9 fois sur 10 |
|---|---|---|---|---|
| Directive | 25 dB | 1 | 1,2° | 2,8° |
| Directive | 25 dB | 10 | 0,5° | 1,3° |
| Directive | 8 dB | 10 | 0,7° | 1,6° |
| Directive | 8 dB | 40 | 0,4° | 1,1° |
| Directive, ondulation de 3 dB | 25 dB | 10 | 0,7° | 1,6° |
| Parabole (pour mémoire) | 8 dB | 10 | 0,5° | 1,1° |

Ce qu'il faut en retenir :

- **Le bruit n'est pas la limite.** Trois séjours suffisent ; au-delà, on ne gagne presque rien.
- **Un défaut du lobe passe tel quel dans la direction** : 3° de décalage, 3° d'erreur. Il s'étalonne (§ 5).
- **Un reflet net tire la direction vers lui**, de 3 à 6° ici, et ajouter des séjours n'y change rien.
- **Sans trajet direct, l'erreur est entière**, avec une précision calculée excellente. C'est le piège connu du
  repérage radio ; il vaut aussi pour le portatif.

## 4. En mètres, et avec les caméras

| Nid à | Radio ± 5° | Caméras ± 3° | Les deux | Radio ± 8° (annonce du portatif) |
|---|---|---|---|---|
| 200 m | ± 17 m | ± 10 m | ± 9 m | ± 28 m |
| 400 m | ± 35 m | ± 21 m | ± 18 m | ± 56 m |
| 800 m | ± 70 m | ± 42 m | ± 36 m | ± 112 m |
| 1 500 m | ± 131 m | ± 79 m | ± 67 m | ± 211 m |

- Seule, la radio est moins fine que les caméras. Son intérêt est ailleurs : elle vise le nid, pas le début du vol.
- **Désaccord** (`croiserDirections`) : caméras à 100° ± 3°, radio à 118° ± 5° : 18° d'écart, 3,1 écarts-types.
  Au-delà de 2,5, la station n'en fait pas la moyenne et le signale : frelon qui contourne un bois, ou reflet.
- **Sans fond de ciel**, ou quand le frelon est perdu avant d'avoir pris son cap, c'est la seule direction.
- Avec la distance du chrono du tag (aller et retour mesurés par le tag lui-même) : direction et distance du nid
  depuis un seul mât, sans que personne se déplace.

## 5. Montage et étalonnage

- **Antenne** : un panneau de 2,4 GHz. Exemple relevé : WiMo PA-2408B, 8,5 dBi, 125 × 97 × 30 mm, 210 g, étanche,
  sortie N femelle sur 20 cm de câble, 40,90 €. Son ouverture est à lire sur sa fiche (je ne l'ai pas) et à écrire
  dans le calcul à la place des 60° de l'antenne du portatif.
- **Place** : au sommet de la tête, au-dessus de la caméra d'appât, dans l'axe de rotation et dans l'axe des caméras.
  Sur l'axe, elle ne déséquilibre pas la tête au vent. La barre, à 0,4 m du sol, serait une mauvaise place pour la
  radio.
- **Câble** : moins d'un mètre jusqu'au récepteur, N mâle vers SMA mâle (le même que pour la parabole,
  `COMMANDE_ESSAI_RADIO.md`).
- **Voie du récepteur** : le portatif change de voie d'amplification selon le niveau (champ `lna` des lignes `f`).
  Le Raspberry ramène chaque niveau à la même voie avec les gains étalonnés du récepteur, ou fixe la voie pendant un
  balayage.
- **Étalonnage du lobe** : un tag posé à 50 m ou plus, dans une direction connue, tête en rotation sur un tour
  complet. On y lit l'axe réel de l'antenne et son ouverture. Refait à chaque nouvelle pose, il sert aussi de
  contrôle de l'azimut.
- **Mesure du plancher** : le même tag posé à trois ou quatre endroits connus autour de la station. L'écart entre
  direction trouvée et direction vraie remplace les 5° supposés.

## 6. La portée, et la suite

L'antenne de la station porte comme celle du portatif : elle n'entend le nid que s'il est à portée d'une trame
Bluetooth. Deux façons d'aller plus loin, toutes deux déjà étudiées :

- **L'écoute à bande étroite** (`ESSAI_BANDE_ETROITE.md`) : 19 dB de mieux d'après la simulation, à confirmer par
  l'essai. Elle demande une radio logicielle et un ordinateur ; la station a déjà l'ordinateur, l'antenne et la tête
  tournante. Le niveau des rafales se prête au même ajustement du lobe. À faire seulement si l'essai est bon.
- **La parabole** (+ 14 dB) ne va pas sur cette tête : 90 × 70 cm, prise au vent, plateau dimensionné pour 2,9 kg
  et 0,5 N·m de tenue. Elle reste un outil de point fixe à part.

## 7. Limites

- Un frelon tagué, à portée radio du mât quand il est au nid. La portée réelle n'est pas mesurée
  (`ETUDE_RADIO_TAG.md`, § 5).
- Les reflets réels d'un site ne se simulent pas : les trois cas du tableau sont des exemples, pas une prévision.
- Le nid atténue le signal du tag (enveloppe, feuillage) : la marge au nid est plus faible qu'en vol, de combien, je
  ne sais pas.
- Le récepteur suit un tag à la fois.
- La barre ne regarde plus le couloir pendant le balayage : un autre frelon qui y passe à ce moment est manqué.

## Refaire le calcul

```
cd appli
npx tsx scripts/sim_station_radio.ts 300
HYP='{"demiBalayageDeg":45,"vitesseDegS":6}' npx tsx scripts/sim_station_radio.ts 300   # un autre balayage
npm run test:calculs                                                                      # 6 contrôles du calcul
```

| Fichier | Rôle |
|---|---|
| `appli/src/calc/lobe.ts` | `ajusterLobe`, `gainLobe`, `croiserDirections` |
| `appli/scripts/sim_station_radio.ts` | les tableaux |

## Sources

- Antenne panneau donnée en exemple : https://www.wimo.com/fr/pa-2408b
- Le reste vient du dépôt : `PARABOLE_PORTATIF.md`, `ETUDE_RADIO_TAG.md`, `docs/protocoles/radio_et_bus.md`,
  `firmware/rx_v2/src/tour.c` et `firmware/rx_v2/src/radio.c`.
