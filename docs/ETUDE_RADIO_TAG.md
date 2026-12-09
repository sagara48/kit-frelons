# Radio et tag : un défaut d'alimentation à corriger, puis les pistes pour la portée

Étude du 5 décembre 2026. Rien n'est mesuré : les courants, la pile et les sensibilités viennent des fiches techniques,
le reste est supposé et écrit comme tel. Les calculs se refont avec `appli/scripts/calc_tag_radio.ts`.

Question de départ : « quelles autres technologies pourraient améliorer l'ensemble, et quelles améliorations ? ».
Pour chiffrer les pistes radio, il a fallu relire le tag de près. Cette relecture a montré un défaut qui passe avant
tout le reste.

## Réponse courte

1. **Corrigé le 6 décembre par le firmware 6.0.0 (§ 1.4) : le firmware 5.0.1 du tag demande à la pile plus qu'elle
   ne peut donner.** La pile ML414H a
   600 Ω de résistance interne : elle ne fournit que 2 mA quand la radio en demande 10 à 30. Ce sont les condensateurs
   qui paient chaque rafale, et ils ont 67 µC de réserve au mieux.
   - Écoute des ordres (30 ms, puis 60 ms en longue portée) : 300 à 600 µC. **Le tag se réinitialise en 2 à 8 ms**,
     dès sa première écoute.
   - Trame longue portée (PHY codée) : 190 µC. **Même effet**, à toutes les puissances.
   - Trame courte sur 3 canaux : elle passe si le condensateur de 47 µF garde sa valeur, pas s'il en perd plus de la
     moitié sous 3 V, ce qui est courant pour cette taille. À vérifier.
   - Autonomie : de l'ordre de 12 heures de vol à pleine puissance avec le firmware 6, pas les 2 jours que l'appli
     estimait (corrigé le 8 décembre : elle fait maintenant le même calcul).
   - Sur le chargeur (3,0 V par 2,2 kΩ), un tag au firmware 5.0.1 ne se serait jamais chargé.

   Sur une alimentation de laboratoire ou sur la platine de programmation, tout marcherait : le défaut n'apparaît
   qu'avec la pile. La carte V4.2 n'est pas à refaire. Le firmware 6.0.0 émet un paquet à la fois et règle sa puissance
   et son écoute sur la tension ; il n'a pas encore tourné sur une carte.
2. **La piste radio qui vaut un essai : l'écoute à bande étroite.** Le tag ajoute à ses trames une rafale de porteuse
   pure d'un quart de milliseconde ; un récepteur de radio logicielle la cherche dans une bande de quelques
   kilohertz au lieu d'un mégahertz. Gain simulé avec le programme d'écoute : 19 dB pour une rafale seule, 24 dB
   quand six rafales confirment le tag, soit une portée multipliée par 4 à 5 dans les bois et 6 à 9 dans le bocage.
   La rafale coûte autant qu'une trame courte et convient à la pile, à l'inverse de la PHY codée. La variante d'essai
   du firmware du tag et le programme d'écoute sont écrits ; il reste l'essai sur le terrain (§ 2.2,
   `ESSAI_BANDE_ETROITE.md`).
