# Améliorations possibles, élément par élément

Écrit le 8 décembre 2026, à la demande : « as-tu des améliorations sur les différents éléments : toit, portatif, appli… ».
Revue faite sur le dépôt (cuivre des cartes, firmwares, appli, études). **Rien n'a encore tourné sur le vrai matériel** :
les propositions sont donc classées par le moment où elles peuvent se faire, pas par envie de fonctions en plus.

## Réponse courte

1. **Avant de lancer les cartes** : corriger l'USB-C dans le cuivre (deux petits ponts) sur le toit chef, le dos de
   l'écran et, s'il est encore temps, le portatif. La charge marche alors avec un câble USB-C → USB-C dans les deux sens.
2. **Pour ne pas dépendre des tags** : un émetteur d'essai, sur la cinquième carte voie. Il envoie les mêmes trames
   qu'un tag, à une puissance connue, sur une alimentation ordinaire. Toit, portatif et appli peuvent être essayés et
   la portée mesurée dès l'arrivée des cartes, que les tags tiennent ou non sur leur pile. **Son firmware est écrit** (§ 2).
3. **Portatif** : son GPS reste alimenté quand il est éteint ; à traiter par le firmware si le module accepte une
   mise en veille par commande, sinon par un interrupteur à la prochaine révision.
4. **Appli** : l'autonomie des tags y était estimée à 49 heures, le calcul en donne 10 à 30. **Corrigé le 8 décembre**
   (§ 5). Pour le reste, ne plus rien ajouter avant un premier essai réel.
5. **Portée**, qui reste la limite : la parabole du portatif (≈ 80 €, firmware prêt) puis l'écoute à bande étroite
   (≈ 240 à 280 € de radio logicielle, essai à faire). Rien de nouveau à ajouter aux études.
6. **Corrigé ce jour dans la documentation** : l'identité des voies se règle par des cavaliers, pas par des soudures.
7. **Firmwares** (revue du code, § 9) : une erreur de la liaison Bluetooth à deux connexions, l'extinction du portatif
   et du dos de l'écran, et le changement de canal du toit à l'impulsion de synchro. **Ces points sont codés** (toit
   1.9.0, voies 2.3.0, portatif 1.9.0, dos de l'écran 1.3.0 ; compilés, essayés sur ordinateur, non publiés ce jour-là).
   L'écoute des récepteurs en 1M seul, que la revue demandait aussi, était déjà faite avec le tag 6.0.0 (§ 9, « État »).
8. **Suite du 8 décembre**, dans les mêmes versions :
   - tag 6.0.0 relu en entier, trois corrections (§ 10) ;
   - toit : une voie muette ou un bus bloqué fait relancer les voies, et une voie ne garde une nouvelle image qu'après
     avoir échangé avec le chef. En chemin, un défaut des voies publiées : au-delà de 8 tags entendus ensemble, le bus
     des voies se bloquait (§ 11) ;
   - portatif : les points de relèvement survivent à une extinction, et le nid en marchant est trouvé même à plus de
     600 m du départ (§ 12).
9. **Le 9 décembre**, six points de plus (§ 13), toujours dans les mêmes versions :
   - le plan de mémoire des firmwares est figé ;
   - chef et portatif ne gardent une nouvelle image qu'une fois l'appli reconnectée ;
   - portatif : loin du nid, le nid estimé n'est plus tiré vers le marcheur (8 m d'écart au lieu de 71 à l'arrivée,
     sur les marches simulées) ;
   - toit : étalonnage calculé avec la position de l'instant de la mesure, sur une copie des réglages ;
   - tags : un cycle par numéro, pour que deux tags ne se brouillent pas pendant des secondes ; le canal unique
     existe en variante d'essai ;
   - nacelle et dos de l'écran : accusés à pleine puissance, temps d'émission tenu sous 10 %.

   Toit 1.9.0, voies 2.3.0, portatif 1.9.0 et tag 6.0.0 sont publiés ce jour-là, avec ces six points ; la nacelle et
   le dos de l'écran 1.3.0 aussi, un peu plus tard dans la journée.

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
- **Émetteur d'essai sur la cinquième voie.** Cinq cartes voie sont commandées, quatre servent. La cinquième devient un
  tag de référence : les trames d'un tag au firmware 6, à puissance connue, par la prise d'antenne du module, sans
  passer par le préampli. Usages : vérifier la chaîne toit → appli et portatif → appli sans tag ; mesurer la portée
  réelle et le diagramme des antennes ; essayer les ordres ; étalonner. **Écrit le 8 décembre 2026**
  (`firmware/emetteur`, 1.0.0) : puissance de +8 à −20 dBm par les cavaliers, scénario « nid », écoute des ordres comme
  un tag. Compilé, essayé sur ordinateur pour ses réglages, jamais sur carte. Il reste le câble d'alimentation à faire
  (5 V sur le connecteur de bus) et une antenne à prise IPEX. Mode d'emploi : `MISE_EN_ROUTE.md`.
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
  firmware 1.9.0 qui va avec est publié depuis le 9 décembre, sans avoir tourné sur une carte.
- **Prises d'antenne** : l'antenne va sur J7 (U.FL) et le module sur J8 (SMA), à l'inverse de la sérigraphie
  (`BROCHAGE.md`). Deux rallonges à prévoir : U.FL → SMA de traversée, IPEX → SMA mâle.
- **À la première mise sous tension** : axes de la boussole, type de l'écran (`firmware/README_nrf.md`).

## 4. Tags

- **Ne pas programmer le firmware 5.0.1** : il demande à la pile plus qu'elle ne peut donner
  (`ETUDE_RADIO_TAG.md`, § 1). Mettre le firmware 6.0.0 (`firmware/tag`), écrit le 6 décembre pour cela : un paquet à
  la fois, puissance et écoute réglées sur la tension. Il n'a pas encore tourné sur une carte.
- **Premier essai à faire** : alimentation de 3,0 V avec 560 à 620 Ω en série, tag sans pile, et regarder si son
  compteur de trames repart de zéro (§ 1.6 de l'étude).
- **Ordres au tag** (recherche, extinction) : refaits dans le firmware 6.0.0, avec une écoute de 0,5 à 1,5 ms toutes
  les 2 s. Il faut un toit ou un portatif en 1.9.0, qui diffusent l'ordre assez serré. À essayer sur carte.
- **Tag V5** : câbler le convertisseur de la puce (deux inductances), autonomie doublée.

## 5. Appli

- **Autonomie des tags** : `src/calc/autonomie.ts` comptait 22 µC par trame et annonçait 49 heures ; l'étude en compte
  32 pour le firmware 5 et donne 10 à 30 heures selon la puissance. L'appli promettait donc trop, y compris dans
  « tags à recharger ». **Fait le 8 décembre** : elle calcule avec le rythme et les charges du firmware 6 (85 µA de
  jour, 9 µA la nuit), et annonce 20 h avec 11 h de nuit au nid, 12 h sans. À remplacer par la mesure dès qu'il y en a
  une.
- **Longue portée** (trouvé le 8 décembre) : l'appli demandait encore seule l'ordre « loin » dès que le signal du tag
  suivi faiblissait, et montrait le bouton « Longue portée + ». Le firmware 6 n'a plus de longue portée, et un toit ou
  un portatif en 1.9.0 refuse cet ordre d'office. **Fait** : l'ordre et son automatisme n'apparaissent plus (réglage
  expert pour des tags des firmwares 4 et 5).
- **Versions attendues** (`src/calc/versions.ts`) : toit et portatif 1.8.0. À passer à 1.9.0 le jour où ces versions
  sont publiées, pas avant : l'appli proposerait une mise à jour qui n'existe pas encore. **Fait le 9 décembre**, à la
  publication (§ 13.7).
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
portatif, nacelle, dos de l'écran, tag 5.0.1, tag d'essai 0.1.0, code commun. Survolés : écran de la voiture, chargeur.
Les points sont classés par ce qu'ils changent aux premiers essais.

**État.** La revue a été écrite sans rien modifier. Les points 1 à 3 (§ 9.2 à 9.4) ont ensuite été codés le même jour,
à la demande : chaque paragraphe dit ce qui a été fait et ce qui s'est écarté de la proposition. Le soir même ont
suivi l'émetteur d'essai (§ 2), la relecture du tag 6.0.0 (§ 10), la voie muette et l'image des voies (§ 11), les
points gardés et le nid en marchant du portatif (§ 12). Le 9 décembre : l'étalonnage du toit, le cycle des tags, la
nacelle et le dos de l'écran, avec trois points venus après la revue (§ 13). Ce qui reste : § 9.11. Résumé des
versions : `firmware/README_nrf.md`.

**Corrigé le même jour, à la fusion.** La revue et le code ont été écrits sur une branche partie avant le travail du
6 décembre sur le tag (`ETUDE_RADIO_TAG.md`, § 1.4), que la branche principale avait déjà reçu. Ce travail contenait
une partie de ce que la revue demande :

- les récepteurs en 1M seul, par un choix fait à la compilation (`ECOUTE_CODEE` dans `commun/include/ecoute.h`) ;
- le firmware 6.0.0 du tag à la place du tag d'essai, avec les ordres, le chien de garde et le processeur endormi
  pendant l'émission.

