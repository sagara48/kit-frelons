# Radio et tag : un défaut d'alimentation à corriger, puis les pistes pour la portée

Étude du 5 décembre 2026. Rien n'est mesuré : les courants, la pile et les sensibilités viennent des fiches techniques,
le reste est supposé et écrit comme tel. Les calculs se refont avec `appli/scripts/calc_tag_radio.ts`.

Question de départ : « quelles autres technologies pourraient améliorer l'ensemble, et quelles améliorations ? ».
Pour chiffrer les pistes radio, il a fallu relire le tag de près. Cette relecture a montré un défaut qui passe avant
tout le reste.

## Réponse courte

1. **À corriger d'abord : le firmware 5.0.1 du tag demande à la pile plus qu'elle ne peut donner.** La pile ML414H a
   600 Ω de résistance interne : elle ne fournit que 2 mA quand la radio en demande 10 à 30. Ce sont les condensateurs
   qui paient chaque rafale, et ils ont 67 µC de réserve au mieux.
   - Écoute des ordres (30 ms, puis 60 ms en longue portée) : 300 à 600 µC. **Le tag se réinitialise en 2 à 8 ms**,
     dès sa première écoute.
   - Trame longue portée (PHY codée) : 190 µC. **Même effet**, à toutes les puissances.
   - Trame courte sur 3 canaux : elle passe si le condensateur de 47 µF garde sa valeur, pas s'il en perd plus de la
     moitié sous 3 V, ce qui est courant pour cette taille. À vérifier.
   - Autonomie : de l'ordre de 15 à 30 heures une fois corrigé, pas les 2 jours que l'appli estime.

   Sur une alimentation de laboratoire ou sur la platine de programmation, tout marcherait : le défaut n'apparaît
   qu'avec la pile. La carte V4.2 n'est pas à refaire. C'est le firmware qui doit changer (§ 1.4).
2. **La piste radio qui vaut un essai : l'écoute à bande étroite.** Le tag ajoute à ses trames une rafale de porteuse
   pure d'un quart de milliseconde ; un récepteur de radio logicielle la cherche dans une bande de quelques
   kilohertz au lieu d'un mégahertz. Gain calculé : de l'ordre de 20 dB, soit une portée multipliée par 4 dans les
   bois, 7 dans le bocage, 11 en vue dégagée. La rafale coûte autant qu'une trame courte et convient à la pile, à
   l'inverse de la PHY codée. À confirmer par un essai sur table (§ 2.2).
3. **Le gain immédiat : une antenne à grand gain.** Une parabole grillagée de 24 dBi à la place de l'antenne
   directive du portatif : + 14 dB, portée × 2,7 à × 5, sans rien développer (§ 2.3).
4. **Pour un tag V5** : câbler le convertisseur de la puce (deux inductances). Les courants de la radio sont divisés
   par deux, l'autonomie doublée (§ 3).
5. **Côté caméras et station** : rien de nouveau à ajouter avant la première saison (§ 5).

## 1. L'alimentation du tag V4.2

### 1.1 Les données

| Élément | Valeur | Source |
|---|---|---|
| Pile ML414H | 1,0 mAh entre 3,1 et 2,0 V, résistance interne 600 Ω, courant de décharge normal 5 µA, 0,07 g | fiche Seiko |
| Condensateurs sur VDD | C20 47 µF (0603, 6,3 V) + C6 4,7 µF + C7 100 nF | `materiel/tag_v42/` |
| Convertisseur de la puce | non câblé : la bille DCC n'est reliée à rien, il n'y a pas d'inductance | `tag_v42.py` |
| Émission à +8 / +4 / 0 dBm, sans convertisseur | 30,0 / 20,4 / 10,4 mA | fiche nRF52820 |
| Émission à +8 / +4 / 0 dBm, avec convertisseur | 14,0 / 9,4 / 4,9 mA | fiche nRF52820 |
| Réception, sans / avec convertisseur | 9,8 / 4,7 mA | fiche nRF52820 |
| Tension minimale de la puce | 1,7 V | fiche nRF52820 |

La pile est reliée à VDD par une résistance de 0 Ω : rien d'autre ne soutient la tension.