3. **Le gain immédiat : une antenne à grand gain.** Une parabole grillagée de 24 dBi à la place de l'antenne
   directive du portatif : + 14 dB, portée × 2,7 à × 5. Le « tour sur place » du portatif a dû être adapté à son
   faisceau étroit (§ 2.3, `PARABOLE_PORTATIF.md`).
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
| Réveil avec la pile Bluetooth : 10 ms de processeur (supposé) | 40 µC | 2,34 V | 2,09 V | 1,94 V | 1,84 V |
| Réveil du firmware 6 : 2 ms de processeur (supposé) | 8 µC | 2,85 V | 2,60 V | 2,45 V | 2,35 V |
| Trame courte, 1 canal (firmware 6) | 12 µC | 2,77 V | 2,52 V | 2,42 V | 2,37 V |
| Écoute des ordres, sonde de 0,5 ms (firmware 6) | 9 µC | 2,83 V | 2,58 V | 2,43 V | 2,33 V |
| Écoute des ordres, 1,0 ms (firmware 6) | 14 µC | 2,74 V | 2,49 V | 2,34 V | 2,24 V |
| Écoute des ordres, 1,5 ms (firmware 6) | 19 µC | 2,65 V | 2,40 V | 2,25 V | 2,15 V |
| Rafale de porteuse de 0,25 ms (variante d'essai) | 12 µC | 2,77 V | 2,52 V | 2,42 V | 2,37 V |
| Calibrage de l'horloge : 17 ms à 0,6 mA (supposé) | 11 µC | 2,84 V | 2,59 V | 2,44 V | 2,34 V |
| Mesure de la pile, une fois par minute | 2 µC | 2,97 V | 2,72 V | 2,57 V | 2,47 V |
| Vérification de la signature d'un ordre | 3 µC | 2,94 V | 2,69 V | 2,54 V | 2,44 V |
| Pour mémoire : 4 ms de processeur (défaut corrigé, § 1.4) | 16 µC | 2,71 V | 2,46 V | 2,31 V | 2,21 V |

**Condensateurs sous tension (22 µF, supposé)**

| Événement | Charge | 3,0 V, +8 dBm | 2,75 V, +8 dBm | 2,6 V, +4 dBm | 2,5 V, 0 dBm |
|---|---|---|---|---|---|
| Trame courte, 3 canaux (firmware 5) | 32 µC | coupé à 2,4 ms | coupé à 2,2 ms | coupé à 2,2 ms | 1,78 V |
| Trame longue portée, PHY codée (firmware 5) | 190 µC | coupé à 1,5 ms | coupé à 1,3 ms | coupé à 1,5 ms | coupé à 2,4 ms |
| Écoute des ordres, 30 ms (firmware 5) | 298 µC | coupé à 3,7 ms | coupé à 2,9 ms | coupé à 2,5 ms | coupé à 2,3 ms |
| Écoute longue portée, 60 ms (firmware 5) | 592 µC | coupé à 3,7 ms | coupé à 2,9 ms | coupé à 2,5 ms | coupé à 2,3 ms |
| Réveil avec la pile Bluetooth : 10 ms de processeur (supposé) | 40 µC | 1,73 V | coupé à 7,6 ms | coupé à 6,2 ms | coupé à 5,4 ms |
| Réveil du firmware 6 : 2 ms de processeur (supposé) | 8 µC | 2,66 V | 2,41 V | 2,26 V | 2,16 V |
| Trame courte, 1 canal (firmware 6) | 12 µC | 2,48 V | 2,23 V | 2,19 V | 2,19 V |
| Écoute des ordres, sonde de 0,5 ms (firmware 6) | 9 µC | 2,61 V | 2,36 V | 2,21 V | 2,11 V |
| Écoute des ordres, 1,0 ms (firmware 6) | 14 µC | 2,41 V | 2,16 V | 2,01 V | 1,91 V |
| Écoute des ordres, 1,5 ms (firmware 6) | 19 µC | 2,22 V | 1,97 V | 1,82 V | 1,72 V |
| Rafale de porteuse de 0,25 ms (variante d'essai) | 12 µC | 2,48 V | 2,23 V | 2,18 V | 2,19 V |
| Calibrage de l'horloge : 17 ms à 0,6 mA (supposé) | 11 µC | 2,73 V | 2,48 V | 2,33 V | 2,23 V |
| Mesure de la pile, une fois par minute | 2 µC | 2,93 V | 2,68 V | 2,53 V | 2,43 V |
| Vérification de la signature d'un ordre | 3 µC | 2,86 V | 2,61 V | 2,46 V | 2,36 V |
| Pour mémoire : 4 ms de processeur (défaut corrigé, § 1.4) | 16 µC | 2,37 V | 2,12 V | 1,97 V | 1,87 V |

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

### 1.4 La correction : le firmware 6.0.0 du tag (carte V4.2 inchangée)

Écrit le 6 décembre 2026 (`firmware/tag`). Il est compilé et sa logique est essayée sur ordinateur, avec une pile
simulée. **Il n'a jamais tourné sur une carte.**

| Point | Firmware 5.0.1 | Firmware 6.0.0 |
|---|---|---|
| Radio | pile Bluetooth de Zephyr | pilotée directement ; le processeur dort pendant l'émission et l'écoute |
| Trame courte | les 3 canaux à la suite, toutes les 500 ms | **un seul canal par émission** : les 3 canaux à 167 ms d'intervalle, même compteur ; les récepteurs voient la même chose qu'avant. Depuis le 9 décembre, le cycle dure 500 à 515 ms selon le numéro du tag (`AMELIORATIONS.md`, § 13.5) |
| Entre deux événements radio | — | 83 ms, le temps que la pile recharge les condensateurs (constante de temps 31 ms) |
| Puissance | selon la tension au repos | part de la tension au repos, baisse d'un cran dès que la tension passe sous 1,9 V **pendant** une émission |
| Longue portée | PHY codée | supprimée ; la rafale à bande étroite existe en variante d'essai (§ 2.2) |
| Écoute des ordres | fenêtres de 30 et 60 ms | une fenêtre de 0,5 à 1,5 ms toutes les 2 s, allongée tant que la tension tient |
| Mode recherche | 10 trames par seconde | 4 trames par seconde sur chaque canal |
| Sur le chargeur | plein régime | un cycle toutes les 5 s, à 0 dBm |
| Horloge | recalée par la pile Bluetooth, à un moment quelconque (15 ms de quartz) | recalée par le firmware toutes les 4 s, à une place fixe du cycle, loin des émissions, tension surveillée |
| Mesures | à un moment quelconque | toutes les 2 s, 83 ms après une trame, jamais dans un cycle d'écoute |
| Réveil | la radio démarre tout de suite | sous 2,3 V, la puce se rendort 2 s avant de démarrer (une fois) |
| Après une coupure d'alimentation | repart à plein régime | repart à 0 dBm, sans écoute ni calibrage la première minute, puis remonte tant que la tension tient ; pile vide (sous 2,0 V) : extinction, sans enchaîner les coupures |
| Pile vide | rien | extinction sous 2,0 V au repos ; le chargeur rallume le tag |

**Les ordres : pas comme je l'avais annoncé.** J'avais proposé que le tag écoute 0,25 ms juste après sa trame et que le
récepteur réponde dans la foulée par une « demande de scan » dont l'adresse porterait l'ordre. Cela ne tient pas :
l'interface Bluetooth des récepteurs ne laisse pas choisir cette adresse ordre par ordre, et un récepteur dont les
demandes restent sans réponse les espace de lui-même. Ce qui est fait à la place :

- le tag ouvre une fenêtre d'écoute courte, sur un canal d'annonce, toutes les 2 s ;
- le toit et le portatif (1.9.0) diffusent l'ordre sur 4 jeux d'annonce de plus, à l'intervalle le plus court permis
  (20 ms) : un paquet toutes les 6 ms sur chaque canal ;
- une fenêtre de 1,5 ms sur cinq reçoit un paquet entier : l'ordre arrive en 9 s en moyenne, 15 s avec une fenêtre de
  1,0 ms (tirage au hasard, `firmware/essais/essai_tag.c`). Le format de l'ordre et sa signature ne changent pas ;
- l'écoute coûte 9 µA, un dixième de la consommation.

**Ce que dit la pile simulée.** Tout ce que le firmware fait tirer à la pile est rejoué sur le modèle du § 1.2 :
trames, écoutes, mesures, calibrage de l'horloge, vérification de la signature d'un ordre. La boucle est fermée : un
creux est rapporté au réglage de la puissance, une alerte à celui de l'écoute ou du calibrage.

- Aucune coupure, de jour comme en mode recherche, pour toute capacité de 12 à 52 µF, toute résistance de pile de 600
  à 1 500 Ω, toute tension de 3,0 à 2,3 V, un calibrage tirant 0,6 ou 1,0 mA, des ordres reçus ou non, un départ
  normal ou après une coupure. Pas davantage sur une décharge entière (3,0 à 2,3 V en 40 min, la résistance de la pile
  montant de 600 à 1 500 Ω). La tension la plus basse vue est de 1,73 V avec 12 µF, 1,84 V avec 15 µF, 2,04 V avec la
  valeur marquée ; la puce se coupe à 1,7 V.
- **L'écoute des ordres dépend de la capacité réelle des condensateurs.** Elle ne s'allonge que si la tension reste
  au-dessus de 2,1 V :

| Capacité réelle | Fenêtre de 1,0 ms tenue jusqu'à | Autrement dit |
|---|---|---|
| 51,7 µF (valeur marquée) | 2,50 V | sur toute la pile |
| 30 µF | 2,55 V | sur toute la pile |
| 22 µF | 2,70 V | sur la moitié haute de la pile |
| 18 µF | 2,85 V | pile presque pleine |
| 15 µF | 2,95 V | pile pleine seulement |
| 12 µF | jamais | pas d'ordres ; les trames passent |

  Un 47 µF en boîtier 0603 peut perdre les deux tiers de sa valeur sous 3 V. C'est le premier chiffre à mesurer
  (§ 1.6) : il dit si les ordres passeront en vol ou seulement en sortie de chargeur.
- **Le calibrage de l'horloge** tient jusqu'à 2,55 V avec la valeur marquée, 2,65 V avec 15 µF. En dessous, le tag
  y renonce : son rythme s'écarte alors de quelques pour cent, ce qui ne gêne que l'écoute à bande étroite (§ 2.2).
  Il n'a lieu ni la nuit au nid ni sur le chargeur.

**Trois défauts trouvés en relisant le firmware contre la documentation de la puce** (corrigés le 6 décembre, avant
toute carte) :

- *Le compteur d'attentes au réveil ne pouvait pas compter.* Il était rangé dans un registre (GPREGRET) que le
  redémarrage par le chien de garde remet à zéro. Une pile restée sous 2,3 V aurait fait attendre le tag sans fin. Le
  témoin est maintenant le registre des causes de redémarrage, que ce redémarrage conserve : une seule attente, puis
  le tag démarre quoi qu'il arrive.
- *Zephyr recalait l'horloge de son côté*, toutes les 4 à 8 s, à un moment quelconque : 15 ms de quartz, qui creusent
  la tension de 0,16 V avec les condensateurs à leur valeur et de 0,27 V s'ils en ont perdu plus de la moitié (§ 1.2).
  Environ une fois sur quatre, ce creux serait tombé sur une émission. Et son pilote de température effaçait le signal
  que la mesure du firmware attendait : 4 ms de processeur éveillé (4 mA) chaque minute, soit 0,3 V de creux, 0,6 V
  avec des condensateurs diminués, et la coupure à mi-pile en dessous de 15 µF. Les deux pilotes ne sont plus compilés
  (la compilation le vérifie) ; le firmware recale lui-même l'horloge, à sa place dans le cycle.
- *La vérification de la signature d'un ordre* (une demi-milliseconde de calcul) suivait immédiatement l'écoute, au
  plus creux de la tension, et se faisait aussi pour les ordres des autres tags. Elle attend maintenant 40 ms, et ne
  se fait que pour un ordre adressé à ce tag et pas encore accusé.

Le comparateur d'alimentation, sur lequel reposent la mesure de la pile et toutes les gardes, ne fonctionne que si
l'horloge rapide tourne (fiche de la puce). C'est le cas partout où le firmware s'en sert : processeur éveillé pour les
mesures, quartz en marche pendant une émission, une écoute ou un calibrage.

**Ce qui change pour les récepteurs** (toit 1.9.0, voies 2.3.0, portatif 1.9.0, publiés le 9 décembre ; nacelle 1.3.0, non publiée) :

- les ordres partent plus serrés (ci-dessus) ; « loin » et « pres » sont refusés tout de suite ;
- ils n'écoutent plus la PHY codée. Avant, ils y passaient la moitié de leur temps, et des minutes entières après 10 s
  sans trame courte : un tag au firmware 6 serait resté invisible jusqu'à une minute en revenant à portée. Ils
  écoutent maintenant le format court en continu, et reçoivent deux fois plus de trames ;
- l'appli ne change pas.

**Sur le chargeur.** Le chargeur donne 3,0 V à travers 2,2 kΩ : la pile se stabilise à la tension où il fournit ce que
le tag consomme. Avec le firmware 5.0.1 (328 µA), cette tension est de 2,28 V : **le tag ne se serait jamais chargé.**
Au rythme de jour du firmware 6 (85 µA), 2,81 V. D'où le ralenti du chargeur : 15 µA, 2,97 V.

**Ce que le firmware 6 ne fait pas** :

- émettre sur un canal fixe, le même pour le tag et les récepteurs. Chaque paquet serait alors écouté, au lieu d'un
  sur trois. Cela demande de fixer aussi le canal des récepteurs : plus tard, après les premières mesures ;
- garder l'état d'une coupure : après un redémarrage, compteur de trames, chrono et mode recherche repartent de zéro.

### 1.5 Consommation et autonomie

| Cas | Jour | Nuit | Autonomie, 11 h de nuit au nid | Autonomie, toujours au jour |
|---|---|---|---|---|
| Firmware 5.0.1 tel qu'écrit, +8 dBm (si la tension tenait) | 328 µA | 230 µA | 4 h | 3 h |
| … dont les seules trames courtes, 2 par seconde sur 3 canaux | 67 µA | 5 µA | 26 h | 15 h |
| **Firmware 6 à +8 dBm** : 6 trames d'un canal par seconde, une écoute toutes les 2 s, un calibrage de l'horloge toutes les 4 s | 85 µA | 9 µA | 20 h | 12 h |
| Firmware 6 à +4 dBm | 68 µA | 7 µA | 25 h | 15 h |
| Firmware 6 à 0 dBm | 54 µA | 7 µA | 31 h | 19 h |
| Variante d'essai à +8 dBm (2 rafales de porteuse par seconde en plus) | 109 µA | 10 µA | 16 h | 9 h |
| Firmware 6 sur un tag V5 avec le convertisseur, +8 dBm | 43 µA | 5 µA | 39 h | 23 h |

- Mode recherche : 151 µA, soit 25 µAh pour 10 minutes (2,5 % de la pile).
- Ces durées supposent 1 mAh. La fiche donne cette capacité pour 5 µA ; à 50 ou 100 µA la pile en rendra moins.
  **Compter une dizaine d'heures de vol à pleine puissance**, à mesurer.
- Le calcul compte 0,8 ms de processeur autour de chaque paquet. Le firmware 6 fait dormir le processeur pendant
  l'émission : la mesure devrait être un peu en dessous.
- L'appli (`calc/autonomie.ts`) estimait 22 µC par trame et 49 h, avec les courants d'une puce à convertisseur et le
  rythme d'un firmware plus ancien. Depuis le 8 décembre 2026 elle reprend les charges et le rythme de ce tableau pour
  le firmware 6 à +8 dBm : 20 h avec 11 h de nuit au nid, 12 h sans. Ces valeurs restent à remplacer par la mesure
  (Paramètres → Consommation des tags).
- Pour comparer : le tag du commerce de même poids annonce environ 4 heures.

### 1.6 À faire dès les premiers tags

1. **Reproduire la pile sur table** : alimentation de laboratoire à 3,0 V, **résistance de 560 à 620 Ω en série**,
   tag sans pile. C'est l'essai qui manque dans `MISE_EN_ROUTE.md`.
2. **Sans oscilloscope** : regarder le compteur de trames du tag sur le portatif ou l'appli. Il repart du début à
   chaque redémarrage. Regarder aussi la puissance annoncée par le tag : si elle descend à +4 ou 0 dBm sur une pile
   pleine, les condensateurs sont plus petits que prévu.
3. **Avec un oscilloscope** : VDD pendant une trame, à +8 dBm. Le creux donne la capacité réelle des condensateurs
   (creux = charge / capacité). Et VDD pendant un calibrage de l'horloge (toutes les 4 s, 83 ms après une trame, une
   quinzaine de millisecondes) : sa durée et son courant ne sont pas dans la fiche de la puce, le firmware suppose
   17 ms et 0,6 mA.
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

**Ce que donne le programme d'écoute** (`outils/bande_etroite`, signaux de synthèse, récepteur de 4 dB de facteur de
bruit, rafales de 0,25 ms toutes les 0,5 s, 120 s par ligne) :

