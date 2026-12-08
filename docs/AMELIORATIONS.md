# Améliorations possibles, élément par élément

Écrit le 8 décembre 2026, à la demande : « as-tu des améliorations sur les différents éléments : toit, portatif, appli… ».
Revue faite sur le dépôt (cuivre des cartes, firmwares, appli, études). **Rien n'a encore tourné sur le vrai matériel** :
les propositions sont donc classées par le moment où elles peuvent se faire, pas par envie de fonctions en plus.

## Réponse courte

1. **Avant de lancer les cartes** : corriger l'USB-C dans le cuivre (deux petits ponts) sur le toit chef, le dos de
   l'écran et, s'il est encore temps, le portatif. La charge marche alors avec un câble USB-C → USB-C dans les deux sens.
2. **Pour ne pas dépendre des tags** : un émetteur d'essai, sur la cinquième carte voie. Il envoie les mêmes trames
   qu'un tag, à une puissance connue, sur une alimentation ordinaire. Toit, portatif et appli peuvent être essayés et
   la portée mesurée dès l'arrivée des cartes, que les tags tiennent ou non sur leur pile.
3. **Portatif** : son GPS reste alimenté quand il est éteint ; à traiter par le firmware si le module accepte une
   mise en veille par commande, sinon par un interrupteur à la prochaine révision.
4. **Appli** : l'autonomie des tags y est estimée à 49 heures, le calcul en donne 10 à 30. À corriger avant la
   première sortie. Pour le reste, ne plus rien ajouter avant un premier essai réel.
5. **Portée**, qui reste la limite : la parabole du portatif (≈ 80 €, firmware prêt) puis l'écoute à bande étroite
   (≈ 240 à 280 € de radio logicielle, essai à faire). Rien de nouveau à ajouter aux études.
6. **Corrigé ce jour dans la documentation** : l'identité des voies se règle par des cavaliers, pas par des soudures.
7. **Firmwares** (revue du code, § 9) : l'écoute des récepteurs est à passer en 1M seul avant les premiers essais avec
   le tag d'essai ; une erreur de la liaison Bluetooth à deux connexions et l'extinction du portatif et du dos de
   l'écran sont à corriger dans le même lot.

## 1. Tant que les cartes ne sont pas lancées : l'USB-C

Constat (`materiel/BROCHAGE.md`, « USB-C ») : sur le connecteur à 16 broches, les résistances sont sur les pastilles 2
et 7. Une seule des deux est une broche CC ; l'autre broche CC (pastille 1 ou 8 selon le sens de lecture) est en l'air.
Avec un câble USB-A → USB-C rien ne se voit. Avec un chargeur USB-C → USB-C, le 5 V n'arrive que dans un sens de la fiche.

Correction possible sans toucher aux pastilles : deux ponts de cuivre, entre les pastilles 1 et 2 et entre les pastilles
7 et 8 (voisines, au pas de 0,5 mm). Chaque broche CC est alors reliée à une résistance, quel que soit le sens. Relevé du
8 décembre dans le cuivre des trois cartes : pastilles 1 et 8 sans aucune liaison, résistances sur 2 et 7, partout.

| Carte | Connecteur | Ce que la correction change |
|---|---|---|
| Portatif | J1 (charge) | charge par un chargeur USB-C dans les deux sens ; c'est la carte où le défaut gênera le plus |
| Toit chef | J1 (alimentation et charge) | même chose |
| Dos de l'écran | J1 (charge) et J2 (sortie vers l'écran, 22 kΩ) | charge dans les deux sens ; l'écran voit les 1,5 A annoncés dans les deux sens |

À la différence des boutons, il s'agit d'ajouter du cuivre : mêmes contrôles (liaisons, écarts, second lecteur Gerber),
et un fichier de plus à faire remplacer par PCBWay. À décider carte par carte, selon l'avancement de la commande.

## 2. Toit (chef et voies)

- **Identité des voies : des cavaliers.** Les cartes commandées portent un connecteur J5 à 2 × 3 broches à la place des
  ponts de soudure du script d'origine : un cavalier de 2,54 mm par bit à 0, rien à souder. Il en faut 8 (3 pour AV,
  2 pour DR, 2 pour AR, 1 pour GA), non fournis avec les cartes. Documentation corrigée (`MISE_EN_ROUTE.md`,
  `BROCHAGE.md`, `protocoles/radio_et_bus.md`, `firmware/README_nrf.md`).