Deux conséquences directes :
- **La pile ne suit pas.** Avec 600 Ω, elle donne (3,0 − 1,7) / 600 = 2,2 mA quand VDD est tombé à 1,7 V. La radio en
  demande 9,8 en réception et 30 en émission à +8 dBm. Tout ce qui dure plus de quelques millisecondes vide les
  condensateurs.
- **La réserve est petite.** 51,7 µF entre 3,0 V et 1,7 V : 67 µC. Et un condensateur céramique de forte valeur dans
  un petit boîtier perd une bonne part de sa capacité sous tension continue. La note Nordic sur le découplage donne
  −30 % à 3 V pour un 4,7 µF en 0402 ; un 47 µF en 0603 perd davantage. Le calcul est fait deux fois : valeur marquée,
  puis 40 % de C20 et 70 % de C6 (22 µF, **supposé** : la vraie valeur se lit sur la courbe du fabricant de la pièce
  posée).

### 1.2 Le calcul

`calc_tag_radio.ts` simule la tension pendant chaque événement : la pile recharge les condensateurs à travers ses
600 Ω, la radio les décharge. Durées des paquets : trame courte 0,248 ms par canal ; PHY codée 1,17 ms sur chacun des
3 canaux puis 2,32 ms d'un seul tenant pour le paquet de données. Colonnes : tension de la pile à vide et puissance
que le firmware choisit à cette tension.

**Condensateurs à leur valeur marquée (51,7 µF)**

| Événement | Charge | 3,0 V, +8 dBm | 2,75 V, +8 dBm | 2,6 V, +4 dBm | 2,5 V, 0 dBm |
|---|---|---|---|---|---|
| Trame courte, 3 canaux (firmware 5) | 32 µC | 2,40 V | 2,15 V | 2,14 V | 2,17 V |
| Trame longue portée, PHY codée (firmware 5) | 190 µC | coupé à 3,3 ms | coupé à 2,8 ms | coupé à 3,2 ms | coupé à 5,1 ms |
| Écoute des ordres, 30 ms (firmware 5) | 298 µC | coupé à 8,1 ms | coupé à 6,4 ms | coupé à 5,5 ms | coupé à 4,9 ms |
| Écoute longue portée, 60 ms (firmware 5) | 592 µC | coupé à 8,1 ms | coupé à 6,4 ms | coupé à 5,5 ms | coupé à 4,9 ms |
| Réveil du tag : 10 ms de processeur (supposé) | 40 µC | 2,34 V | 2,09 V | 1,94 V | 1,84 V |
| Trame courte, 1 canal (proposition) | 12 µC | 2,77 V | 2,52 V | 2,42 V | 2,37 V |
| Trame 1 canal + écoute juste après (proposition) | 15 µC | 2,71 V | 2,46 V | 2,35 V | 2,30 V |
| Rafale de porteuse de 0,25 ms (bande étroite) | 12 µC | 2,77 V | 2,52 V | 2,42 V | 2,37 V |

**Condensateurs sous tension (22 µF, supposé)**

| Événement | Charge | 3,0 V, +8 dBm | 2,75 V, +8 dBm | 2,6 V, +4 dBm | 2,5 V, 0 dBm |
|---|---|---|---|---|---|
| Trame courte, 3 canaux (firmware 5) | 32 µC | coupé à 2,4 ms | coupé à 2,2 ms | coupé à 2,2 ms | 1,78 V |
| Trame longue portée, PHY codée (firmware 5) | 190 µC | coupé à 1,5 ms | coupé à 1,3 ms | coupé à 1,5 ms | coupé à 2,4 ms |
| Écoute des ordres, 30 ms (firmware 5) | 298 µC | coupé à 3,7 ms | coupé à 2,9 ms | coupé à 2,5 ms | coupé à 2,3 ms |
| Écoute longue portée, 60 ms (firmware 5) | 592 µC | coupé à 3,7 ms | coupé à 2,9 ms | coupé à 2,5 ms | coupé à 2,3 ms |
| Réveil du tag : 10 ms de processeur (supposé) | 40 µC | 1,73 V | coupé à 7,6 ms | coupé à 6,2 ms | coupé à 5,4 ms |
| Trame courte, 1 canal (proposition) | 12 µC | 2,48 V | 2,23 V | 2,19 V | 2,19 V |
| Trame 1 canal + écoute juste après (proposition) | 15 µC | 2,34 V | 2,09 V | 2,04 V | 2,05 V |
| Rafale de porteuse de 0,25 ms (bande étroite) | 12 µC | 2,48 V | 2,23 V | 2,18 V | 2,19 V |