| Niveau reçu | Rafale seule retrouvée | Tag suivi par le cumul |
|---|---|---|
| −116 dBm | 99 % | 100 % |
| −118 dBm | 81 % | 99 % |
| −120 dBm | 28 % | 99 % |
| −122 dBm | 3 % | 88 % |
| −124 dBm | 0 % | 37 % |

- **Rafale seule** : retenue quand elle dépasse le bruit de 13,5 dB. Neuf sur dix sont retrouvées à **−117 dBm**.
- **Cumul** : six rafales plus faibles (9 dB), à la même fréquence et espacées d'un nombre entier de périodes,
  confirment le tag. Neuf fois sur dix à **−122 dBm**, en 2,5 s.
- Fausses alarmes : aucune en 600 s de bruit seul, aucune en 300 s avec 30 bouffées larges par seconde (Wi-Fi,
  Bluetooth) et une raie fixe du récepteur. Dix minutes ne garantissent pas une heure : à suivre sur le terrain.
- À −118 dBm, une porteuse qui glisse de 3 kHz pendant la rafale, un convertisseur 8 bits ou des brouilleurs larges
  ne changent presque rien (78 à 86 % des rafales seules, 96 à 100 % de suivi).

Mon calcul d'avant la simulation donnait −119 dBm pour une rafale seule et −125 dBm avec vingt rafales cumulées : le
programme réel fait 2 à 3 dB de moins bien. Un cumul plus fin (somme des puissances sur la grille du tag) pourrait
reprendre une partie de l'écart.