- **Émetteur d'essai sur la cinquième voie.** Cinq cartes voie sont commandées, quatre servent. Un firmware pour la
  cinquième enverrait les trames d'un tag (un numéro réservé, la puissance au choix) par la prise d'antenne du module,
  sans passer par le préampli. Usages : vérifier la chaîne toit → appli et portatif → appli sans tag ; mesurer la portée
  réelle et le diagramme des antennes à puissance connue ; étalonner. Il reste à l'alimenter par son connecteur de bus
  (5 V) : un câble à faire. À écrire.
- **Cap à l'arrêt.** Le firmware du chef sait déjà suivre un gyroscope (MPU-6050 ou LSM6DS3) posé sur le bus des voies
  (`firmware/README_nrf.md`, « Toit : fonctions ajoutées ») ; sans lui, le cap n'existe qu'en roulant. Il manque le
  module (quelques euros) et son câble. À faire après les premiers essais, si les relèvements à l'arrêt comptent.
- **Hauteur** : un mât pour les longues écoutes, seulement si les essais montrent que le sol est la limite
  (`ETUDE_RADIO_TAG.md`, § 2.4).

## 3. Portatif

- **USB-C** : voir § 1.
- **GPS alimenté portatif éteint** (`firmware/README_nrf.md`) : la carte n'a pas de commande d'alimentation du GPS, et
  le firmware ne lui envoie rien avant de s'éteindre. L'accu se vide donc entre deux sorties s'il reste en place.
  Trois réponses, de la moins chère à la plus sûre : sortir l'accu (aujourd'hui) ; mettre le GPS en veille par une
  commande avant l'extinction, si la fiche du module le permet (à lire, non vérifié) ; un transistor sur son
  alimentation à la prochaine révision, comme sur la nacelle.
- **Parabole de 24 dBi** (`PARABOLE_PORTATIF.md`) : ≈ 80 €, portée multipliée par 2,7 à 5 d'après la simulation. Le
  firmware 1.9.0 qui va avec est compilé, pas publié : à publier après un premier essai du portatif.
- **Prises d'antenne** : l'antenne va sur J7 (U.FL) et le module sur J8 (SMA), à l'inverse de la sérigraphie
  (`BROCHAGE.md`). Deux rallonges à prévoir : U.FL → SMA de traversée, IPEX → SMA mâle.
- **À la première mise sous tension** : axes de la boussole, type de l'écran (`firmware/README_nrf.md`).

## 4. Tags

- **Ne pas programmer le firmware 5.0.1 en série** : il demande à la pile plus qu'elle ne peut donner
  (`ETUDE_RADIO_TAG.md`, § 1). Mettre le firmware d'essai (`firmware/tag_essai`) sur les premiers tags.