« Coupé » : la tension passe sous 1,7 V et la puce se réinitialise.

### 1.3 Ce que cela veut dire

- **Certain, quelle que soit la valeur réelle du condensateur** : l'écoute des ordres et la trame en PHY codée
  demandent 3 à 9 fois la réserve. Le firmware 5.0.1 écoute dès son premier tour de boucle : sur pile, le tag
  redémarre en boucle. La marge est trop large pour que mes hypothèses de durée y changent quelque chose.
- **Probable, à vérifier** : la trame courte sur 3 canaux à +8 dBm passe avec 51,7 µF et ne passe pas avec 22 µF.
- **À vérifier aussi : le réveil.** Au démarrage, le processeur tourne quelques millisecondes à 4 mA environ (deux fois
  ce que la pile fournit) pour lancer Zephyr et la pile Bluetooth. Je ne connais pas cette durée : avec 10 ms, le
  réveil passe sur des condensateurs à leur valeur marquée et pas sur 22 µF ; avec 5 ms il passe dans les deux cas.
  Autre cas à voir : la première mise sous tension, pile tout juste soudée, quand les condensateurs sont encore vides.
- **Pourquoi on ne l'aurait pas vu sur table** : `docs/MISE_EN_ROUTE.md` fait mesurer la consommation avec une
  alimentation de laboratoire sur VDD, et la platine de programmation alimente aussi le tag directement. Dans les deux
  cas la tension tient. Le défaut n'apparaît qu'une fois la pile soudée. Le chargeur n'y change rien : il donne son
  3,0 V à travers 2,2 kΩ, moins encore que la pile.
- **D'où vient l'erreur** : j'ai écrit le firmware avec les rythmes du protocole (30 ms d'écoute toutes les 2 s, trame
  codée une fois sur dix) sans les confronter à la résistance de la pile. En novembre, la carte avait été gardée telle
  quelle, en BLE 1M, sans les condensateurs qu'aurait demandés la PHY codée ; les firmwares 3 à 5 ont ajouté la PHY
  codée par-dessus.

### 1.4 La correction proposée (firmware seul, carte V4.2 inchangée)

| Point | Aujourd'hui (5.0.1) | Proposition |
|---|---|---|
| Trame courte | les 3 canaux à la suite, toutes les 500 ms | **un seul canal par trame**, 4 trames par seconde |
| Canal | 3 canaux, alors qu'un récepteur n'en écoute qu'un à la fois : 2 paquets sur 3 sont perdus | un canal fixe (ou deux), le même pour le tag et les récepteurs : chaque paquet émis est écouté |
| Puissance | selon la tension au repos | selon la tension **pendant** l'émission : le comparateur de la puce (déjà utilisé pour lire la pile) signale un creux, le tag baisse d'un cran |
| Longue portée | PHY codée | supprimée sur ce tag ; remplacée par la bande étroite si l'essai est concluant (§ 2.2) |
| Écoute des ordres | fenêtres de 30 et 60 ms | une écoute de 0,25 ms **juste après** une trame sur quatre : le récepteur répond dans la foulée |
| Entre deux événements radio | — | au moins 100 ms, le temps que la pile recharge les condensateurs (constante de temps 31 ms) |
| Réveil | la radio démarre tout de suite | attendre, processeur endormi, que la tension soit remontée (le comparateur de la puce le dit) avant de lancer la radio |

Ce qui reste à décider, et qui demande les cartes pour être validé :
- **Comment l'ordre arrive pendant ces 0,25 ms.** Deux voies : (a) le tag envoie une annonce qui accepte une
  « demande de scan », et l'ordre est codé dans l'adresse du récepteur qui la fait (le contrôleur BLE des récepteurs
  répond de lui-même au bon instant) ; (b) un échange radio hors BLE, des deux côtés. La voie (a) garde les
  récepteurs sur l'interface BLE normale ; elle change la section 2 de `docs/protocoles/radio_et_bus.md` et les
  firmwares du toit, du portatif et de la nacelle. L'appli ne change pas : elle parle aux récepteurs, pas aux tags.