Référence : une trame courte reçue par un récepteur du kit avec son préampli, −98 dBm (−95 dBm de la fiche, 3 dB de
mieux supposés pour le préampli).

| Levier | Gain | Vue dégagée | Bocage | Bois |
|---|---|---|---|---|
| PHY codée (pour mémoire) | 8 dB | × 2,5 | × 2,1 | × 1,7 |
| Bande étroite, une rafale de 0,25 ms | 19 dB | × 8,9 | × 5,8 | × 3,8 |
| Bande étroite, tag confirmé par 6 rafales en 6 s | 24 dB | × 16 | × 9,1 | × 5,3 |
| Parabole grillagée de 24 dBi | 14 dB | × 5,0 | × 3,6 | × 2,7 |
| Parabole + bande étroite (une rafale) | 33 dB | × 45 | × 21 | × 10 |

Les multiplicateurs utilisent les affaiblissements de l'appli (2 en vue dégagée, 2,5 en bocage, 3,3 en bois). En vue
dégagée ils n'ont plus de sens au-delà de quelques kilomètres (relief, horizon) : retenir l'ordre de grandeur.

**Pourquoi elle convient à ce tag.** La rafale de 0,25 ms coûte 12 µC, comme une trame courte sur un canal, et le
creux de tension est le même (§ 1.2). La PHY codée demandait 190 µC d'affilée. C'est la longue portée que la pile peut
payer.