Là où les deux se recouvraient, c'est ce travail qui est gardé. Le réglage d'écoute écrit pour la revue (commande
`ecoute`, entrée du menu du portatif, commande de bus 0x18) faisait double emploi : il est retiré. Les paragraphes qui
suivent sont corrigés en conséquence, et le § 9.7 a été relu contre le firmware 6.0.0.

### 9.1 Réponse courte

1. **Écoute des récepteurs** (toit, portatif, nacelle) : celle des versions publiées a été écrite pour des tags qui
   émettent en deux formats. Le tag au firmware 6 n'émet qu'en 1M. Telle quelle, elle le rend inaudible 60 secondes
   sur 70 quand on le cherche, et en perd sans doute une trame sur deux le reste du temps (§ 9.2). **Le passage en 1M
   seul était déjà fait** sur la branche principale ; la revue y ajoute le changement de canal du toit à l'impulsion
   de synchro. **Fait.**
2. **Liaison Bluetooth commune** au toit, au portatif et au dos de l'écran : avec deux appareils connectés, l'un peut
   recevoir des morceaux de lignes en double (§ 9.3). **Fait.**
3. **Extinction** : le portatif laisse son préampli alimenté, le dos de l'écran laisse son module LoRa en réception
   (§ 9.4). **Fait.**
4. **Toit** : relance d'une voie muette, mise à jour des voies plus sûre, changement de canal au top de synchro,
   réglages protégés à la mise à jour (§ 9.5). **Fait** (les deux premiers : § 11).
5. **Portatif** : points de relèvement gardés à l'extinction, calcul du nid en marchant limité à 600 m (§ 9.6).
   **Fait** (§ 12).
6. **Tag** : le firmware 6.0.0 a déjà le chien de garde, le processeur endormi pendant l'émission et les ordres.
   Restaient le canal unique, qui triple les trames utiles ou double presque l'autonomie, et le rythme identique de
   tous les tags (§ 9.7). **Le 9 décembre** : un cycle par numéro de tag, et le canal unique en variante d'essai
   (§ 13.5).
7. **L'émetteur d'essai** (§ 2) : écrit le 8 décembre. C'est lui qui permettra de mesurer tout ce qui est calculé ici.

### 9.2 L'écoute des récepteurs

**Ce que faisait le code** (versions publiées : toit 1.8.0, voies 2.2.0, portatif 1.8.0, nacelle 1.2.0).

- Tous les récepteurs écoutent « double » : le format 1M et la PHY codée (longue portée). Après 10 s sans trame 1M
  d'un tag, ils n'écoutent plus que la PHY codée pendant 60 s au plus, puis reviennent 10 s en double, et ainsi de
  suite (`firmware/commun/include/ecoute.h`).
- Le tag au firmware 6 n'émet pas en PHY codée, et le 5.0.1 ne doit pas être programmé. Aux premiers essais, aucun
  tag n'émettra donc en PHY codée.
- Le chef fait changer de canal l'omni et les 4 voies ensemble chaque seconde. Une voie applique l'ordre au tour
  suivant de sa boucle principale, qui dure 200 ms : pendant 0 à 200 ms elle écoute encore l'ancien canal
  (`firmware/voie/src/main.c`).

**Ce qui en découle, à coup sûr.** Sans tag en vue, un récepteur passe 60 s sur 70 à n'écouter que la PHY codée. Un tag
au firmware 6 qui arrive à portée pendant ces 60 s n'est entendu qu'à leur fin : 26 s d'attente en moyenne, 60 s au pire. En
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
| Écoute double (versions publiées) | 5 | 1,0 | 49 % | 20 |
| Écoute double (versions publiées) | 6 | 1,0 | 49 % | 8 |
| 1M seul, fenêtre de 50 ms sur 60 | 6 | 1,65 | 74 % | 0 |
| **1M seul, écoute continue (portatif 1.9.0, nacelle 1.3.0)** | 5 | 2,0 | 99 % | 0 |
| **1M seul, écoute continue (portatif 1.9.0, nacelle 1.3.0)** | 6 | 2,0 | 85 % | 0 |
| 1M seul, canal imposé, changé chaque seconde | 6 | 2,0 | 88 % | 0 |
| 1M seul, canal imposé, changé toutes les 10 s | 6 | 2,0 | 98 % | 0 |
| Canal unique, tag et récepteur (§ 9.7) | — | 6,0 | 100 % | 0 |

| Toit (4 voies sur le même canal pendant 1 s) | Trames entendues par les 4 voies | Secondes où les 4 voies mesurent | … la même trame |
|---|---|---|---|
| Écoute double (toit 1.8.0, voies 2.2.0) | 5 % | 38 % | 10 % |
| 1M seul, canal changé au tour de boucle des voies | 82 % | 99 % | 99 % |
| **1M seul, canal changé au top de synchro (toit 1.9.0, voies 2.3.0)** | 97 % | 100 % | 100 % |

Le tag 6 émet ses trois canaux à 167 ms d'intervalle. Un récepteur dont le canal change à chaque intervalle d'écoute en
entend zéro, une ou deux par cycle : deux trames par seconde en moyenne, 85 % des cycles, jamais plus de 0,85 s sans
trame. Le tour sur place du portatif tient un secteur pour exploré sans tag après 1,2 s sans trame (`tour.c`) : en
écoute double, ces trous arrivent plusieurs fois par minute avec un tag bien audible ; en 1M seul, plus du tout.

**Ce qui a été fait.**