- **Sans attendre** : un firmware sans écoute ni PHY codée fait déjà tout le pistage (trames, pile, « au nid »,
  chrono). On perd tant que l'écoute n'est pas refaite : le mode recherche, l'ordre « loin » et l'extinction par
  radio. L'extinction peut se commander sans radio, par un geste sur le chargeur (poser et retirer le tag deux fois de
  suite, par exemple) : le tag voit déjà le contact du chargeur.
- **Le firmware du tag pourrait se passer de la pile BLE complète.** Il n'émet que des annonces : les fabriquer
  directement avec la radio de la puce raccourcit le réveil du processeur autour de chaque paquet, donc la charge par
  trame. À voir après les premières mesures.

### 1.5 Consommation et autonomie

| Cas | Jour | Nuit | Autonomie, 11 h de nuit au nid | Autonomie, toujours au jour |
|---|---|---|---|---|
| Firmware 5.0.1 tel qu'écrit, +8 dBm (si la tension tenait) | 328 µA | 230 µA | 4 h | 3 h |
| … dont les seules trames courtes, 2 par seconde sur 3 canaux | 67 µA | 5 µA | 26 h | 15 h |
| Proposition à +8 dBm : 1 canal, 4 trames/s, écoute après 1 sur 4 | 54 µA | 4 µA | 32 h | 18 h |
| Proposition à +4 dBm | 45 µA | 4 µA | 39 h | 22 h |
| Proposition à 0 dBm | 35 µA | 4 µA | 49 h | 29 h |
| Proposition à +8 dBm, avec 2 rafales de bande étroite par seconde | 78 µA | 4 µA | 23 h | 13 h |
| Tag V5 avec le convertisseur : proposition à +8 dBm | 27 µA | 3 µA | 61 h | 36 h |
| Tag V5 avec le convertisseur, avec rafales | 39 µA | 3 µA | 44 h | 26 h |

- Ces durées supposent 1 mAh. La fiche donne cette capacité pour 5 µA ; à 50 µA la pile en rendra moins. **Compter
  plutôt 15 à 30 heures**, à mesurer.
- L'appli (`calc/autonomie.ts`) estime 22 µC par trame et 49 h. Le calcul donne 32 µC sans convertisseur (15 µC avec) :
  l'estimation supposait les courants d'une puce avec convertisseur. Elle sera à remplacer par la mesure.
- Pour comparer : le tag du commerce de même poids annonce environ 4 heures.

### 1.6 À faire dès les premiers tags

1. **Reproduire la pile sur table** : alimentation de laboratoire à 3,0 V, **résistance de 560 à 620 Ω en série**,
   tag sans pile. C'est l'essai qui manque dans `MISE_EN_ROUTE.md`.
2. **Sans oscilloscope** : regarder le compteur de trames du tag sur le portatif ou l'appli. Il repart de 0 à chaque
   redémarrage.
3. **Avec un oscilloscope** : VDD pendant une trame, à +8 dBm. Le creux donne la capacité réelle des condensateurs
   (creux = charge / capacité).
4. Noter la référence du condensateur C20 réellement posé par l'assembleur et lire sa courbe sous tension.

## 2. Portée : ce qui reste à gagner

### 2.1 Où on en est

- Le tag émet en Bluetooth à +8 dBm au plus, avec un fil d'antenne de 29 mm. La puce reçoit une trame courte jusqu'à
  −95 dBm et une trame en PHY codée jusqu'à −103 dBm. La PHY codée gagne donc 8 dB : portée × 1,7 dans les bois,
  × 2,5 en vue dégagée, et non « 4 fois » comme l'écrit le commentaire du firmware (chiffre annoncé pour le
  Bluetooth 5, qui suppose 12 dB).
  Et le tag V4.2 ne peut pas l'émettre (§ 1).
- Le kit du commerce comparable (balise Bluetooth de 125 mg) annonce 350 m avec un téléphone et 500 m avec son
  récepteur directif, en conditions idéales. C'est l'ordre de grandeur de ce que le Bluetooth donne à ce poids.
- La puissance d'émission est au plafond de la puce (+8 dBm, 6 mW) et proche de celui de la règle : 10 mW rayonnés
  pour un appareil de faible portée à 2,4 GHz, sans autre contrainte d'accès. Il reste deux leviers : **l'antenne du
  récepteur** et **la façon d'écouter**.