**Ce qu'on perd.** La rafale ne porte aucune donnée. Le numéro du tag se lit à sa fréquence (un canal par tag, la
radio en a 80 au pas de 1 MHz), l'état « au nid » peut se coder par un second canal. La pile, la température et le
chrono reviennent avec les trames Bluetooth, dès qu'on est à leur portée.

**Ce qu'il faut côté récepteur.** Une radio logicielle qui monte à 2,4 GHz et un petit ordinateur :
- les clés RTL-SDR courantes s'arrêtent vers 1,7 GHz ; l'ADALM-Pluto couvre 325 MHz à 3,8 GHz, le HackRF 1 MHz à
  6 GHz. Le Pluto est conseillé : échantillons de 12 bits, moitié prix du HackRF Pro (`COMMANDE_ESSAI_RADIO.md`) ;
- un portable sous Linux, ou le Raspberry Pi 5 prévu pour la table d'essai de la station ;
- le programme (`outils/bande_etroite`) : une transformée de Fourier glissante et un seuil. Le quartz du tag est donné
  à ± 10 ppm, celui du Pluto à ± 25 ppm, soit ± 86 kHz à 2,4 GHz : la recherche porte sur 200 kHz par tag.

**L'essai avant toute décision** : la variante d'essai du firmware du tag (`firmware/tag`, `rafale.conf`) et le programme d'écoute
(`outils/bande_etroite`) sont prêts. Matériel, installation et déroulement : `ESSAI_BANDE_ETROITE.md`.