- **Premier essai à faire** : alimentation de 3,0 V avec 560 à 620 Ω en série, tag sans pile, et regarder si son
  compteur de trames repart de zéro (§ 1.6 de l'étude).
- **Ordres au tag** (recherche, extinction) : à refaire avec une écoute très courte, une fois les premières mesures
  faites. En attendant, l'extinction peut se commander par un geste sur le chargeur.
- **Tag V5** : câbler le convertisseur de la puce (deux inductances), autonomie doublée.

## 5. Appli

- **Autonomie des tags** : `src/calc/autonomie.ts` compte 22 µC par trame et annonce 49 heures ; l'étude en compte 32
  et donne 10 à 30 heures selon la puissance. L'appli promet donc trop, y compris dans « tags à recharger ». À aligner
  sur le calcul dès maintenant, puis sur la mesure.
- **Premier essai réel** : Bluetooth avec le toit et le portatif, mise à jour par Bluetooth, boussole et GPS du
  téléphone n'ont jamais tourné sur le matériel (`appli/LISEZMOI.md`). Le banc d'essai et le journal de mise au point
  sont faits pour cette séance. Aucune fonction nouvelle avant elle : c'est elle qui dira quoi corriger.
- **Émetteur d'essai** (§ 2) : à reconnaître comme un tag d'essai, hors carnet et hors bilan.
- **Menus** : l'appli a une cinquantaine d'écrans. Si certains ne servent pas (bilan pour le GDSA, registre, partage
  entre téléphones), les masquer par un réglage allégerait l'usage sur le terrain. À décider après une saison.

## 6. Écran de la voiture, dos de l'écran, nacelle, chargeur

- **Écran de la voiture** (firmware 3.3.0) : rien à proposer avant les essais.
- **Dos de l'écran** : USB-C, voir § 1.
- **Nacelle** : fichiers d'origine, bouton à contrôler à la réception (`BROCHAGE.md`, « Boutons TS-1102S »).
- **Chargeur** : une place vide et une pile pleine donnent la même tension ; il ne voit pas qu'on retire un tag plein
  (`firmware/README_nrf.md`). Sans gravité.

## 7. Pour une prochaine révision des cartes

Déjà dessiné (`BROCHAGE.md`, « Empreintes corrigées pour les prochaines révisions ») : USB-C, bouton, repères de sens
des LED et des diodes. À ajouter à cette liste :

- portatif : commande d'alimentation du GPS ; prises d'antenne dans l'ordre de la sérigraphie ; boutons moins serrés
  (0,4 mm entre les pattes de deux boutons voisins) ;
- toit chef : gyroscope sur la carte ;
- toutes : pastilles des boutons au bon écartement (elles sont trop rentrées de 0,9 mm).

## 8. Ce qui n'est pas proposé

Aucune fonction nouvelle sur l'appli, l'écran ou le portatif : tout le cahier des charges est écrit, rien n'est essayé.
Rien sur les caméras et la station avant la première saison (`ETUDE_RADIO_TAG.md`, § 5).

## 9. Firmwares : revue du code

Ajouté le 8 décembre 2026, après la précision « je parlais plus en terme de firmware ». Relus en entier : chef, voie,
portatif, nacelle, dos de l'écran, tag 5.0.1, tag d'essai, code commun. Survolés : écran de la voiture, chargeur.
**Aucun firmware n'a été modifié.** Les points sont classés par ce qu'ils changent aux premiers essais.

### 9.1 Réponse courte

1. **Écoute des récepteurs** (toit, portatif, nacelle) : elle a été écrite pour des tags qui émettent en deux formats.
   Le tag d'essai n'émet qu'en 1M. Telle quelle, elle le rend inaudible 60 secondes sur 70 quand on le cherche, et
   en perd sans doute une trame sur deux le reste du temps. À passer en 1M seul avant les premiers essais (§ 9.2).
2. **Liaison Bluetooth commune** au toit, au portatif et au dos de l'écran : avec deux appareils connectés, l'un peut
   recevoir des morceaux de lignes en double (§ 9.3).
3. **Extinction** : le portatif laisse son préampli alimenté, le dos de l'écran laisse son module LoRa en réception
   (§ 9.4).
4. **Toit** : relance d'une voie muette, mise à jour des voies plus sûre, changement de canal au top de synchro,
   réglages protégés à la mise à jour (§ 9.5).
5. **Portatif** : points de relèvement gardés à l'extinction, calcul du nid en marchant limité à 600 m (§ 9.6).
6. **Tag d'essai** : chien de garde, processeur endormi pendant l'émission ; ensuite le canal unique, qui triple les
   trames utiles ou double presque l'autonomie, et les ordres (§ 9.7).
7. **À écrire** : l'émetteur d'essai (§ 2). C'est lui qui permettra de mesurer tout ce qui est calculé ici.

### 9.2 L'écoute des récepteurs

**Ce que fait le code.**

- Tous les récepteurs écoutent « double » : le format 1M et la PHY codée (longue portée). Après 10 s sans trame 1M
  d'un tag, ils n'écoutent plus que la PHY codée pendant 60 s au plus, puis reviennent 10 s en double, et ainsi de
  suite (`firmware/commun/include/ecoute.h`).
- Le tag d'essai (firmware 6, `tag_essai`) n'émet pas en PHY codée, et le 5.0.1 ne doit pas être programmé. Aux
  premiers essais, aucun tag n'émettra donc en PHY codée.
- Le chef fait changer de canal l'omni et les 4 voies ensemble chaque seconde. Une voie applique l'ordre au tour
  suivant de sa boucle principale, qui dure 200 ms : pendant 0 à 200 ms elle écoute encore l'ancien canal
  (`firmware/voie/src/main.c`).

**Ce qui en découle, à coup sûr.** Sans tag en vue, un récepteur passe 60 s sur 70 à n'écouter que la PHY codée. Un tag
d'essai qui arrive à portée pendant ces 60 s n'est entendu qu'à leur fin : 26 s d'attente en moyenne, 60 s au pire. En
voiture à 50 km/h, 60 s font 830 m. Le même trou revient chaque fois qu'un tag en limite de portée n'est plus entendu
pendant 10 s, c'est-à-dire au moment où on le cherche.

**Ce qui en découle, très probablement.** En écoute double, la radio partage son temps entre les deux formats. Les
firmwares demandent pour chacun une fenêtre de 50 ms (60 ms sur les voies) dans un intervalle de 60 ms ; le contrôleur
Nordic raccourcit alors les fenêtres pour que leur somme tienne dans l'intervalle (voir les sources). La répartition
n'est pas documentée. Avec un partage égal, le 1M n'est écouté que la moitié du temps.

- Un récepteur seul manque alors une trame sur deux.
- Sur le toit, chaque voie a sa propre horloge d'écoute : chacune manque sa moitié des trames, pas la même que ses
  voisines. Le relèvement compare des niveaux pris sur des trames différentes. `releve.c` l'avait prévu pour les trames
  longue portée (pas de relèvement en écoute double), pas pour les trames 1M : l'erreur est dans l'écriture d'origine.

**Calcul** (`python3 outils/ecoute_recepteurs.py`, modèle du contrôleur, partage égal supposé, rien de mesuré) :

| Récepteur seul (portatif, nacelle) | Tag | Trames par seconde | Cycles de 500 ms entendus | Trous de plus de 1,2 s par minute |
|---|---|---|---|---|
| Écoute double (aujourd'hui) | 5 | 1,0 | 49 % | 20 |
| Écoute double (aujourd'hui) | 6 | 1,0 | 49 % | 8 |
| 1M seul, fenêtre de 50 ms sur 60 | 6 | 1,65 | 74 % | 0 |
| 1M seul, écoute continue | 5 | 2,0 | 99 % | 0 |
| 1M seul, écoute continue | 6 | 2,0 | 85 % | 0 |
| 1M seul, écoute continue, canal imposé | 6 | 2,0 | 99 % | 0 |
| Canal unique, tag et récepteur (§ 9.7) | — | 6,0 | 100 % | 0 |

| Toit (4 voies sur le même canal pendant 1 s) | Trames entendues par les 4 voies | Secondes où les 4 voies mesurent | … la même trame |
|---|---|---|---|
| Écoute double (aujourd'hui) | 5 % | 38 % | 10 % |
| 1M seul, écoute continue | 82 % | 99 % | 99 % |
| 1M seul, canal changé au top de synchro | 97 % | 100 % | 100 % |

Le tag 6 émet ses trois canaux à 167 ms d'intervalle : un récepteur dont le canal tourne à chaque intervalle en entend
zéro, une ou deux par cycle ; avec un canal imposé, exactement une. Le tour sur place du portatif tient un secteur pour
exploré sans tag après 1,2 s sans trame (`tour.c`) : en écoute double, ces trous arrivent plusieurs fois par minute
avec un tag bien audible.

**Proposition.**

1. Un réglage d'écoute dans chaque récepteur, **1M seul par défaut**, en écoute continue (fenêtre égale à
   l'intervalle). L'écoute double et l'écoute « loin » restent dans le code, derrière ce réglage, pour un futur tag à
   PHY codée.
2. Toit : une commande de bus « 1M seul » pour les voies (version 5 du protocole du bus ; avec une voie plus
   ancienne, le chef le signale et garde le fonctionnement actuel). Les voies appliquent le changement de canal à
   l'impulsion de synchro, plus au tour de boucle suivant. La lecture du rapport longue portée de chaque voie à chaque
   fenêtre devient inutile : le bus passe d'environ 64 ms à 32 ms d'occupation par fenêtre de 200 ms.
3. Portatif et nacelle : un canal imposé, changé toutes les quelques secondes comme sur le toit.
4. Rien ne change dans les lignes échangées avec l'appli (`appli/src/proto/`). `docs/protocoles/radio_et_bus.md`
   (sections 1 et 3) est à mettre à jour en même temps.

**L'essai qui tranche**, cinq minutes dès les premières cartes : un émetteur au rythme connu (émetteur d'essai, ou tag
sur alimentation de laboratoire), le portatif en mode brut, et on compte les numéros de trame reçus dans chaque écoute.

### 9.3 Liaison Bluetooth commune (`firmware/commun/src/lien.c`)

Les lignes partent par paquets vers toutes les connexions autorisées, deux au plus (l'appli et l'écran de la voiture).
Quand l'envoi échoue sur l'une faute de tampon, **le paquet entier est renvoyé à toutes**, y compris à celle qui
l'avait reçu. Cette dernière reçoit alors le même morceau deux fois, et le morceau ne commence ni ne finit sur une
ligne : des lignes coupées et répétées arrivent à l'appli ou à l'écran.

- Quand : les tampons sont pleins pendant les envois en rafale, c'est-à-dire la relecture de la boîte noire du toit
  et le renvoi des points du portatif à la connexion. Au rythme normal d'une ligne par seconde et par tag, le cas est
  rare.
- Correction : retenir, pour le paquet en cours, les connexions déjà servies, et ne réessayer que les autres ; sauter
  une connexion qui n'avance plus depuis 2 s au lieu de bloquer l'autre.
- La boucle d'envoi peut être sortie dans une fonction sans Bluetooth pour être essayée sur ordinateur, comme le
  reste (`firmware/essais`).

### 9.4 Extinction

**Portatif** (`rx_v2/src/io.c`, `eteindre()`).

- **Préampli.** Il est alimenté par P0.09 (`materiel/BROCHAGE.md`), et une sortie garde son état quand la puce
  s'éteint. Sans tag entendu, le portatif se remet en voie préampli : c'est donc le cas habituel à l'extinction. Le
  préampli (SKY65405-21) consomme 12 mA en marche. Mettre la voie directe avant d'éteindre.
- **Réglages.** Leur écriture est différée de 5 s (`config.c`) : un réglage changé dans les 5 secondes qui précèdent
  l'extinction est perdu (tag suivi, voiture notée). Les écrire avant d'éteindre.
- **Écran et boussole.** L'écran reçoit « affichage éteint », pas la commande de sommeil ; la boussole reste en mesure
  continue à 50 Hz. Les endormir avant d'éteindre. Gain à mesurer.
- **GPS** : toujours alimenté (§ 3). Une fois le reste corrigé, il reste le seul poste à l'arrêt.

**Dos de l'écran** (`sol/src/main.c`). La réception LoRa tourne dans son propre fil, presque sans interruption.
L'extinction part du fil principal sans l'arrêter : le module reste en réception, sa commande d'antenne à l'état
haut. Arrêter le fil de réception et laisser le pilote remettre le module en sommeil avant d'éteindre.

**Nacelle** : l'extinction part entre deux échanges, module LoRa déjà en sommeil et GPS coupé. Rien à changer.

Ces consommations à l'arrêt sont lues dans le code et les fiches, pas mesurées : un ampèremètre sur l'accu, appareil
éteint, les confirme en une minute.

### 9.5 Toit (chef et voies)

- **Voie muette.** Après 5 lectures ratées (1 s), le chef marque la voie absente et continue sans elle
  (`chef/src/voies.c`). Il ne tente rien : la ligne de remise à zéro des voies ne sert qu'au démarrage, et le bus n'est
  jamais dégagé. Proposition : dégager le bus au démarrage et après 5 échecs sur toutes les voies ; si une voie ne
  répond plus depuis 10 s, impulsion de remise à zéro (la ligne est commune : les 4 voies redémarrent ensemble), une
  fois toutes les 5 minutes au plus, avec une ligne `E` vers l'appli.
- **Mise à jour d'une voie.** La voie confirme sa nouvelle image dès le démarrage, avant tout échange avec le chef et
  sans vérifier que le Bluetooth a démarré (`voie/src/main.c`). Une image dont le bus ne marcherait pas serait gardée,
  et la voie ne pourrait plus recevoir l'ordre de mise à jour : il faudrait la sonde. Proposition : confirmer l'image à
  la première commande valide du chef, Bluetooth démarré ; sinon le chargeur de démarrage revient à l'ancienne image
  au redémarrage suivant.
- **Changement de canal au top de synchro** : § 9.2.
- **Réglages du chef.** Ils ne sont relus que si leur taille est celle de la structure (`chef/src/config.c`). Le
  portatif a une garde à la compilation qui interdit de changer cette taille par mégarde ; le chef n'en a pas. Un champ
  ajouté effacerait orientation, gains, diagramme mesuré et code du kit à la mise à jour. Ajouter la même garde.
- **Étalonnage.** `calib_mesure()` prend la position et la route du moment, alors que `releve.c` vient de calculer
  celles de l'instant de la mesure : jusqu'à 0,7 s d'écart, soit quelques degrés de bruit quand la voiture tourne autour
  du tag. Lui passer les valeurs déjà calculées. `calib_fin()` essaie ses réglages dans les réglages en service pendant
  que les relèvements continuent : pendant les quelques secondes du calcul, des relèvements peuvent partir avec des
  réglages d'essai. Calculer sur une copie.

### 9.6 Portatif

- **Écoute** : § 9.2. **Extinction** : § 9.4.
- **Points gardés.** Les 16 points de relèvement, les 20 derniers tours et les 2 000 points de marche sont en mémoire
  vive (`tour.c`, `carte.c`) : une extinction entre deux points, un changement d'accu ou un redémarrage les efface. La
  mémoire flash de la carte (W25Q32) n'est pas utilisée par ce firmware. Proposition : points de relèvement dans les
  réglages (quelques centaines d'octets), points de marche non encore envoyés à l'appli dans la flash.
- **Nid en marchant.** La grille fait 61 × 61 cases de 20 m, centrée sur la première mesure, soit 600 m de chaque
  côté, et n'est jamais recentrée (`est.c`). Si le nid est à plus de 600 m du point de départ, le calcul bute sur le
  bord et ne valide jamais. Proposition : garder les mesures (une toutes les 2 s au plus) et reconstruire la grille
  autour du meilleur point quand il approche du bord.
- **Parabole.** Avec le réglage « parabole », `est.c` garde le modèle de l'antenne directive (12 dB entre l'avant et
  l'arrière). La parabole sert en point fixe (`PARABOLE_PORTATIF.md`) : suspendre le calcul en marchant tant qu'elle
  est choisie.

### 9.7 Tags

Firmware d'essai (`tag_essai`, 0.1.0), le seul à programmer pour l'instant.

- **Chien de garde.** Il est mis en pause pendant le sommeil, or le tag dort plus de 99 % du temps : il ne compte
  presque jamais. Un tag qui ne se réveillerait plus resterait muet jusqu'à la fin de sa pile. Le laisser compter
  pendant le sommeil : la boucle le recharge toutes les 500 ms pour un délai de 10 s.
- **Processeur éveillé pendant chaque émission** (attentes actives). C'est le premier poste à réduire d'après l'étude
  (`ETUDE_RADIO_TAG.md`, § 1.5) : enchaîner le quartz, la radio et l'arrêt par les liaisons matérielles de la puce,
  processeur endormi.
- **Même cycle pour tous les tags**, 500 ms exactement, sans le retard aléatoire que le Bluetooth ajoute d'habitude.
  Deux tags dont les émissions se rattrapent émettent ensemble pendant quelques secondes, sur les trois canaux et sur
  la rafale ; à niveaux voisins, les deux sont perdus pendant ce temps. À traiter si plusieurs tags sont suivis
  ensemble : un cycle légèrement différent selon le numéro du tag, connu du détecteur à bande étroite.
- **Canal unique** (déjà noté « plus tard » dans l'étude, § 1.4). Un récepteur n'écoute qu'un canal à la fois : deux
  paquets sur trois ne lui servent pas. Avec un seul canal, le même pour les tags et les récepteurs : 6 trames utiles
  par seconde au lieu de 2 à pile égale, ou le même suivi avec le tiers des trames, donc une autonomie presque
  doublée. Demande le tag et tous les récepteurs ; côté récepteurs, la commande de canal existe déjà (toit).
- **Ordres** (recherche, extinction) : à refaire avec une écoute très courte après une trame (§ 1.4 de l'étude).

Firmware 5.0.1 : inchangé, à ne pas programmer.

### 9.8 Nacelle et dos de l'écran

- **Extinction du dos de l'écran** : § 9.4.
- **Puissance des accusés.** La nacelle émet à 22 dBm, le dos de l'écran accuse réception à 14 dBm. La nacelle perd
  donc les accusés 8 dB avant que le sol ne perde ses trames ; sans accusé depuis 6 s elle passe en SF9, une position
  toutes les 2 s au lieu de 500 ms, alors que le sol la recevait encore. À essayer : accusés à 22 dBm (une dizaine de
  millisecondes toutes les 500 ms).
- **Temps d'émission.** Pendant un rattrapage, la nacelle émet jusqu'à trois trames par cycle, soit 8 à 13 % du temps
  selon le nombre de tags (calcul sur les 14 à 22 ms par trame de `radio_et_bus.md`). Le firmware ne compte pas son
  temps d'émission : un compteur borné tiendrait à coup sûr la limite de 10 % annoncée dans `air.h`.
- **Écoute des tags par la nacelle** : § 9.2.

### 9.9 Écran de la voiture, chargeur, appli

- **Écran** (survol) : retour à l'ancienne version si la nouvelle plante, chien de garde, état gardé sur la carte SD.
  Rien à proposer. Il profite de la correction du § 9.3.
- **Chargeur** : rien de nouveau (§ 6).
- **Appli** : rien dans les protocoles. À suivre quand les firmwares changeront : les versions attendues
  (`src/calc/versions.ts`) et, si le réglage d'écoute doit se voir, un écran pour lui. L'autonomie des tags : § 5.

### 9.10 Ordre proposé

1. **Avant les premiers essais** : écoute 1M seule avec canal imposé (§ 9.2), doublons de la liaison (§ 9.3),
   extinction du portatif et du dos de l'écran (§ 9.4). Firmwares touchés : chef, voie, portatif, nacelle, dos de
   l'écran. Essais sur ordinateur à compléter pour l'écoute et la boucle d'envoi.
2. **L'outil de mesure** : l'émetteur d'essai sur la cinquième voie (§ 2).
3. **Après un premier essai** : toit (voie muette, confirmation de l'image, garde des réglages, étalonnage), points
   gardés du portatif, chien de garde du tag.
4. **Ensuite, pour la portée et l'autonomie** : canal unique, processeur du tag endormi pendant l'émission, ordres.

### 9.11 Ce qui est vérifié, ce qui ne l'est pas

- **Lu dans le code** : la suite des écoutes (10 s, 60 s), le renvoi du paquet à toutes les connexions, l'extinction du
  portatif et du dos de l'écran, la confirmation de l'image des voies, l'absence de relance des voies, la taille des
  grilles et des mémoires, le chien de garde du tag.
- **Calculé sur un modèle** : les deux tableaux du § 9.2. Le partage égal du temps radio entre les deux formats est
  une hypothèse ; le sens du résultat n'en dépend pas, puisque tout ce qui va à la PHY codée est pris au 1M.
- **À mesurer** : la part réelle des trames reçues dans chaque écoute, les consommations à l'arrêt.
- **Rien n'est écrit** : aucune de ces corrections n'est codée, compilée ni essayée.

### 9.12 Sources

- Contrôleur Bluetooth Nordic, journal des changements (SDK 2.7.0 : les fenêtres d'écoute sont raccourcies pour que
  leur somme tienne dans l'intervalle) : https://github.com/nrfconnect/sdk-nrfxlib/blob/v3.1.0/softdevice_controller/CHANGELOG.rst
- Contrôleur Bluetooth Nordic, ordonnancement de l'écoute (une plage d'écoute par format) :
  https://nrfconnectdocs.nordicsemi.com/ncs/latest/nrfxlib/softdevice_controller/doc/scheduling.html
- Forum Nordic, écoute du 1M et de la PHY codée ensemble (chaque fenêtre sous la moitié de l'intervalle) :
  https://devzone.nordicsemi.com/f/nordic-q-a/106691/scanning-on-coded-phy-and-1m-simultaneously
- Préampli SKY65405-21 (12 mA en marche, mode arrêt) : https://www.skyworksinc.com/Products/Amplifiers/SKY65405-21