### 2.2 L'écoute à bande étroite

**Principe.** Un récepteur Bluetooth doit laisser passer 1 MHz de bande pour décoder les données, et le bruit avec.
Si le tag émet une **porteuse pure** pendant un instant, sans données, le récepteur peut la chercher dans une bande
plusieurs centaines de fois plus étroite : le bruit baisse d'autant. C'est la méthode des balises de suivi d'oiseaux : quatre
impulsions de 2,5 ms, écoutées par une clé de radio logicielle sur un Raspberry Pi, détectées vers 1 km au sol avec
une antenne Yagi dans les essais publiés par les utilisateurs du réseau Motus.

**Ce que la puce sait faire.** La radio du nRF52820 émet une porteuse non modulée : c'est le mode utilisé pour les
essais de certification. Pas de matériel à changer sur le tag.

**Le calcul** (`calc_tag_radio.ts`, § 3). Seuil de détection d'une rafale, pour un récepteur dont le facteur de bruit
est de 4 dB, un seuil à 13 dB au-dessus du bruit et 2 dB de pertes (**supposés**) :

| Durée de la rafale | 1 rafale | 4 cumulées | 20 cumulées |
|---|---|---|---|
| 0,25 ms | −119 dBm | −122 dBm | −125 dBm |
| 0,5 ms | −122 dBm | −125 dBm | −128 dBm |
| 1 ms | −125 dBm | −128 dBm | −132 dBm |
| 2 ms | −128 dBm | −131 dBm | −135 dBm |

Référence : une trame courte reçue par un récepteur du kit avec son préampli, −98 dBm (−95 dBm de la fiche, 3 dB de
mieux supposés pour le préampli).

| Levier | Gain | Vue dégagée | Bocage | Bois |
|---|---|---|---|---|
| PHY codée (pour mémoire) | 8 dB | × 2,5 | × 2,1 | × 1,7 |
| Bande étroite, 1 rafale de 0,25 ms | 21 dB | × 11 | × 6,9 | × 4,3 |
| Bande étroite, 20 rafales cumulées (quelques secondes) | 27 dB | × 24 | × 13 | × 6,8 |
| Parabole grillagée de 24 dBi | 14 dB | × 5,0 | × 3,6 | × 2,7 |
| Parabole + bande étroite (1 rafale) | 35 dB | × 56 | × 25 | × 12 |

Les multiplicateurs utilisent les affaiblissements de l'appli (2 en vue dégagée, 2,5 en bocage, 3,3 en bois). En vue
dégagée ils n'ont plus de sens au-delà de quelques kilomètres (relief, horizon) : retenir l'ordre de grandeur.

**Pourquoi elle convient à ce tag.** La rafale de 0,25 ms coûte 12 µC, comme une trame courte sur un canal, et le
creux de tension est le même (§ 1.2). La PHY codée demandait 190 µC d'affilée. C'est la longue portée que la pile peut
payer.

**Ce qu'on perd.** La rafale ne porte aucune donnée. Le numéro du tag se lit à sa fréquence (un canal par tag, la
radio en a 80 au pas de 1 MHz), l'état « au nid » peut se coder par un second canal. La pile, la température et le
chrono reviennent avec les trames Bluetooth, dès qu'on est à leur portée.

**Ce qu'il faut côté récepteur.** Une radio logicielle qui monte à 2,4 GHz et un petit ordinateur :
- les clés RTL-SDR courantes s'arrêtent vers 1,7 GHz ; le HackRF One couvre 1 MHz à 6 GHz, l'ADALM-Pluto 325 MHz à
  3,8 GHz ; le HackRF d'origine est vendu autour de 300 $ ;
- le Raspberry Pi 5 prévu pour la table d'essai de la station suffit ;
- le programme : une transformée de Fourier glissante et un seuil. Le quartz du tag est donné à ± 10 ppm, soit
  ± 24 kHz à 2,4 GHz : la recherche porte sur une bande de 100 à 200 kHz par tag.

**L'essai avant toute décision** (une demi-journée, les tags et un récepteur de radio logicielle) :
1. un firmware d'essai du tag : trame courte, puis rafale de porteuse ;
2. le programme d'écoute sur le Pi 5 ;
3. tag sur une perche, récepteur du kit et radio logicielle côte à côte sur la même antenne, on s'éloigne : la
   distance où chacun décroche donne le gain réel.