**Ce qui peut réduire le gain** : la finesse de la porteuse de la puce pendant un quart de milliseconde (jamais
caractérisée pour cet usage), les brouilleurs à 2,4 GHz près des habitations, le bruit réel de la radio logicielle.
Et, pour le cumul seulement, **l'horloge du tag** : il n'a pas de quartz d'horloge, son oscillateur est recalé toutes
les 4 s. Simulé à −120 dBm : 99 % de suivi avec une horloge régulière, 87 % si chaque recalage la décale de 170 ppm
(écart type), 21 % si elle glisse de 300 ppm par seconde. D'où une fourchette honnête de **12 à 24 dB**, et l'essai.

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
- **Le « tour sur place » du portatif ne convenait pas**, pour deux raisons :
  - il ajustait un lobe de 60° sur un faisceau de 12° : sur la simulation des essais (200 tours), 3,9° d'erreur
    médiane et plus de 12,6° une fois sur dix, moins bien qu'avec l'antenne d'origine (1,7° et 4,4°) ;
  - à la limite de portée, le tag n'est entendu que dans le faisceau, et le tour était refusé comme « incomplet ».
  Le firmware 1.9.0 du portatif a un réglage « antenne » et accepte un tag entendu dans un secteur seulement. Avec
  « parabole » : 0,6° de médiane, 1,6° neuf fois sur dix, pour un tour d'une minute ; à la limite de portée, 0,8° et
  2,2°. La boussole simulée n'a pas de biais : sur le terrain, c'est elle qui limitera. Détails : `PARABOLE_PORTATIF.md`.