1. **1M seul : déjà fait sur la branche principale** le 6 décembre, avec le tag 6.0.0. `ECOUTE_CODEE` vaut 0 dans
   `commun/include/ecoute.h` : le toit, le portatif et la nacelle écoutent le 1M en continu (fenêtre égale à
   l'intervalle). L'écoute double et l'écoute « loin » restent dans le code, pour un futur tag à PHY codée : elles
   reviennent en compilant avec `ECOUTE_CODEE` à 1. Le réglage par commande écrit pour cette revue donnait la même
   chose par un autre chemin ; il est retiré.
2. **Ajouté par la revue, sur le toit.** Les voies appliquent canal et format à l'impulsion de synchro suivante
   (protocole 5 du bus), l'omni du chef au même instant ; avant, chaque voie changeait à son tour, dans les 200 ms. Le
   chef ne lit plus les rapports longue portée : le bus passe d'environ 64 ms à 32 ms d'occupation par fenêtre de
   200 ms. Avec une voie restée en 2.2.0, le toit marche, cette voie reste en écoute double et le chef le dit à
   l'appli (« voie … à mettre à jour »).
3. **Écart avec la proposition** : pas de canal imposé sur le portatif et la nacelle. Le calcul refait avec ce que ferait
   vraiment le firmware (canal changé chaque seconde, comme sur le toit) donne 88 % des cycles entendus contre 85 %
   sans rien imposer : presque rien, pour une relance de l'écoute chaque seconde. Le tour sur place y perdrait même un
   peu, car un canal différent à chaque trame moyenne mieux les reflets d'une direction à l'autre. Sur le toit, le canal
   commun reste indispensable : c'est lui qui fait mesurer la même trame aux 5 antennes.
4. Lignes échangées avec l'appli : aucune ne change. Une seule est nouvelle, `K,ERR,voie … a mettre a jour`, que
   l'appli affiche déjà comme un message du toit ; le contrôle automatique des protocoles passe sans la modifier.
   `docs/protocoles/radio_et_bus.md` est à jour (sections 1 et 3).

**L'essai qui tranche**, cinq minutes dès les premières cartes : un émetteur au rythme connu (tag au firmware 6, ou
émetteur d'essai), choisi comme tag suivi, le portatif en mode brut, et on compte les lignes reçues par minute. Le
calcul en attend environ 120 avec un portatif 1.9.0 et environ 60 avec un 1.8.0 (écoute double). Compter les lignes,
pas les numéros manquants : avec ce tag, un cycle sur sept environ n'est pas entendu et un autre l'est deux fois, sans
que rien soit perdu.

### 9.3 Liaison Bluetooth commune (`firmware/commun/src/lien.c`)

Les lignes partent par paquets vers toutes les connexions autorisées, deux au plus (l'appli et l'écran de la voiture).
Quand l'envoi échoue sur l'une faute de tampon, **le paquet entier est renvoyé à toutes**, y compris à celle qui
l'avait reçu. Cette dernière reçoit alors le même morceau deux fois, et le morceau ne commence ni ne finit sur une
ligne : des lignes coupées et répétées arrivent à l'appli ou à l'écran.

- Quand : les tampons sont pleins pendant les envois en rafale, c'est-à-dire la relecture de la boîte noire du toit
  et le renvoi des points du portatif à la connexion. Au rythme normal d'une ligne par seconde et par tag, le cas est
  rare.
- **Fait** (`commun/include/envoi.h`, appelé par `lien.c`) : pour le paquet en cours, les connexions déjà servies sont
  retenues et seules les autres sont réessayées. Les destinataires et la longueur du paquet sont figés à son premier
  essai : une connexion arrivée entre-temps commence au paquet suivant, et des lignes ajoutées pendant les essais
  partent dans le suivant.
- **Essai sur ordinateur** (`firmware/essais/essai_commun.c`) : 60 000 octets vers deux connexions aux tampons pleins
  par moments, l'une partant et revenant. Ancienne boucle : 83 920 octets reçus en double. Nouvelle : aucun octet en
  double, aucun manquant.
- **Écart avec la proposition** : une connexion qui refuse longtemps n'est pas sautée. Les tampons d'émission sont
  communs aux deux connexions dans la pile Bluetooth : rien ne dit laquelle bloque, et sauter un paquet laisserait une
  ligne tronquée. L'attente est bornée par la liaison elle-même, qui coupe une connexion muette.
- Corrigé au passage : la connexion est relue à chaque appel. Avant, une connexion tombée entre deux instructions
  pouvait faire partir le paquet vers toutes les connexions abonnées, autorisées ou non.

### 9.4 Extinction

**Portatif** (`rx_v2/src/io.c`). Constat sur la 1.8.0 ; chaque point est corrigé dans la 1.9.0.

- **Préampli.** Il est alimenté par P0.09 (`materiel/BROCHAGE.md`), et une sortie garde son état quand la puce
  s'éteint. Sans tag entendu, le portatif se remet en voie préampli : c'est donc le cas habituel à l'extinction. Le
  préampli (SKY65405-21) consomme 12 mA en marche. Mettre la voie directe avant d'éteindre.
- **Réglages.** Leur écriture est différée de 5 s (`config.c`) : un réglage changé dans les 5 secondes qui précèdent
  l'extinction est perdu (tag suivi, voiture notée). Les écrire avant d'éteindre.
- **Écran et boussole.** L'écran reçoit « affichage éteint », pas la commande de sommeil ; la boussole reste en mesure
  continue à 50 Hz. Les endormir avant d'éteindre. Gain à mesurer.
- **GPS** : toujours alimenté (§ 3). Une fois le reste corrigé, il reste le seul poste à l'arrêt.
- **Trouvé en codant.** L'extinction demandée par l'appli (commande `off`) s'exécutait dans le fil des commandes et
  dessinait à l'écran pendant que la boucle principale pouvait y dessiner aussi. Elle est maintenant demandée par un
  drapeau et exécutée par la boucle principale, comme l'extinction par la touche. Le chien de garde est rechargé
  pendant l'attente du relâchement de la touche : avant, la tenir plus de 5 s de trop redémarrait le portatif au lieu
  de l'éteindre.

**Dos de l'écran** (`sol/src/main.c`). La réception LoRa tourne dans son propre fil, presque sans interruption.
L'extinction partait du fil principal sans l'arrêter : le module restait en réception, sa commande d'antenne à l'état
haut. **Fait (1.3.0)** : l'extinction demande l'arrêt de ce fil et attend la fin de la réception en cours (2,3 s au
plus) ; le pilote remet le module en sommeil après chaque réception, et plus aucune n'est relancée. Même correction
du chien de garde que sur le portatif.

**Nacelle** : l'extinction part entre deux échanges, module LoRa déjà en sommeil et GPS coupé. Rien à changer.

Ces consommations à l'arrêt sont lues dans le code et les fiches, pas mesurées : un ampèremètre sur l'accu, appareil
éteint, les confirme en une minute.

### 9.5 Toit (chef et voies)

- **Voie muette.** Après 5 lectures ratées (1 s), le chef marque la voie absente et continue sans elle
  (`chef/src/voies.c`). Il ne tentait rien : la ligne de remise à zéro des voies ne servait qu'au démarrage.
  **Fait le 8 décembre** (§ 11) : une voie muette depuis 10 s fait relancer les 4 voies, 3 fois au plus. Le bus
  bloqué et la voie sourde aux impulsions de synchro, trouvés en chemin, sont traités aussi.
- **Mise à jour d'une voie.** La voie confirmait sa nouvelle image dès le démarrage, avant tout échange avec le chef et
  sans vérifier que le Bluetooth avait démarré (`voie/src/main.c`). Une image dont le bus ne marcherait pas était
  gardée, et la voie ne pouvait plus recevoir l'ordre de mise à jour : il fallait la sonde. **Fait le 8 décembre**
  (§ 11.3) : l'image n'est gardée qu'après un échange avec le chef ; sinon l'ancienne revient.
- **Changement de canal au top de synchro** : § 9.2. **Fait** (chef 1.9.0, voies 2.3.0).
- **Réglages du chef.** Ils ne sont relus que si leur taille est celle de la structure (`chef/src/config.c`). Le
  portatif a une garde à la compilation qui interdit de changer cette taille par mégarde ; le chef n'en avait pas. Un
  champ ajouté aurait effacé orientation, gains, diagramme mesuré et code du kit à la mise à jour. **Fait** : même
  garde.
- **Voie qui réapparaît** (trouvé en codant). Le chef ne relisait le protocole d'une voie que toutes les 10 s : après
  une coupure, il ne savait pas pendant ce temps si elle suivait le canal imposé, et toutes les antennes restaient sur
  les trois canaux. **Fait** : le protocole est relu dès que la voie répond de nouveau.
- **Étalonnage.** `calib_mesure()` prend la position et la route du moment, alors que `releve.c` vient de calculer
  celles de l'instant de la mesure : jusqu'à 0,7 s d'écart, soit quelques degrés de bruit quand la voiture tourne autour
  du tag. Lui passer les valeurs déjà calculées. `calib_fin()` essaie ses réglages dans les réglages en service pendant
  que les relèvements continuent : pendant les quelques secondes du calcul, des relèvements peuvent partir avec des
  réglages d'essai. Calculer sur une copie. **Fait le 9 décembre** (§ 13.4), les deux.

### 9.6 Portatif

- **Écoute** : § 9.2. **Extinction** : § 9.4.
- **Points gardés.** Les 16 points de relèvement, les 20 derniers tours et les 2 000 points de marche sont en mémoire
  vive (`tour.c`, `carte.c`) : une extinction entre deux points, un changement d'accu ou un redémarrage les effaçait.
  **Fait le 8 décembre pour les points de relèvement** (§ 12.1) : ils sont écrits dans les réglages. Les tours et les
  points de marche pas encore envoyés à l'appli restent en mémoire vive ; la mémoire flash de la carte (W25Q32) n'est
  toujours pas utilisée par ce firmware.
- **Nid en marchant.** La grille fait 61 × 61 cases de 20 m, centrée sur la première mesure, soit 600 m de chaque
  côté, et n'était jamais recentrée (`est.c`). Avec un nid à plus de 600 m du point de départ, le calcul butait sur le
  bord et ne validait jamais. **Fait le 8 décembre** (§ 12.2) : la grille suit le marcheur.
- **Parabole.** Avec le réglage « parabole », `est.c` garde le modèle de l'antenne directive (12 dB entre l'avant et
  l'arrière). La parabole sert en point fixe (`PARABOLE_PORTATIF.md`) : suspendre le calcul en marchant tant qu'elle
  est choisie.

### 9.7 Tags

Ce paragraphe a été écrit sur le tag d'essai (`tag_essai`, 0.1.0). Le firmware 6.0.0 (`firmware/tag`) l'a remplacé sur
la branche principale. Relu contre son code le 8 décembre :

- **Chien de garde** : la revue demandait qu'il compte pendant le sommeil, le tag dormant plus de 99 % du temps.
  **Déjà fait dans le 6.0.0** (10 s, rechargé toutes les 2 s, sommeil compris).
- **Processeur éveillé pendant chaque émission** : **déjà fait dans le 6.0.0**, la radio enchaîne seule et le
  processeur dort pendant l'émission et l'écoute.
- **Ordres** (recherche, extinction) : **déjà faits dans le 6.0.0**, par une fenêtre d'écoute de 0,5 à 1,5 ms toutes
  les 2 s et des ordres diffusés plus serré par le toit et le portatif 1.9.0.
- **Même cycle pour tous les tags**, 500 ms exactement, sans le retard aléatoire que le Bluetooth ajoute d'habitude :
  **toujours vrai dans le 6.0.0**. Deux tags dont les émissions se rattrapent émettent ensemble pendant quelques
  secondes, sur les trois canaux et sur la rafale ; à niveaux voisins, les deux sont perdus pendant ce temps. À traiter
  si plusieurs tags sont suivis ensemble : un cycle légèrement différent selon le numéro du tag, connu du détecteur à
  bande étroite. **Fait le 9 décembre** (§ 13.5).
- **Canal unique** (noté « plus tard » dans l'étude, § 1.4) : **pas fait**. Un récepteur n'écoute qu'un canal à la
  fois : deux paquets sur trois ne lui servent pas. Avec un seul canal, le même pour les tags et les récepteurs :
  6 trames utiles par seconde au lieu de 2 à pile égale, ou le même suivi avec le tiers des trames, donc une autonomie
  presque doublée. Demande le tag et tous les récepteurs ; côté récepteurs, la commande de canal existe déjà (toit).
  **Le 9 décembre** : une variante d'essai du tag et de l'émetteur, et une commande du toit, pour mesurer (§ 13.5).

Le reste du 6.0.0 a été relu en entier ensuite : § 10.

Firmware 5.0.1 : à ne pas programmer.

### 9.8 Nacelle et dos de l'écran

- **Extinction du dos de l'écran** : § 9.4.
- **Puissance des accusés.** La nacelle émet à 22 dBm, le dos de l'écran accuse réception à 14 dBm. La nacelle perd
  donc les accusés 8 dB avant que le sol ne perde ses trames ; sans accusé depuis 6 s elle passe en SF9, une position
  toutes les 2 s au lieu de 500 ms, alors que le sol la recevait encore. À essayer : accusés à 22 dBm (une dizaine de
  millisecondes toutes les 500 ms). **Fait le 9 décembre** (§ 13.6).
- **Temps d'émission.** Pendant un rattrapage, la nacelle émet jusqu'à trois trames par cycle, soit 8 à 13 % du temps
  selon le nombre de tags (calcul sur les 14 à 22 ms par trame de `radio_et_bus.md`). Le firmware ne compte pas son
  temps d'émission : un compteur borné tiendrait à coup sûr la limite de 10 % annoncée dans `air.h`. **Fait le
  9 décembre** (§ 13.6) : 13,9 % mesurés sur l'essai sans le compte, 9,8 % avec.
- **Écoute des tags par la nacelle** : § 9.2.

### 9.9 Écran de la voiture, chargeur, appli

- **Écran** (survol) : retour à l'ancienne version si la nouvelle plante, chien de garde, état gardé sur la carte SD.
  Rien à proposer. Il profite de la correction du § 9.3.
- **Chargeur** : rien de nouveau (§ 6).
- **Appli** : rien dans les protocoles. À suivre quand les firmwares changeront : les versions attendues
  (`src/calc/versions.ts`). L'autonomie des tags : § 5.

### 9.10 Ordre proposé

1. **Avant les premiers essais : fait le 8 décembre 2026.** Écoute 1M seule (déjà là) et canal du toit changé à
   l'impulsion de synchro (§ 9.2), doublons de la liaison (§ 9.3), extinction du portatif et du dos de l'écran
   (§ 9.4). Versions : toit 1.9.0 (chef) et 2.3.0 (voies), portatif 1.9.0, nacelle et dos de l'écran 1.3.0. Les cinq
   firmwares compilent (nRF Connect SDK 3.1.0, Actions GitHub) ; les essais sur ordinateur couvrent la suite des
   canaux et la boucle d'envoi ; le contrôle des protocoles avec l'appli passe. **Rien n'est publié, rien n'a tourné
   sur une carte.**
2. **L'outil de mesure** : l'émetteur d'essai sur la cinquième voie (§ 2). **Écrit le 8 décembre 2026**, à essayer
   dès l'arrivée des cartes.
3. **Toit : voie muette et confirmation de l'image.** **Écrit le 8 décembre 2026** (§ 11), avant tout essai : c'est
   la mise à jour des voies et la tenue du bus, mieux vaut les avoir dès les premières cartes.
4. **Portatif : points de relèvement gardés, nid en marchant loin du départ.** **Écrit le 8 décembre 2026** (§ 12).
5. **Après un premier essai** : étalonnage du toit ; biais du nid en marchant à la limite de portée (§ 12.3).
   **Écrits le 9 décembre 2026**, sans attendre (§ 13.3, § 13.4) : la dispersion des trames reste à mesurer.
6. **Ensuite, pour la portée et l'autonomie** : canal unique, cycle propre à chaque tag. **Le cycle est écrit** ; le
   canal unique existe en variante d'essai, à mesurer avant de le généraliser (§ 13.5).

### 9.11 Ce qui est vérifié, ce qui ne l'est pas

- **Lu dans le code** : la suite des écoutes des versions publiées (10 s, 60 s), le renvoi du paquet à toutes les
  connexions, l'extinction du portatif et du dos de l'écran, la confirmation de l'image des voies, l'absence de relance
  des voies, la taille des grilles et des mémoires ; dans le tag 6.0.0, le chien de garde, le sommeil du processeur
  pendant l'émission et le cycle commun à tous les tags.
- **Calculé sur un modèle** : les deux tableaux du § 9.2. Le partage égal du temps radio entre les deux formats est
  une hypothèse ; le sens du résultat n'en dépend pas, puisque tout ce qui va à la PHY codée est pris au 1M.
- **Codé, compilé, essayé sur ordinateur** : les points 1 à 3 (§ 9.10). Les essais sur ordinateur portent sur la
  logique (suite des canaux, envoi par paquets) ; ce qui touche le matériel n'a que la compilation pour lui :
  changement d'écoute à l'impulsion de synchro, sommeil de l'écran et de la boussole, arrêt de la réception LoRa.
  Le sommeil de l'écran passe par la gestion d'alimentation des pilotes de Zephyr, activée pour cela sur le portatif
  (`CONFIG_PM_DEVICE`) : le pilote de l'écran et celui de la liaison série du GPS ont été relus avec cette option, et
  rien n'y endort un pilote sans qu'on le demande. À confirmer quand même à la première mise sous tension (GPS, écran).
- **À mesurer sur les cartes** : la part réelle des trames reçues dans chaque écoute, la simultanéité du changement de
  canal sur le toit, les consommations à l'arrêt.
- **Codé ensuite, le même soir** : § 10 (tag), § 11 (toit), § 12 (portatif). Chacun dit ce qui est essayé sur
  ordinateur et ce qui reste à voir sur les cartes.
- **Codé le 9 décembre** : § 13 (étalonnage du toit, rythme propre à chaque tag, nacelle et dos de l'écran, et trois
  points venus après la revue).
- **Pas commencé** : la parabole dans le calcul en marchant, les tours et les points de marche gardés à l'extinction
  (§ 9.6) ; le canal unique au-delà de sa variante d'essai (§ 13.5).

### 9.12 Sources

- Contrôleur Bluetooth Nordic, journal des changements (SDK 2.7.0 : les fenêtres d'écoute sont raccourcies pour que
  leur somme tienne dans l'intervalle) : https://github.com/nrfconnect/sdk-nrfxlib/blob/v3.1.0/softdevice_controller/CHANGELOG.rst
- Contrôleur Bluetooth Nordic, ordonnancement de l'écoute (une plage d'écoute par format) :
  https://nrfconnectdocs.nordicsemi.com/ncs/latest/nrfxlib/softdevice_controller/doc/scheduling.html
- Forum Nordic, écoute du 1M et de la PHY codée ensemble (chaque fenêtre sous la moitié de l'intervalle) :
  https://devzone.nordicsemi.com/f/nordic-q-a/106691/scanning-on-coded-phy-and-1m-simultaneously
- Préampli SKY65405-21 (12 mA en marche, mode arrêt) : https://www.skyworksinc.com/Products/Amplifiers/SKY65405-21

## 10. Tag : relecture du firmware 6.0.0

Ajouté le 8 décembre 2026, à la demande (« fais les 5 points »). Le firmware 6.0.0 n'avait été relu ici que sur trois
points (§ 9.7). Relus en entier cette fois : `firmware/tag/src/main.c` et `logique.h`, `prj.conf`, `Kconfig`,
`rafale.conf`, la carte (`firmware/boards/frelons/frelons_tag`), `programmer.py`, `firmware/commun/src/tag.c`.

La logique (plan du cycle, puissance, écoute, ordres, pile simulée) est déjà couverte par 7 392 vérifications sur
ordinateur (`firmware/essais/essai_tag.c`). La relecture a donc porté sur ce que ces essais ne voient pas : les
registres de la puce, le démarrage, les entrées, la programmation. Le code a été comparé à la liste des errata du
nRF52820 telle que le SDK la connaît (`nrf52_erratas.h`), au démarrage de la puce (`system_nrf52.c`) et à celui de
Zephyr (`soc/nordic/nrf52/soc.c`), à la révision du nRF Connect SDK 3.1.0. **Rien n'a tourné sur une carte.**

### 10.1 Trois choses corrigées

1. **Erratum 246 de la puce : du courant de veille en trop, par moments.** Nordic décrit, pour le nRF52820 comme pour
   ses voisins, environ 350 µA de trop en veille quand le processeur touche la mémoire au moment où un périphérique y
   accède lui-même. Le surplus dure jusqu'à l'accès suivant de ce périphérique. Ici le périphérique est la radio, à
   chaque trame et à chaque écoute, et le tag consomme 85 µA de jour et 9 µA la nuit : un tel épisode qui durerait
   jusqu'à l'écoute suivante (4 s la nuit) pèserait lourd.
   - Le contournement est une écriture dans un registre, « après chaque redémarrage ». Ni le démarrage de la puce ni
     Zephyr ne la font : Nordic l'ajoute lui-même à la main dans son essai de consommation (`sdk-nrf`,
     `tests/benchmarks/current_consumption`).
   - **Fait** : écriture ajoutée au tout début du démarrage du tag, seulement si le SDK dit que la puce est concernée.
     Coût annoncé : 40 µA au plus, et seulement quand l'horloge rapide tourne, soit quelques millisecondes par seconde.
   - La compilation refuse une image où cette écriture manquerait : elle désassemble le code de démarrage des deux
     images du tag et y cherche l'adresse du registre.
   - Limite : la page de l'erratum propre au nRF52820 n'a pas pu être ouverte d'ici (lien redirigé). Le texte du
     contournement vient du même erratum sur les nRF52805, nRF52810 et nRF52840, identique sur les trois ; la table
     des matières des errata du nRF52820 porte le même numéro et le même titre. À confirmer sur sa fiche (révision 3,
     v1.2, n° 246).
2. **Capteur de lumière : entrée branchée seulement pour la lecture.** Le phototransistor et sa résistance de 10 MΩ
   donnent un niveau qui varie lentement. En pénombre, il peut rester longtemps entre les seuils bas et haut de
   l'entrée, et une entrée numérique branchée sur un tel niveau consomme. Le firmware la laissait branchée en
   permanence, y compris tag éteint (la puce garde la configuration de ses broches à l'arrêt).
   - **Fait** : l'entrée est branchée 20 µs toutes les 2 s, le temps de la lecture, et débranchée le reste du temps.
   - C'est une précaution, pas un défaut constaté : la fiche du nRF52820 ne chiffre pas ce courant. Les fiches plus
     récentes de Nordic (série nRF54L) demandent en toutes lettres de ne pas laisser une entrée entre ses deux seuils.
3. **Programmation : une puce neuve est verrouillée.** Les révisions récentes du nRF52 (révision 3 pour le nRF52820)
   sortent d'usine avec l'accès de programmation fermé ; seul un effacement complet par l'accès de secours
   (`nrfjprog --recover`) l'ouvre. `programmer.py` commençait par une programmation directe, que la puce neuve aurait
   refusée. **Fait** : le script commence par `--recover` (deux essais), puis programme, écrit le numéro et la clé.

### 10.2 Vérifié, rien à changer

- **Radio.** Adresse d'accès des annonces, contrôle de 3 octets sans l'adresse, blanchiment par le numéro du canal,
  longueur sur 8 bits, 37 octets au plus : conformes au Bluetooth et à la trame que les récepteurs lisent.
  - Erratum 245 (contrôle faux si l'adresse est comprise dans son calcul) : le firmware l'en exclut.
  - Erratum 248 (lecture fausse d'un champ du registre de mode) : le firmware écrit ce registre, ne le relit jamais.
- **Démarrage.** Les errata 36 (registres de l'horloge), 66 (capteur de température) et 136 (causes de redémarrage)
  sont contournés par le démarrage de la puce, avant le firmware. Le 136 compte ici : le tag lit les causes de
  redémarrage pour décider d'un départ prudent.
- **Alimentation.** Le régulateur reste en mode linéaire (le convertisseur n'est pas câblé sur la carte) : c'est le
  réglage par défaut de la puce dans Zephyr, et la carte du tag n'y touche pas.
- **Chien de garde.** Il compte pendant le sommeil. Celui de l'attente au réveil (2 s) est effacé par le redémarrage
  qu'il provoque, et le firmware peut ensuite régler le sien (10 s).
- **Seuils du comparateur** : codes 6, 8 et 10 pour 1,9, 2,1 et 2,3 V, conformes à la table de la puce.
- **Paquets reçus.** La longueur annoncée est bornée avant toute lecture ; un paquet plus long que le tampon est refusé.
- **Rythme.** Écoutes aux cycles pairs, mesures et calibrage aux cycles impairs, jamais deux dans le même cycle.

### 10.3 À regarder au premier tag

- **Tension annoncée.** Le firmware attend 30 µs après avoir armé le comparateur avant de le lire ; la fiche ne donne
  pas son temps d'établissement. Sur une alimentation réglable, comparer la tension annoncée par le tag à un
  voltmètre, de 2,0 à 2,9 V. Une tension annoncée trop haute voudrait dire que 30 µs ne suffisent pas.
- **Courant de veille.** Le calcul suppose 1,7 µA. Le mesurer tag dans le noir, puis en pénombre.
- **En quittant la platine de programmation.** Après une programmation, la puce peut rester en « mode débogage », qui
  consomme 2 à 3 mA. La pile du tag ne peut pas les fournir : le tag redémarre alors de lui-même en quittant la
  platine, et repart prudemment (0 dBm, sans écoute la première minute). C'est normal, et le mode débogage est quitté.

### 10.4 Notes, sans changement

- **Rafale de la variante d'essai** : le processeur reste éveillé pendant la rafale (0,3 ms), au lieu de dormir comme
  pendant une trame. Environ un dixième de charge en plus par rafale. À reprendre si la variante sert longtemps.
- **Écoute** : après un paquet reçu, le firmware l'examine avant de relancer la réception (quelques dizaines de
  microsecondes sourdes). Sans effet au rythme actuel des ordres, un paquet toutes les 6 ms par canal.
- **Ordres rejouables.** Un ordre signé capté par un tiers peut être rediffusé plus tard : la signature ne porte pas
  de compteur. Le numéro d'ordre n'écarte que la rediffusion immédiate. Risque faible pour ce kit, à connaître.
- **Texte à corriger** : `firmware/README_nrf.md` citait les billes dans le désordre (corrigé : C7 = P0.00, capteur de
  lumière ; D7 = P0.01, chargeur, comme `materiel/BROCHAGE.md` et la carte du firmware).
- Rythme identique de tous les tags et canal unique : § 9.7.

### 10.5 Sources

- Erratum 246, texte et contournement (nRF52805, même erratum) :
  https://docs.nordicsemi.com/r/bundle/errata_nrf52805_rev2/page/err/nrf52805/rev2/latest/anomaly_805_246.html
- Erratum 246 sur le nRF52840 (même contournement) :
  https://docs.nordicsemi.com/r/bundle/errata_nrf52840_rev2/page/err/nrf52840/rev2/latest/anomaly_840_246.html
- Explication d'un ingénieur de Nordic (durée du surplus, contournement « toujours », absent du démarrage de la puce) :
  https://devzone.nordicsemi.com/f/nordic-q-a/76911/when-how-does-nrf52805-erratum-246-system-intermittent-extra-current-consumption-when-going-to-sleep-exactly-apply
- Le contournement appliqué à la main par Nordic :
  https://github.com/nrfconnect/sdk-nrf/blob/main/tests/benchmarks/current_consumption/uart_console/src/main.c
- Accès de programmation verrouillé d'usine sur les révisions récentes :
  https://devzone.nordicsemi.com/nordic/nordic-blog/b/blog/posts/working-with-the-nrf52-series-improved-approtect
- Mode débogage et consommation après programmation :
  https://devzone.nordicsemi.com/f/nordic-q-a/16598/is-calling-nvic_systemreset-enough-after-flashing/63488
- Entrée laissée entre ses deux seuils (fiche du nRF54L15, « Pin configuration ») :
  https://docs.nordicsemi.com/r/bundle/ps_nrf54l15/page/gpio.html-concept_o12_bgv_bs

## 11. Toit : voie muette, bus bloqué, image d'une voie

Écrit le 8 décembre 2026 : les deux points du § 9.5, et ce que leur lecture a fait trouver. Chef 1.9.0 et voies 2.3.0,
toujours non publiés. Lu pour cela, à la révision du nRF Connect SDK 3.1.0 : le pilote du bus côté chef et côté voie,
la validation d'une image, le gestionnaire de mise à jour, et la fiche de la puce pour l'esclave du bus (§ 11.5).
**Rien n'a tourné sur une carte.**

### 11.1 Un défaut trouvé en lisant le pilote : le rapport de 9 tags

- Une voie répond au chef par un rapport de 2 octets, plus 7 par tag entendu dans la fenêtre, 12 tags au plus : 86
  octets. Son pilote recopie cette réponse dans un tampon de 64 octets par défaut. Une réponse plus longue est refusée,
  et rien n'est préparé.
- D'après la fiche de la puce, l'esclave retient alors l'horloge du bus jusqu'à ce qu'une réponse soit prête. Ici elle
  ne le sera jamais. Le bus est commun : plus aucune voie n'est lisible. La boucle de la voie tourne toujours, son
  chien de garde ne voit rien.
- Il suffit de 9 tags entendus par une même voie dans la même fenêtre de 200 ms (65 octets). Calcul simple, une trame
  par tag toutes les 500 ms sur le canal écouté : avec 8 tags à portée, jamais ; avec 9, une fois par quart d'heure ;
  avec 10, en deux minutes ; avec 12, en un quart de minute. Exemple : le chargeur plein posé dans la voiture.
- Vu du chef (lu dans le code) : chaque échange attend 500 ms au lieu d'une fraction de milliseconde, soit 2 s par
  fenêtre. Le plus souvent son chien de garde (4 s) le relance dans les secondes qui suivent, et son démarrage relance
  les voies : le toit repart seul, liaison avec l'appli coupée, sans rien dire. Sinon il reste sans voies.
- Les voies publiées (2.0.0 à 2.2.0) ont ce tampon de 64 octets.
- **Fait** : tampon porté à 96 octets (`voie/prj.conf`). La compilation refuse un tampon plus petit qu'un rapport
  complet.

### 11.2 Voie muette, voie sourde, bus bloqué (chef)

Le chef n'a qu'un remède, la ligne RST, commune aux 4 voies : elles redémarrent ensemble, une seconde sans mesure. La
décision est dans `chef/src/secours.h`, sans accès au matériel, essayée sur ordinateur ; `voies.c` lui donne les faits.

- **Voie muette.** Elle a déjà répondu depuis le démarrage du chef et ne donne plus de rapport depuis 10 s : relance.
  Puis une relance toutes les 5 min au plus, 3 en tout. Ensuite le chef le dit une fois et laisse les trois autres
  travailler ; le compte repart quand la voie répond. Une voie jamais vue (non branchée) ne déclenche rien : le chef a
  déjà relancé les voies à son démarrage.
- **Voie sourde aux impulsions de synchro** (trouvé en chemin). Une voie qui ne voit plus l'impulsion rend à chaque
  lecture le même rapport, celui de sa dernière fenêtre. Le chef le comptait à chaque fois : un tag parti restait
  « entendu » par cette voie, au même niveau, et faussait la direction. Le rapport porte un numéro de fenêtre depuis
  la première version des voies ; le chef le regarde maintenant. Un rapport dont le numéro n'a pas avancé ne compte
  pas, et la voie est traitée comme muette.
- **Bus bloqué.** Une voie absente ne répond pas à son adresse : l'échec revient en moins d'une milliseconde. Une
  ligne tenue fait attendre le pilote 500 ms. Après un échec aussi lent, le chef suspend tous les échanges 2 s (sa
  boucle garde son rythme) et relance les voies tout de suite, puis toutes les 10 s, 3 fois au plus. Des voies restées
  en 2.2.0 (§ 11.1) sont ainsi dépannées en une seconde, liaison avec l'appli gardée.
- **Pendant une mise à jour des voies** : aucune relance dans les 15 min qui suivent la commande. Une voie qui
  installe sa nouvelle image se tait une demi-minute, et une relance couperait l'envoi en cours vers les autres.
- **Messages** : des lignes `K,ERR`, que l'appli (« Toit : … ») et l'écran affichent déjà. Aucune ligne nouvelle à
  décoder. Le § 9.5 parlait d'une ligne `E` : l'appli n'en lit que la cause du redémarrage, pas le texte.
- **Écarté** : dégager le bus par des impulsions d'horloge, proposé au § 9.5. Le pilote du chef le fait déjà après
  chaque échange non abouti, et une voie qui retient l'horloge n'y répond pas.

### 11.3 Image d'une voie gardée après un échange avec le chef

- L'appli envoie l'image « à essayer » : MCUboot l'installe au redémarrage, et remet l'ancienne au redémarrage suivant
  si le firmware ne l'a pas validée. La voie validait dès le démarrage, sans condition.
- **Fait** : la voie valide quand son écoute est lancée, qu'elle a reçu une impulsion de synchro et que le chef a lu
  un rapport. En service, c'est dans la seconde qui suit son démarrage. L'écoute est arrêtée le temps de l'écriture.
- Une image qui ne sait plus parler au chef reste muette pour lui : à la fin des 15 min, il relance les voies, et
  l'ancienne image revient. Si le Bluetooth ne démarre pas, la voie ne fait plus semblant de marcher : elle attend son
  chien de garde (4 s), comme le chef.
- À savoir :
  - une voie dont le fil de synchro ou le bus est coupé ne garde pas une nouvelle image ;
  - tant qu'une image n'est pas validée, la voie refuse l'envoi d'une autre : le gestionnaire de mise à jour protège
    l'image de retour ;
  - après une mise à jour des voies, laisser le toit sous tension une minute. Coupé avant la validation, il retrouve
    l'ancienne image.
- Le chef et le portatif valident toujours au démarrage, Bluetooth lancé : ils n'ont pas d'interlocuteur obligé.
  **Changé le 9 décembre** (§ 13.2) : ils valident à la première connexion autorisée.

### 11.4 Vérifié, et à vérifier sur les cartes

- **Essayé sur ordinateur** (`firmware/essais/essai_toit.c`, 23 vérifications) : voie muette, deux voies muettes,
  voie jamais vue, retour d'une voie, bus bloqué puis libéré, attente pendant la mise à jour, numéro de fenêtre figé.
  Six erreurs introduites exprès dans la logique sont toutes détectées.
- **Compilé** : chef et voie. Le contrôle des protocoles avec l'appli passe, messages compris.
- **Lu, pas essayé** : le délai de 500 ms du pilote du chef, le refus d'une réponse de plus de 64 octets, l'horloge
  retenue par la voie, le retour à l'ancienne image.
- **À faire aux premières cartes** (`MISE_EN_ROUTE.md`, « Toit : voies ») :
  - débrancher une voie en marche : message et relance des trois autres après 10 s ;
  - mettre à jour une voie : elle revient dans `voiesOk` en moins d'une minute, et garde sa version après une coupure
    du toit ;
  - plus de 8 tags près d'une voie : le toit ne décroche plus.
- **Bus bloqué : pas d'essai simple.** Il faudrait tenir une ligne du bus à la masse, sur un connecteur où la broche
  voisine est l'alimentation. À ne tenter qu'avec une résistance de 100 Ω en série dans le fil, entre SDA (broche 5)
  et la masse, une seconde : message « bus des voies bloque », relance, et l'appli reste connectée.

### 11.5 Sources

- Fiche du nRF52840, esclave du bus (horloge retenue tant que la réponse n'est pas préparée) :
  https://docs.nordicsemi.com/r/bundle/ps_nrf52840/page/twis.html
- Pilote de l'esclave (tampon, réponse trop longue refusée) et taille par défaut :
  https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.1.0/drivers/i2c/i2c_nrfx_twis.c
  https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.1.0/drivers/i2c/Kconfig.nrfx
- Pilote du maître (délai de 500 ms, bus dégagé après un échange non abouti) :
  https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.1.0/drivers/i2c/i2c_nrfx_twim.c
- Validation d'une image, et image de retour protégée par le gestionnaire de mise à jour :
  https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.1.0/subsys/dfu/boot/mcuboot.c
  https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.1.0/subsys/mgmt/mcumgr/grp/img_mgmt/src/img_mgmt_state.c

## 12. Portatif : points de relèvement gardés, nid en marchant loin du départ

Écrit le 8 décembre 2026 : les deux premiers points du § 9.6. Portatif 1.9.0, toujours non publié. **Rien n'a tourné
sur une carte.** Aucune ligne échangée avec l'appli ne change.

### 12.1 Points de relèvement gardés à l'extinction

- Chaque point ajouté ou effacé est écrit dans les réglages du portatif, dans le quart de seconde (392 octets, à côté
  des réglages existants). L'extinction écrit ce qui attend encore.
- Au démarrage, les points sont repris s'ils sont **du tag suivi** et s'ils ont **moins de 12 heures**. Au-delà, c'est
  une autre sortie : le même numéro de tag peut avoir été reposé sur un autre frelon, donc viser un autre nid.
  Le portatif affiche « 2 points de relevé repris ».
- Si l'heure manque au démarrage (horloge non réglée), la décision attend le GPS.
- Les données relues sont contrôlées (nombre de points, positions, directions) ; au moindre doute, rien n'est repris.
- **Menu du portatif : « Effacer les points de relevé »** (nouveau). Avant, seule l'appli pouvait les effacer, ou
  l'extinction ; l'extinction ne les efface plus.
- **Trouvé en chemin** : les points n'étaient pas attachés à un tag. En changeant de tag suivi sans les effacer, on
  croisait les directions de deux tags. Le premier point pris pour un autre tag écarte maintenant ceux du précédent.

### 12.2 Nid en marchant : la grille suit le marcheur

- La grille couvre toujours 600 m de chaque côté de son centre. Dès que le marcheur s'éloigne de plus de 300 m de ce
  centre, elle est recentrée sur lui. Il garde ainsi au moins 300 m de grille devant lui.
- Pour cela, les 600 dernières mesures sont gardées (position, niveau, cap de l'antenne : 6 octets chacune, 3,6 ko),
  soit 40 minutes de marche. La grille est reconstruite à partir d'elles, une mesure par dixième de seconde : une
  minute au plus, pendant laquelle la dernière estimation reste affichée.
- Sur les mêmes marches simulées (`firmware/essais/essai_portatif.c`), nid à 900 m du départ, en vue directe :

| | Écart médian | Pire | Estimations validées |
|---|---|---|---|
| Avant (grille fixe) | 231 m | 496 m | 0 sur 12 |
| Grille fixe de 2 km de chaque côté (repère, sur ordinateur) | 63 m | 89 m | 12 sur 12 |
| Maintenant | 65 m | 89 m | 12 sur 12 |

  Depuis le 9 décembre, l'essai simule la réception trame par trame et le niveau est corrigé : 8 m, pire 16 m (§ 13.3).

- Les marches de moins de 300 m autour du départ donnent le même résultat qu'avant, au mètre près.
- Après un recentrage, seules les mesures gardées comptent. Sur une heure et demie de marche autour d'un nid, le
  résultat est un peu moins fin qu'avec toutes les mesures (20 m d'écart, 35 m annoncés, contre 8 m et 20 m).

### 12.3 Ce que cela fait apparaître : le nid tiré vers le départ, à la limite de portée

- Dans l'essai ci-dessus, l'estimation validée reste à 65 m du nid alors que le marcheur est arrivé à 15 m de lui. La
  grille n'y est pour rien : une grille sans limite donne la même chose.
- Cause : près de la limite de portée, seules les trames les plus fortes sont reçues. Les mesures prises là sont trop
  optimistes, et il y en a beaucoup dans une longue approche. Même essai sans seuil de réception (`-DSEUIL=-200`) :
  écart médian 4 m, pire 10 m. Avec le seuil et une antenne bien pointée (`-DANT=5`) : 20 m et 27 m.
- L'erreur annoncée reste du bon ordre : l'écart réel ne dépasse pas 2 fois l'erreur annoncée, sur 10 tirages de 12
  marches. Avant, ces marches ne donnaient aucun nid validé.
- **Pas corrigé** le 8 décembre. Piste notée alors : donner moins de poids aux mesures faites quand des trames
  manquent (le compteur des trames du tag dit combien sont perdues). **Corrigé le 9 décembre**, autrement : le niveau
  est abaissé d'après la part de trames reçues (§ 13.3).
- En pratique : arrivé près du nid estimé, finir par des tours sur place.

### 12.4 Vérifié, et à vérifier sur la carte

- **Essayé sur ordinateur** : 25 vérifications de plus (458 pour le portatif). Points repris à l'identique, attente de
  l'heure, 13 heures après, autre tag, points effacés, données abîmées ; nid à 900 m, longues marches avec plus de
  mesures que la mémoire n'en garde, estimation figée pendant une reconstruction, départ à plus de 16 km. Quatorze
  erreurs introduites exprès dans la logique sont détectées ; deux autres ne changent rien de visible (un contrôle
  doublé par un autre, un arrondi du centre de la grille). Les essais nouveaux passent sur 120 tirages différents.
- **Compilé** : portatif. Mémoire vive : 3,6 ko de plus pour les mesures, 0,8 ko pour les points.
- **À faire à la première carte** (`MISE_EN_ROUTE.md`, « Portatif ») :
  - deux tours, deux points, extinction, rallumage : « 2 points de relevé repris », même nid ;
  - le menu efface les points, et ils ne reviennent pas au rallumage suivant ;
  - marche de plus de 300 m en suivant un tag : la page Piste garde un nid estimé, l'écran et les boutons ne se
    figent pas pendant la minute de reconstruction.
- **Pas fait** : tours et points de marche gardés à l'extinction ; calcul en marchant suspendu avec la parabole (§ 9.6).

## 13. Six points de plus : plan de mémoire, image gardée, trames manquées, étalonnage, tags, nacelle

Écrit le 9 décembre 2026, à la demande (« fais les 6 »). Versions : toit 1.9.0 (chef) et 2.3.0 (voies), portatif
1.9.0, nacelle et dos de l'écran 1.3.0, tag 6.0.0, émetteur d'essai 1.0.0 : les numéros ne changent pas, aucune de ces
versions n'était publiée. Toutes le sont ce jour-là, à la suite (`docs/PUBLICATION.md`), sauf l'émetteur d'essai, qui
n'a pas d'étiquette de publication. **Rien n'a tourné sur une carte.** Aucune ligne échangée avec l'appli ne change de
format ; le toit a une commande de plus (`canal`).

### 13.1 Plan de mémoire figé

- Le mégaoctet de chaque carte est partagé entre MCUboot, le programme en service, l'image reçue par Bluetooth et les
  réglages. Ce plan était recalculé par le SDK à chaque compilation, qui le signalait par un avertissement. Or MCUboot,
  qui le porte, n'est jamais remplacé par Bluetooth : une image compilée avec d'autres emplacements ne s'installerait
  plus, et la carte devrait être reprogrammée par câble.
- **Fait** : chaque firmware à chargeur de démarrage a son `pm_static.yml`. C'est, zone pour zone, le plan calculé
  jusque-là.

| Firmwares | MCUboot | Programme en service | Image reçue | Réglages |
|---|---|---|---|---|
| chef, portatif, dos de l'écran | 0x00000, 48 ko | 0x0C000, 484 ko | 0x85000, 484 ko | 0xFE000, 8 ko |
| voies, nacelle | 0x00000, 48 ko | 0x0C000, 488 ko | 0x86000, 488 ko | aucun |

- **Les versions déjà publiées ont ce plan** : relu dans leurs fichiers `*_complet_jlink.hex` (toit 1.8.0, voies
  2.2.0, portatif 1.8.0, nacelle et dos de l'écran 1.2.0), où MCUboot garde l'adresse et la taille des deux
  emplacements. Un plan commun aux cinq firmwares, plus simple, aurait changé celui des voies et de la nacelle : écarté.
- La compilation échoue si le plan du dépôt n'est pas pris, si le plan obtenu en diffère, ou si l'image dépasse ce que
  l'échange des deux emplacements permet (`firmware/essais/plan_memoire.py`). Elle affiche la place prise.
- **Place prise** (9 décembre) : portatif 91 % de son emplacement (434 ko sur 476 utilisables, 41 ko libres) et 91 % de
  sa mémoire vive ; chef 53 %, nacelle 46 %, dos de l'écran 43 %, voies 40 %. L'emplacement ne peut plus grandir : la
  compilation avertit à 95 %. Le portatif n'a plus beaucoup de marge.
- Ajouter des réglages aux voies ou à la nacelle changerait leur plan : à décider avant de programmer les cartes, ou
  jamais.

### 13.2 Chef et portatif : une image n'est gardée qu'après une connexion autorisée

- Le chef et le portatif validaient leur nouvelle image dès le démarrage (§ 11.3, dernier point). Une image qui
  démarre mais dont la liaison Bluetooth ne marche plus restait en place : plus de mise à jour possible sans J-Link.
- **Fait** : l'image démarre à l'essai. La boucle principale ne la valide qu'après la première connexion autorisée :
  l'appli, ou l'écran de la voiture pour le toit (`hello` sur un appareil sans code du kit, `auth` réussi sinon).
  Avant cela, tout redémarrage remet l'ancienne image : panne, chien de garde, extinction.
- Le portatif l'affiche : « Version 1.9.0 à l'essai, connecter l'appli pour la garder », puis « gardée ». L'appli le
  dit sur la page des mises à jour.
- **Prix** : éteint avant d'avoir revu l'appli, l'appareil retrouve l'ancienne version et la mise à jour est à
  refaire. L'appli se reconnecte seule après le redémarrage : en pratique, quelques secondes.
- Une image programmée au J-Link n'a rien à valider. La nacelle et le dos de l'écran valident toujours au démarrage.
- Une mise à jour faite avec un autre outil que l'appli (nRF Connect Device Manager) n'est gardée qu'à la première
  connexion de l'appli.

### 13.3 Portatif : trames manquées, niveau corrigé

Suite du § 12.3. La piste notée alors, peser moins les mesures prises quand des trames manquent, a été essayée : elle
ne donne presque rien, parce que loin du nid toutes les mesures sont dans ce cas (nid à 53 m au lieu de 65 m à
l'arrivée, sur un banc à part). Ce qui marche est de corriger le niveau.

- **Le défaut.** Près de la limite de portée, seules les trames les plus fortes passent. Leur moyenne dépasse le
  niveau réel, le tag paraît plus près qu'il n'est, et ces mesures tirent le nid vers le marcheur. Sur les marches de
  l'essai (départ à 900 m), l'effet est plus gros que le § 12.3 ne le disait : quand le marcheur arrive à 100 m du
  nid, le nid estimé est encore à 246 m du vrai.
- **Ce que le portatif sait.** Le compteur des trames avance une fois par groupe de trois canaux : il dit combien de
  groupes le tag a émis. Le portatif écoute un canal à la fois ; à fort signal il reçoit en moyenne une trame par
  groupe, certains groupes deux fois et d'autres pas du tout (recalculé d'après le plan du tag et l'écoute de 60 ms
  par canal). La part reçue, comptée sur les 18 derniers groupes (9 s), dit donc ce qui manque.
- **La correction.** Si seule la part p la plus forte d'une loi normale d'écart-type s passe, sa moyenne dépasse la
  vraie de s·f(z)/p, où z est le seuil qui laisse passer p. Avec s = 6 dB : 1,2 dB pour 90 % de trames reçues,
  4,8 dB pour 50 %, 8,4 dB pour 20 %. Chaque mesure (2 s de trames) est abaissée d'autant.
- **Gardes.** Rien n'est corrigé au-dessus de −72 dBm, et la correction n'est entière que sous −80 dBm : à fort
  niveau, des trames qui manquent ont une autre cause (radio occupée par un ordre ou par le téléphone, brouillage).
  Rien n'est mesuré tant que le tag n'est pas entendu depuis 2 s. Tag redémarré ou silence d'une minute : le compte
  repart de rien.
- **Résultat** (`firmware/essais/essai_portatif.c`, 5 tirages de 12 marches vers un nid à 900 m ; écart médian entre
  le nid estimé et le vrai, à l'arrivée à 15 m du nid, pire des 60 marches, puis au moment où le marcheur est à 100 m) :

| Situation simulée | Sans correction | Avec |
|---|---|---|
| Référence : trames dispersées de 6 dB, antenne pointée à 40° près | 71 m (pire 109), puis 246 m | 8 m (pire 16), puis 32 m |
| Trames dispersées de 9 dB | 104 m (141), 167 m | 22 m (57), 73 m |
| Évanouissement de Rayleigh | 51 m (80), 205 m | 6 m (12), 23 m |
| Seuil de réception progressif, sur 4 dB | 64 m (113), 242 m | 7 m (15), 28 m |
| Pointage de l'antenne qui varie lentement | 57 m (89), 213 m | 6 m (19), 27 m |
| 30 % de trames perdues en plus, quel que soit le niveau | 52 m (118), 246 m | 9 m (26), 69 m |
| 50 % de trames perdues en plus entre 200 et 400 m du nid | 71 m (136), 248 m | 8 m (27), 76 m |
| Trames peu dispersées (3 dB), antenne pointée à 5° près | 6 m (12), 36 m | 6 m (10), 45 m |
| Aucune trame perdue | 5 m, 19 m | 5 m, 18 m |

- **Le seul cas où elle coûte** : des trames peu dispersées. La correction suppose 6 dB, c'est alors trop, et le nid
  estimé en cours de marche est un peu moins bon (45 m au lieu de 36). À l'arrivée, rien ne change.
- **Ce qui n'est pas connu** : la dispersion réelle des trames d'un tag porté par un frelon. Elle se mesure avec les
  trames brutes du portatif (ligne `f`, qui porte le compteur). Une dispersion estimée en marche a été essayée : plus
  sûre quand la vraie valeur est loin de 6 dB, moins bonne quand elle en est proche, et plus compliquée. Pas gardée.
- **Tag en recherche à cadence double** (4 groupes par seconde) : le portatif n'en reçoit que 0,62 trame par groupe,
  et le calcul en tient compte. Ce mode lui donne donc 1,2 fois plus de trames que le rythme normal, pour deux fois
  plus d'émissions : à revoir avec le canal unique (§ 13.5).
- Mémoire : une quarantaine d'octets. Le calcul du nid lui-même ne change pas.

### 13.4 Toit : étalonnage

Les deux points du § 9.5.

- **Position de l'instant de la mesure.** La direction vraie du tag se calculait avec la position et la route du
  moment, alors que la ligne `R` part jusqu'à une seconde après la mesure. `releve.c` établit déjà la position et la
  route de cet instant : l'étalonnage les reçoit. Essai : voiture à 30 km/h passant à 15 m du tag, toujours du même
  côté ; orientation trouvée 26° pour 25° vrais, contre 22° avec la position du moment.
- Sans position de cet instant (GPS trop ancien), la trame n'est pas retenue. Avec le gyroscope, le cap tenu à basse
  vitesse est celui du moment : ces trames ne servent pas non plus à l'étalonnage. Les relèvements, eux, l'utilisent
  toujours tel quel : à voir si le toit en reçoit un.
- **Calcul sur une copie.** `calfin` dure quelques secondes pendant que les relèvements continuent. Il écrivait ses
  réglages d'essai dans ceux en service : des relèvements pouvaient partir avec. Et un étalonnage refusé remettait une
  copie entière vieille de quelques secondes. Le calcul se fait maintenant sur une copie ; les réglages en service ne
  changent qu'à la fin, d'un coup, et seulement pour les antennes (orientation, ouverture, gains, diagramme).

### 13.5 Tags : un cycle par numéro ; variante d'essai à canal unique

Les deux derniers points du § 9.7.

- **Un cycle par numéro.** Tous les tags émettaient toutes les 500 ms exactement. Deux tags dont les trames se
  rattrapent restaient ensemble tant que leurs horloges ne les avaient pas séparés : 50 cycles de suite, soit 25 s,
  avec des horloges à 20 millionièmes l'une de l'autre (essai).
- **Fait** : le cycle dure une demi-seconde, plus 1/1024 s (0,98 ms) par unité du numéro du tag modulo 16 : de 500 à
  514,6 ms. Une trame dure 0,25 ms. Pour toutes les paires de numéros différents modulo 16 et tous les écarts
  d'horloge permis (0,05 % chacune), une rencontre dure deux cycles au plus et touche moins d'une trame sur cent.
- Les trois trames d'un cycle restent aux tiers du cycle : deux tags qui se rencontrent sur un canal ne se rencontrent
  pas sur les deux autres.
- Les récepteurs n'ont rien à savoir : ils comptent les trames par leur compteur. L'écoute à bande étroite, elle,
  cumule les rafales d'un tag d'après leur période : `ecoute.py --tag 12` la calcule de la même façon, et un tag n'est
  confirmé qu'avec la sienne (`outils/bande_etroite`). L'émetteur d'essai suit la règle de son numéro.
- **À savoir** : des tags suivis ensemble doivent avoir des numéros différents modulo 16 (1 et 17 ont le même cycle).
  Le tag 15 émet 3 % de trames en moins que le tag 16.
- **Canal unique : une variante d'essai, pas le firmware normal.** Le choix demande des mesures : portée sur un seul
  canal, brouillage, tenue des ordres. La variante (`canal.conf`, tag et émetteur d'essai) émet les trois trames du
  cycle sur le canal 37, aux mêmes instants : même consommation. Le toit a la commande `canal 37` (38, 39 ; `canal 0`
  rend les trois), tapée dans le journal de l'appli ; elle tient l'omni et les 4 voies sur ce canal jusqu'au
  redémarrage. Il reçoit alors 6 trames par seconde au lieu de 2.
- Le portatif et la nacelle tournent toujours sur les trois canaux : d'un tag à canal unique, ils reçoivent autant
  qu'avant, une trame par cycle en moyenne (essai du plan du tag).
- Les variantes sont compilées avec le reste et jointes à la compilation (`essai_canal37_tag_6.0.0.hex`,
  `emetteur_canal37_1.0.0.hex`), jamais publiées avec une étiquette.
- **Pas fait** : le portatif et la nacelle sur un seul canal ; le tag qui n'émettrait qu'une trame par cycle pour
  presque doubler son autonomie. À décider après l'essai.

### 13.6 Nacelle et dos de l'écran

Les deux points du § 9.8.

- **Accusés à 22 dBm**, comme les trames de la nacelle, au lieu de 14 dBm. La nacelle ne perd plus les accusés 8 dB
  avant que le sol ne perde ses trames. Un accusé dure 13 ms toutes les 500 ms : 2,6 % du temps d'émission.
- **Temps d'émission compté.** La bande permet 10 % du temps. Avec 8 tags par trame (23 ms), deux trames rejouées par
  cycle faisaient 13,9 % sur une minute de rattrapage. La nacelle tient maintenant un compte : il se remplit de 9,5 %
  du temps qui passe, un quart de seconde d'avance au plus. La trame courante part toujours (5 % au plus à elle
  seule) ; une trame rejouée seulement si le compte la couvre. Même essai : 9,8 %, et les 120 trames d'une coupure de
  60 s arrivent toutes.
- Sans tag dans les trames (15 ms), deux rejeux par cycle font 9,3 % : le compte ne retient rien.
- **À savoir** : après une coupure plus longue que la mémoire de la nacelle (8,5 min) et avec 8 tags par trame, le
  rattrapage suit tout juste le rythme auquel les trames sortent de la mémoire. Une trame rejouée perdue l'est alors
  pour de bon.
- La durée d'une trame est calculée d'après la fiche du SX1262 (`air_duree_us`), valeurs vérifiées à la main.

### 13.7 Appli : contrôle automatique, archive du projet

- `.github/workflows/appli.yml` : types, essais des calculs et des services à chaque changement de `appli/`. Avant,
  ces contrôles ne tournaient qu'au moment de compiler l'APK, dans l'autre dépôt.
- `outils/archive_appli.sh` : l'archive `projet.zip` que le dépôt Appli-frelon compile. La recette n'était écrite
  nulle part (`docs/PUBLICATION.md`, « Publier une nouvelle appli »).
- L'appli attend les firmwares 1.9.0 (`FIRMWARE_PREVU`).

### 13.8 Vérifié, et à vérifier sur les cartes

- **Essayé sur ordinateur** : 69 vérifications pour le code commun (55 avant), 59 pour le toit (48), 481 pour le
  portatif (458), 21 769 pour le tag (7 392 : les rencontres de tags font le nombre), 18 pour l'écoute à bande étroite
  (15). Des erreurs introduites exprès sont détectées : 17 sur 17 dans la correction des trames manquées (une 18e
  revenait au même calcul), 7 sur 7 dans l'étalonnage.
- **Compilé** : les cinq firmwares à chargeur de démarrage avec leur plan figé, le tag et l'émetteur avec leurs
  variantes. Le contrôle des protocoles avec l'appli passe.
- **Lu, pas essayé** : la validation d'une image après connexion (chef, portatif) ; le compte du temps d'émission
  dans la boucle de la nacelle ; la commande `canal` du toit.
- **À mesurer** : la dispersion des trames d'un tag (§ 13.3) ; ce que le toit gagne sur un seul canal (§ 13.5) ; la
  portée des accusés à 22 dBm et la tenue de l'alimentation du dos de l'écran à cette puissance (§ 13.6).
- **À faire aux premières cartes** : `MISE_EN_ROUTE.md` (mise à jour gardée après reconnexion, tags de numéros
  voisins, canal unique, accusés).
- **Pas fait** : la parabole dans le calcul en marchant, les tours et les points de marche gardés à l'extinction
  (§ 9.6) ; le cap du gyroscope à l'instant de la mesure (§ 13.4).

### 13.9 Sources

- Plan de mémoire fixe, recherche du fichier `pm_static.yml` et avertissement du SDK :
  https://github.com/nrfconnect/sdk-nrf/blob/v3.1.0/cmake/sysbuild/partition_manager.cmake
- Image à l'essai, image gardée, image programmée par câble :
  https://github.com/nrfconnect/sdk-zephyr/blob/ncs-v3.1.0/subsys/dfu/boot/mcuboot.c
- Durée d'une trame LoRa : fiche du SX1261/2 (Semtech), « Time-on-Air ».