**Ce qui peut réduire le gain** : la finesse de la porteuse de la puce pendant un quart de milliseconde (jamais
caractérisée pour cet usage), les brouilleurs à 2,4 GHz près des habitations, le bruit réel de la radio logicielle.
D'où une fourchette honnête de **15 à 25 dB**, et l'essai.

**La suite, si l'essai est bon** : un récepteur « longue portée » pour la voiture (radio logicielle, petit ordinateur,
antennes du toit par un commutateur) et l'écoute à bande étroite dans la station de rucher, dont le Raspberry Pi et la
tête tournante sont déjà prévus : avec une antenne directive sur la tête, la station relève toute seule la direction
d'un tag, y compris quand le frelon est au nid.

### 2.3 Une antenne à grand gain

- Une **parabole grillagée Wi-Fi de 24 dBi** : faisceau de 10° × 14°, 1,0 m × 0,6 m, 3,5 kg pour le modèle en acier
  de TP-Link ; un modèle en aluminium de 90 × 70 cm est vendu 79,90 € chez WiMo.
- Gain : + 14 dB sur l'antenne directive actuelle (10 dBi supposés, d'après ses 60° d'ouverture) : portée × 2,7 dans
  les bois, × 5 en vue dégagée, et un relèvement bien plus fin (faisceau de 10° au lieu de 60°).
- Emploi : sur un trépied, près de la voiture ou depuis un point haut, branchée sur la prise d'antenne du portatif
  (câble N vers SMA, le plus court possible). Le balayage est lent : faisceau étroit, quelques trames par seconde.
- **Prendre l'aluminium** : la boussole du portatif est sur sa carte, une grille d'acier la fausserait. Refaire
  l'étalonnage de la boussole une fois le portatif fixé à la parabole.
- Elle ne remplace ni le toit (4 directions à la fois en roulant) ni la nacelle du drone (la hauteur).

### 2.4 La hauteur

Lever l'antenne au-dessus des haies compte autant que le gain. La nacelle du drone le fait déjà. Un mât télescopique
de 6 à 8 m avec le récepteur en tête (et non un long câble : 10 m de câble fin perdent une dizaine de décibels à
2,4 GHz) serait l'équivalent au sol, pour les longues écoutes. À essayer seulement si les essais de portée montrent
que le sol est la limite.

## 3. Pour un tag V5

| Idée | Ce qu'elle apporte | Ce qu'elle coûte | Avis |
|---|---|---|---|
| **Câbler le convertisseur de la puce** (bille DCC, deux inductances) | courants radio divisés par 2 : creux de tension deux fois moindre, autonomie doublée (§ 1.5) | deux pièces, quelques milligrammes, de la place sur 15,6 × 8 mm | **à faire en premier** dans un V5 |
| Plus de réserve d'énergie | des rafales plus longues, donc une bande plus étroite | du poids : la pile pèse déjà 70 mg sur 125 | à chiffrer avec le convertisseur |
| Puce plus récente (nRF54L15) | réception à 3,4 mA et émission à 4,8 mA à 0 dBm, +8 dBm au plus en boîtier à billes, mesure de distance Bluetooth intégrée, convertisseur analogique | refaire carte et firmware | pas avant d'avoir mesuré le V4.2 |
| Tag solaire sans pile | 60 mg : c'est ce que pèse la balise des papillons monarques | cellule solaire de cette taille introuvable au détail ; rien dans le noir du nid ; la balise est vendue 200 $ | à suivre, pas à construire |
| Baromètre | la hauteur du nid | voir `ETUDE_BAROMETRE_DISTANCE.md` | inchangé |

## 4. Regardé et écarté

- **LoRa sur le tag** : la meilleure sensibilité, mais des rafales de dizaines à centaines de millisecondes. Avec
  cette pile, c'est exclu (§ 1).
- **Balises VHF classiques** : des nids trouvés jusqu'à 1,33 km du lâcher dans l'étude de référence, mais 0,28 g, plus
  du double du tag.
- **Angle d'arrivée Bluetooth** : déjà écarté pour le toit en novembre.
- **Radar harmonique** : déjà écarté (étude de la station).