- **Prendre l'aluminium** : la boussole du portatif est sur sa carte, une grille d'acier la fausserait. Étalonner la
  boussole avant de fixer le portatif (il faut le tourner dans tous les sens), puis contrôler sur un repère connu.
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
   Le firmware 6.0.0 est écrit pour cela : le premier essai à faire est celui du § 1.6, sur deux ou trois tags.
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
- nRF52820, alimentation (comparateur d'alimentation, inactif quand l'horloge rapide ne tourne pas) :
  https://infocenter.nordicsemi.com/topic/ps_nrf52820/power.html ; ce que chaque redémarrage remet à zéro (même table
  pour toute la famille, lue sur le nRF52811) : https://docs.nordicsemi.com/r/bundle/ps_nrf52811/page/power.html et
  https://devzone.nordicsemi.com/f/nordic-q-a/54465/is-gpregret-preserved-after-watchdog-reset
- nRF52820, horloges (quartz : démarrage et courant ; oscillateur à 32 kHz : ± 5 % sans calibrage, ± 0,05 % calibré
  toutes les 8 s au moins) : https://docs.nordicsemi.com/r/bundle/ps_nrf52820/page/clock.html ; courant de veille :
  https://docs.nordicsemi.com/r/bundle/ps_nrf52820/page/_tmp/nrf52820/autodita/current/parameters.i_sleep.html
- Calibrage de l'horloge et capteur de température par Zephyr (nRF Connect SDK v3.1.0) :
  `drivers/clock_control/nrf_clock_calibration.c`, `drivers/sensor/nordic/temp/temp_nrf5.c`
- Condensateurs céramiques sous tension continue (note Nordic) : https://docs.nordicsemi.com/r/2Lg_vjNdr~1Jhm_V3QaJKQ/nANZT1UP6eq4Wxm0dBHTDA
- Condensateur C20 indiqué dans la nomenclature (Murata GRM188R60J476ME15D) : https://www.lcsc.com/product-detail/C140782.html
- Porteuse non modulée du nRF52 (exemple « Radio test ») : https://docs.nordicsemi.com/r/bundle/nrf5_sdk_v17.0.2/page/nrf_radio_test_example.html
- Appareils de faible portée à 2,4 GHz, 10 mW rayonnés (résumé de la recommandation CEPT 70-03) : https://www.ti.com/document-viewer/lit/html/SWRA670A/GUID-8D4277FB-CDFD-47F2-9EFB-FD6185061046
- Kit du commerce (125 mg, 350 m et 500 m, environ 4 h) : https://www.vespatracker.com/onze-producten
- Balises d'oiseaux à impulsions de 2,5 ms et essais de portée : https://community.motus.org/t/maximum-detection-range-of-lotek-nanotags/813
- Station Motus (clé de radio logicielle et Raspberry Pi) : https://docs.motus.org/sensorgnome/~gitbook/pdf
- HackRF One : https://hackrf.readthedocs.io/en/latest/hackrf_one.html — HackRF Pro : https://greatscottgadgets.com/hackrf/pro — ADALM-Pluto : https://www.analog.com/PlutoSDR — tour d'horizon et prix : https://www.rtl-sdr.com/roundup-software-defined-radios/
- Outils en ligne de commande du Pluto (`iio_attr`, `iio_readdev`) : https://analogdevicesinc.github.io/documentation/software/libiio/cli.html
- Parabole grillagée de 24 dBi : https://www.tp-link.com/bd/products/details/tl-ant2424b.html et https://www.wimo.com/fr/18686-24
- nRF54L15 : https://www.nordicsemi.com/Products/nRF54L15
- Balise solaire de 60 mg pour les monarques : https://www.electronicdesign.com/technologies/communications/iot/article/55411068/electronic-design-how-solar-powered-radio-tags-track-monarch-butterfly-migration-to-mexico
- Suivi radio des frelons (balises de 0,28 g, nids jusqu'à 1,33 km) : https://pmc.ncbi.nlm.nih.gov/articles/PMC6123801