## 5. Suggestions pour l'ensemble

1. **Le tag d'abord.** Tout le reste (toit, portatif, nacelle, chrono, station) suppose un tag qui tient sur sa pile.
   Corriger son firmware avant de programmer les premiers.
2. **Mesurer la portée réelle** dès que les tags marchent, avec les essais de terrain de l'appli. Tous les chiffres de
   portée de ce document sont des rapports ; il manque la distance de départ.
3. **Ne rien ajouter aux caméras avant la première saison.** L'étude de la poursuite (`ETUDE_POURSUITE.md`, avec le
   dossier de la station) l'a montré : à 400 m, l'erreur vient de la distance et des détours du frelon, plus de l'image.
4. **Station** : le vrai frein à l'autonomie est l'appât (un à deux jours en viande). Valider le pot à mèche au
   printemps avant de compter sur des semaines sans passage.
5. **Écrire le logiciel de la station cet hiver** sur des images de synthèse, pendant que les pièces arrivent.

## Refaire les calculs

```
cd appli
npx tsx scripts/calc_tag_radio.ts
HYP='{"reste":{"sous 3 V (supposé)":[0.5,0.7]}}' npx tsx scripts/calc_tag_radio.ts   # autre hypothèse sur C20
```

## Sources

- Pile ML414H (capacité, résistance interne, courant de décharge, poids) : https://www.sii.co.jp/cn/me/datasheets/ms-rechargeable/ml414/
- nRF52820, courants d'émission et de réception avec et sans convertisseur (fiches de modules qui reprennent la table
  Nordic) : https://manuals.plus/m/67b2005edbeb8a8af5551fb396fd427bc6112a1d9995dc10e16809a15f9b8bb0 et
  https://www.kagafei.com/jp/products/wireless-modules/bluetooth/File/__icsFiles/afieldfile/2025/12/08/ES2820MA2_DataSheet_V1_3_20240624J.pdf
- nRF52820, sensibilités et puissance : https://infocenter.nordicsemi.com/topic/ps_nrf52820/keyfeatures_html5.html?cp=4_3_0
- Condensateurs céramiques sous tension continue (note Nordic) : https://docs.nordicsemi.com/r/2Lg_vjNdr~1Jhm_V3QaJKQ/nANZT1UP6eq4Wxm0dBHTDA
- Condensateur C20 indiqué dans la nomenclature (Murata GRM188R60J476ME15D) : https://www.lcsc.com/product-detail/C140782.html
- Porteuse non modulée du nRF52 (exemple « Radio test ») : https://docs.nordicsemi.com/r/bundle/nrf5_sdk_v17.0.2/page/nrf_radio_test_example.html
- Appareils de faible portée à 2,4 GHz, 10 mW rayonnés (résumé de la recommandation CEPT 70-03) : https://www.ti.com/document-viewer/lit/html/SWRA670A/GUID-8D4277FB-CDFD-47F2-9EFB-FD6185061046
- Kit du commerce (125 mg, 350 m et 500 m, environ 4 h) : https://www.vespatracker.com/onze-producten
- Balises d'oiseaux à impulsions de 2,5 ms et essais de portée : https://community.motus.org/t/maximum-detection-range-of-lotek-nanotags/813
- Station Motus (clé de radio logicielle et Raspberry Pi) : https://docs.motus.org/sensorgnome/~gitbook/pdf
- HackRF One : https://hackrf.readthedocs.io/en/latest/hackrf_one.html — ADALM-Pluto : https://www.analog.com/PlutoSDR — tour d'horizon et prix : https://www.rtl-sdr.com/roundup-software-defined-radios/
- Parabole grillagée de 24 dBi : https://www.tp-link.com/bd/products/details/tl-ant2424b.html et https://www.wimo.com/fr/18686-24
- nRF54L15 : https://www.nordicsemi.com/Products/nRF54L15
- Balise solaire de 60 mg pour les monarques : https://www.electronicdesign.com/technologies/communications/iot/article/55411068/electronic-design-how-solar-powered-radio-tags-track-monarch-butterfly-migration-to-mexico
- Suivi radio des frelons (balises de 0,28 g, nids jusqu'à 1,33 km) : https://pmc.ncbi.nlm.nih.gov/articles/PMC6123801
