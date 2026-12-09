# Protocoles internes du kit (version 2, reconstruite en décembre 2026)

Les lignes échangées avec l'appli et l'écran (`appli/src/proto/toit.ts`, `portatif.ts`, `calc/vol.ts`) font
référence et ne changent pas. Ce document décrit ce que l'appli ne voit pas :
- l'annonce radio des tags ;
- les ordres envoyés aux tags ;
- le bus entre le chef du toit et ses voies.

## 1. Annonce des tags (BLE 1M, non connectable)

**Firmware 6 du tag** (`firmware/tag`, radio pilotée directement). Une émission ne porte qu'un paquet, sur un seul
canal : canal 37 au début du cycle, canal 38 au tiers, canal 39 aux deux tiers. La pile du tag (600 Ω) ne peut pas
payer trois paquets à la suite (`docs/ETUDE_RADIO_TAG.md`, § 1). Les trois paquets d'un cycle portent le même
compteur : un récepteur voit, comme avant, une trame par cycle sur chaque canal.

**Durée du cycle : propre à chaque tag.** Une demi-seconde, plus 1/1024 s (0,98 ms) par unité du numéro du tag
modulo 16 : 500 ms pour les tags 16, 32…, 500,98 ms pour les tags 1, 17…, jusqu'à 514,6 ms pour les tags 15, 31…
Deux tags de numéros différents modulo 16 ne restent ainsi jamais ensemble plus de deux cycles
(`docs/AMELIORATIONS.md`, § 13.5). Les récepteurs comptent les trames par leur compteur et n'ont pas à connaître cette
durée ; l'écoute à bande étroite la calcule de la même façon (`outils/bande_etroite/detecteur.py`).

**Variante d'essai à canal unique** (`canal.conf`, jamais publiée) : les trois paquets du cycle sur le canal 37, aux
mêmes instants et avec le même compteur. Le toit les reçoit tous quand il est réglé sur ce canal (commande `canal 37`,
plus bas) ; un récepteur qui tourne sur les trois canaux en reçoit un par cycle en moyenne, comme avec un tag normal.

Un seul champ « données du fabricant » :

| Octet | Contenu |
|---|---|
| 0-1 | identifiant de fabricant 0xFFFF (réservé aux essais) |
| 2-3 | « FR » (0x46 0x52) |
| 4 | version du format : 2 |
| 5 | numéro du tag (1 à 250) |
| 6 | compteur de trames (0 à 255), le même sur les trois canaux d'un cycle |
| 7 | pile : tension en dizaines de mV − 200 (ex. 95 = 2,95 V) |
| 8 | état, au format de l'appli (`calc/activite.ts`) : bit 7 = obscurité (au nid), bits 0-6 = température + 40 °C (0 = inconnue) |
| 9 | accusé d'ordre : numéro du dernier ordre exécuté (0 = aucun) |
| 10 | drapeaux : bit 0 = posé sur le chargeur, bit 1 = mode recherche, bits 2-3 = puissance d'émission (0 : +8 dBm, 1 : +4 dBm, 2 : 0 dBm), bits 4-7 = version du firmware du tag (6) |
| 11 | chrono du tag : durée codée de la période précédente — dehors : dernier séjour au nid ; au nid : dernière sortie |
| 12 | chrono du tag : durée codée écoulée dans l'état actuel (au nid ou dehors, bit 7 de l'état) |

Les récepteurs recopient l'octet d'état tel quel dans le champ `etat` des lignes R. Le nom BLE est absent : on ne perd
pas de place dans l'annonce, et le tag reste discret.

Ce que règle le tag lui-même :

- **Puissance** : +8, +4 ou 0 dBm. Elle part de la tension au repos (+8 dBm à partir de 2,7 V, +4 dBm à partir de
  2,6 V), baisse d'un cran dès que la tension passe sous 1,9 V pendant une émission, et remonte après une minute sans
  creux. Après une coupure d'alimentation, elle repart de 0 dBm. Les voies, le chef (omni), le portatif et la nacelle
  ajoutent `8 − puissance` au niveau reçu : les distances ne dérivent pas quand la pile baisse.
- **Rythme** : le tag n'a pas de quartz d'horloge. Il recale son oscillateur sur le quartz de la radio toutes les 4 s,
  à une place fixe du cycle (aux cinq sixièmes du cycle, un cycle sur 8) : le cycle a alors sa durée à 0,05 %
  près. Sous 2,5 V au repos, en mode recherche, la nuit au nid, sur le chargeur, ou si la tension faiblit pendant le
  calibrage, il y renonce : le cycle peut s'écarter de quelques pour cent.
- **Mode recherche** (ordre « rech », 10 min) : six trames par cycle au lieu de trois, soit 4 par seconde sur chaque
  canal, avec deux compteurs par cycle. Le firmware 5 annonçait 10 trames par seconde, que la pile ne peut pas payer.
- **Sur le chargeur** : un cycle toutes les 5 s, à 0 dBm. Le chargeur donne 3,0 V par 2,2 kΩ : un tag qui émet à plein
  régime ne s'y remplirait pas.
- **Pause la nuit** : après 1 h sans interruption dans le noir, un cycle toutes les 15 s, avec retour au rythme normal
  dès qu'il y a de la lumière.
- **Fin de vie** : sous 2,4 V (mesurés par paliers de 0,1 V), un cycle sur 3 ; sous 2,1 V, un sur 10 ; sous 2,0 V deux
  minutes de suite, extinction (le chargeur rallume le tag).
- **Chrono du tag** (toit et portatif 1.8.0) : le tag mesure lui-même ses périodes dans le noir et au jour, même hors
  de portée. Code d'une durée : 0 = inconnue ; 1 à 150 = secondes ; 151 à 254 = 150 s + 10 s par pas (1 190 s au
  plus) ; 255 = davantage. Le toit les ajoute à la fin de la ligne `R` (deux champs après `lp` ; 0 = pas entendu par
  l'antenne centrale dans la période : le bus des voies ne les porte pas). Le portatif les donne dans sa ligne `st`
  (`prec`, `cours`). L'appli en tire, au retour du frelon à l'appât, le séjour au nid et les deux trajets
  (`calc/activite.ts`, `sejourDuTag`), sans qu'aucun récepteur ait entendu le tag au nid.
- **Variante d'essai** (`rafale.conf`) : en plus, une rafale de porteuse pure de 0,25 ms par cycle, à 83 ms de la
  première trame, sur 2476 MHz + (numéro du tag modulo 3). Voir `docs/ESSAI_BANDE_ETROITE.md`.

**Émetteur d'essai** (`firmware/emetteur`, sur une carte voie) : il envoie ces mêmes trames, au même rythme, sous le
numéro 250 par convention, et écoute les ordres comme un tag. Il annonce toujours +8 dBm et une pile à 2,95 V ; sa
puissance réelle se règle par cavaliers (+8, 0, −8 ou −20 dBm), sa température est annoncée inconnue.

Côté récepteurs :

- **Écoute en 1M seul** (toit 1.9.0, voies 2.3.0, portatif 1.9.0, nacelle 1.3.0) : le tag n'émet plus en PHY codée,
  les récepteurs ne l'écoutent plus (`ECOUTE_CODEE` à 0 dans `firmware/commun/include/ecoute.h`). Ils écoutent le 1M en
  continu, au lieu d'y passer la moitié de leur temps.
- **Canal d'écoute commun** (toit 1.7.0, voies 2.2.0) : un tag envoie chaque trame sur les trois canaux d'annonce
  (2402, 2426 et 2480 MHz) et un récepteur n'en écoute qu'un à la fois. Chaque seconde, le chef fait passer l'omni et
  les 4 voies ensemble au canal suivant (commandes 0x14 à 0x16 du bus, commande « scan channel map » du contrôleur
  Nordic) : les antennes comparent alors des niveaux pris sur la même copie de la trame, à la même fréquence. Si une
  voie présente ne connaît pas la commande, toutes restent sur les trois canaux.
  Depuis le toit 1.9.0 et les voies 2.3.0 (protocole 5 du bus), le changement se fait **à l'impulsion SYNC** : le chef
  annonce le canal pendant une fenêtre, les voies et l'omni le prennent ensemble au début de la suivante. Chaque
  fenêtre de 200 ms se fait ainsi sur un seul canal, le même pour toutes les antennes. D'après le calcul
  (`outils/ecoute_recepteurs.py`, rien de mesuré), 97 % des trames du canal écouté sont alors reçues par les 4 voies,
  contre 82 % quand chaque voie change à son tour.
  Le portatif et la nacelle n'imposent pas leur canal : le contrôleur en change à chaque intervalle d'écoute (60 ms).
  Le tag au firmware 6 y est entendu zéro, une ou deux fois par cycle, deux trames par seconde en moyenne.
- **Canal fixe, pour l'essai du canal unique** (toit 1.9.0) : la commande `canal 37` (38 ou 39) tient l'omni et les
  4 voies sur ce canal au lieu d'en changer chaque seconde ; `canal 0` rend les trois, `canal` seul dit où on en est.
  La réponse arrive comme un message du toit (`K,ERR,…`). Le réglage n'est pas gardé au redémarrage.

**Ce qui a disparu avec le firmware 6 : la PHY codée.** Les firmwares 3 à 5 envoyaient aussi l'annonce en PHY codée S8
(« trame longue portée », une fois sur 10, ou une fois sur 2 après l'ordre « loin »), écoutaient les ordres dans ce
format, et les récepteurs passaient en écoute « loin » (PHY codée seule) après 10 s sans trame 1M. La carte V4.2 ne
peut émettre ces trames que sur une alimentation de laboratoire. Le code des récepteurs reste (`ECOUTE_CODEE` à 1 pour
le retrouver : écoute à deux formats, écoute « loin », commandes 0x12 et 0x13 du bus, relèvement des trames longue
portée, ordres diffusés aussi en PHY codée toutes les 50 ms). Avec le réglage par défaut, le champ `lp` des lignes
reste à 0.

## 2. Ordres aux tags (ping, rech, fin, off)

L'émetteur (chef du toit ou portatif) diffuse l'ordre pendant 60 s au plus, dans une annonce non connectable :

- sur son jeu d'annonce habituel, toutes les 100 ms ;
- et, depuis le toit 1.9.0 et le portatif 1.9.0, sur **4 jeux d'annonce supplémentaires à 20 ms** (l'intervalle le plus
  court que le Bluetooth permet) : un paquet toutes les 6 ms en moyenne sur chaque canal.

| Octet | Contenu |
|---|---|
| 0-1 | identifiant de fabricant 0xFFFF |
| 2-3 | « FO » (« Frelons Ordre ») |
| 4 | numéro du tag visé |
| 5 | numéro d'ordre (1 à 255, différent à chaque nouvel ordre) |
| 6 | ordre : 1 ping, 2 rech, 3 fin, 4 off (5 loin et 6 pres : firmwares 4 et 5 seulement) |
| 7-10 | 4 premiers octets de HMAC-SHA256 (clé du kit, octets 4 à 6) : seul le kit peut éteindre un tag. Avec un appareil sans code, ces 4 octets valent 0 |

**Écoute du tag (firmware 6).** La pile ne paie qu'une à deux millisecondes de réception d'affilée. Le tag ouvre donc
une fenêtre courte sur un canal d'annonce, à tour de rôle sur les trois :

- toutes les 2 s de jour et sur le chargeur, toutes les 4 s après une heure au nid, chaque seconde en mode recherche ;
  jamais sous 2,5 V au repos ;
- la fenêtre part de 0,5 ms et s'allonge par pas de 0,25 ms tant que la tension reste au-dessus de 2,1 V pendant
  l'écoute, jusqu'à 1,5 ms (1,0 ms sous 2,7 V au repos). Une alerte : un pas en arrière, puis une minute de calme avant
  de retenter. Alerte à 0,5 ms : écoute suspendue une minute ;
- un paquet doit tomber en entier dans la fenêtre. Tirage au hasard (`firmware/essais/essai_tag.c`) : une fenêtre de
  1,5 ms sur cinq en reçoit un, l'ordre arrive en 9 s en moyenne, 1 sur 1 000 est perdu en 60 s ; à 1,0 ms, 15 s et
  3 % ; en mode recherche, 5 s. Avec un émetteur d'avant le 1.9.0 (un seul jeu à 100 ms), 7 ordres sur 10 sont perdus ;
- la signature n'est vérifiée que pour un ordre adressé à ce tag et pas encore accusé, 40 ms après l'écoute (le
  calcul prend une demi-milliseconde, que la pile ne doit pas payer au plus creux de la tension).

Quand il a exécuté un ordre, le tag en renvoie le numéro dans l'octet 9 de ses propres annonces. L'émetteur répond
alors à l'appli `K,TAG,<tag>,<ordre>,ok,<ms>`, ou `echec` au bout de 60 s.

- **ping** : l'accusé suffit. **rech** : mode recherche pendant 10 min. **fin** : fin du mode recherche.
- **off** : l'accusé part encore 5 s, puis le tag s'éteint ; le poser sur le chargeur le rallume. Un tag déjà sur le
  chargeur reste allumé.
- **loin**, **pres** : le toit 1.9.0 et le portatif 1.9.0 répondent `echec` tout de suite, sans rien diffuser. Un tag au
  firmware 6 qui les reçoit quand même ne les accuse pas.

Les firmwares 3 à 5 du tag écoutaient 30 ms toutes les 2 s (et 60 ms en PHY codée toutes les 8 s) : la pile ne peut
pas le payer.

## 3. Bus du toit : chef ↔ voies (I2C, 100 kHz)

Le connecteur JST PH 6 points porte : VSYS, RST, GND, SCL, SDA, SYNC. Adresse d'une voie : 0x30 + ID. L'ID (0 à 3)
est réglé par les cavaliers du connecteur J5 des cartes commandées (ponts de soudure JP1 à JP3 sur le script d'origine),
un cavalier posé valant 0 (`docs/MISE_EN_ROUTE.md`, « Toit : voies ») :

| ID | Voie |
|---|---|
| 0 | AV (avant) |
| 1 | DR (droite) |
| 2 | AR (arrière) |
| 3 | GA (gauche) |

**SYNC** : le chef envoie une impulsion de 100 µs toutes les 200 ms. Chaque voie clôt alors sa fenêtre de mesure et
prépare un rapport. Les 4 voies mesurent ainsi exactement sur la même fenêtre.

**RST** : relié au RESET de toutes les voies. Le chef le tient à l'état haut. Une impulsion basse de 10 ms redémarre
les 4 voies. Le chef l'envoie à son démarrage et, depuis le toit 1.9.0, quand une voie est muette ou que le bus est
bloqué (« Voie muette, bus bloqué », plus bas).

Le chef écrit un octet de commande, puis lit la réponse :

| Commande | Réponse |
|---|---|
| 0x01 INFO | 8 octets : version du firmware, protocole du bus (5 pour les voies 2.3.0), ID, cause du dernier redémarrage (masque hwinfo de Zephyr sur un octet ; le blocage du processeur, bit 8, passe en bit 6), temps depuis le démarrage (s, 4 octets LE) |
| 0x02 RAPPORT | 1 octet n (au plus 12), 1 octet numéro de fenêtre, puis n × 7 octets : tag, RSSI max (int8), RSSI moyen (int8), nombre de trames, dernier compteur du tag, état du tag, pile du tag |
| 0x03 RAPPORT_LP | même format, trames en PHY codée (longue portée) seulement |
| 0x12 ECOUTE_LOIN | (protocole 3 des voies) aucune : la voie n'écoute plus que la PHY codée ; répétée toutes les 2 s |
| 0x13 ECOUTE_DOUBLE | aucune : retour à l'écoute des deux formats (aussi sans SYNC du chef depuis 2 s) |
| 0x14 à 0x16 CANAL_37 à CANAL_39 | (protocole 4 des voies, 2.2.0) aucune : la voie n'écoute plus que ce canal d'annonce |
| 0x17 CANAL_TOUS | aucune : retour aux trois canaux à tour de rôle (aussi sans SYNC du chef depuis 2 s) |
| 0x10 MAJ | la voie passe 10 min en mode mise à jour (nom `VOIE-AV-MAJ`…, SMP), puis redémarre |
| 0x11 RAZ | redémarrage de la voie |

**Protocole 5 (voies 2.3.0).** Une commande d'écoute (0x12 à 0x17) n'est plus appliquée par chaque voie à son tour
(dans les 200 ms) mais à l'impulsion SYNC suivante, par les 4 voies ensemble ; le chef (1.9.0) fait de même pour l'omni. Sans `ECOUTE_CODEE`, la
voie n'écoute que le 1M : les commandes 0x12 et 0x13 ne lui font rien changer, et le chef ne lit plus les rapports
longue portée (0x03). Une voie d'un protocole plus ancien (2.2.0) écoute encore deux formats et change de canal à son
tour : le toit marche, moins bien, et le chef le signale à l'appli par une ligne `K,ERR,voie … a mettre a jour`.

Le chef lit les 4 rapports juste après chaque SYNC. Une voie qui ne répond pas est comptée absente dans `voiesOk` de la ligne S.
Si une voie redémarre (sa cause de redémarrage change), le chef envoie la ligne `E,voie,...`.

Un rapport complet fait 86 octets (2 + 12 tags × 7). Le pilote I2C de la voie doit pouvoir le contenir : son tampon est
de 96 octets depuis les voies 2.3.0. Avec les 64 octets par défaut des versions 2.0.0 à 2.2.0, un rapport de 9 tags ou
plus n'est pas préparé, la voie retient l'horloge du bus et plus aucune voie n'est lisible.

**Voie muette, bus bloqué (toit 1.9.0).** Le chef relance les 4 voies par RST (la ligne est commune), et le dit à
l'appli et à l'écran par une ligne `K,ERR`.

- **Voie sourde aux impulsions SYNC.** Le numéro de fenêtre d'un rapport avance à chaque impulsion reçue par la voie.
  S'il n'a pas bougé depuis la lecture précédente, la voie rend le rapport de la fenêtre d'avant : le chef ne le
  compte pas, comme si elle n'avait pas répondu.
- **Voie muette.** Après 5 lectures sans rapport valable (1 s), la voie est absente de `voiesOk`. Si elle avait déjà
  répondu depuis le démarrage du chef et qu'elle se tait 10 s : `K,ERR,voie AV sans reponse : relance des 4 voies`,
  puis l'impulsion RST. Une relance toutes les 5 min au plus. Après 3 relances sans effet :
  `K,ERR,voie AV toujours sans reponse apres 3 relances`, et le chef n'y touche plus tant que la voie n'a pas
  répondu de nouveau. Une voie jamais vue (non branchée) ne déclenche rien.
- **Bus bloqué.** Une voie absente ne répond pas à son adresse, et l'échec revient en moins d'une milliseconde. Quand
  une ligne du bus est tenue, l'échange met 500 ms à échouer. Le chef suspend alors tous les échanges pendant 2 s (sa
  boucle garde son rythme) et relance les voies tout de suite : `K,ERR,bus des voies bloque : relance des 4 voies`.
  Puis toutes les 10 s, 3 fois au plus, et `K,ERR,bus des voies toujours bloque apres 3 relances`.
- **Mise à jour.** Après la commande MAJ, aucune relance pendant 15 min : une voie qui installe sa nouvelle image se
  tait une demi-minute, et une relance couperait l'envoi en cours vers les autres.

**Image d'une voie (voies 2.3.0).** Après une mise à jour, la voie ne valide sa nouvelle image auprès de MCUboot qu'une
fois son écoute lancée, une impulsion SYNC reçue et un rapport lu par le chef. Une image qui n'y arrive pas n'est pas
gardée : l'ancienne revient au redémarrage suivant, que la relance ci-dessus provoque. Si le Bluetooth ne démarre pas,
la voie attend son chien de garde (4 s).

La voie omni est le module du chef lui-même : il fait la même mesure de son côté, rangée à l'indice 4 dans la ligne R.

## 4. Nids diffusés entre le toit et le portatif

Ces annonces non connectables durent 15 min et se répètent toutes les 100 ms. Elles portent les données du fabricant
0xFFFF puis :

| Octets | Contenu |
|---|---|
| 2-3 | « FN » : nid envoyé par le toit (commande `nid`) ; « FP » : nid estimé par le portatif |
| 4 | tag |
| 5-8 | latitude (int32, 1e-7 degré, LE) |
| 9-12 | longitude (int32, 1e-7 degré, LE) |
| 13-14 | erreur (m, uint16 LE) |

Le chef relaie les annonces « FP » vers l'appli en ligne `N,P,tag,lat,lon,err`.

## 5. Liaison LoRa nacelle → dos de l'écran (SOL)

Les deux cartes portent un E22-900M22S (SX1262, TCXO commandé par DIO3 à 1,8 V, émission par DIO2). Les réglages
sont dans `firmware/commun/include/air.h` :

- fréquence 869,525 MHz (bande g3 : 500 mW et 10 % du temps d'émission permis) ;
- LoRa SF7, largeur de bande 500 kHz, CR 4/5, préambule de 8, CRC ;
- mot de synchronisation privé ;
- puissance : 22 dBm pour la nacelle et, depuis la 1.3.0, pour les accusés du SOL (14 dBm avant).

**Trame de la nacelle** (toutes les 500 ms, 15 à 23 ms d'émission), en petit-boutiste :

| Octets | Champ |
|---|---|
| 1 | 0xF7 |
| 1 | type : `D` trame courante, `d` trame rejouée |
| 1 | session (tirée au démarrage de la nacelle) |
| 2 | numéro de trame |
| 2 | plus ancienne trame encore rejouable |
| 4 + 4 | latitude, longitude (int32, 1e-7°) |
| 4 | altitude GPS (int32, cm) |
| 1 | drapeaux : bit 0 GPS valide, bit 1 balise (nacelle posée à l'appât), bit 2 mode longue portée (les 3 numéros d'avant n'existent pas) |
| 1 | satellites |
| 1 | LiPo (%) |
| 1 | n, nombre de tags (8 au plus, les plus forts) |
| 3 × n | id, niveau max (int8, dBm), nombre de trames entendues dans la période |

**Accusé du SOL**, envoyé dès la réception d'une trame `D` (la nacelle écoute 90 ms) :

| Octets | Champ |
|---|---|
| 1 | 0xF7 |
| 1 | `A` |
| 1 | session |
| 2 | `cont` : tout est reçu jusqu'à ce numéro |
| 2 | dernier numéro reçu |
| 8 | masque : le bit i indique que la trame `cont+2+i` est déjà reçue |
| 1 | SNR de la dernière trame reçue (dB, signé) |

**LoRa adaptatif.** Sous −3 dB de SNR (accusé du SOL), ou sans accusé depuis 6 s, la nacelle passe en SF9. La portée double,
avec une trame toutes les 2 s et une fenêtre d'écoute de 250 ms. Elle repasse en SF7 au-dessus de +5 dB.

- **Numérotation en SF9** : le numéro avance de 4 par trame, ce qui fait toujours 500 ms par numéro pour l'appli (`heureDeSeq`).
  Le drapeau « longue portée » dit au SOL que les 3 numéros sautés n'ont jamais été émis.
- **Écoute du SOL** : sans trame depuis 3 s, il écoute SF7 et SF9 à tour de rôle, et il répond dans le facteur de la trame reçue.

**Rattrapage.** La nacelle garde ses 1024 dernières trames, soit 8,5 minutes. Après chaque accusé, elle rejoue au plus
2 trames manquantes, de la plus ancienne à la plus récente. Une même trame n'est pas rejouée deux fois en moins de 3 s.
Pour le SOL, ce qui est plus ancien que la plus ancienne trame rejouable est perdu.

**Temps d'émission** (nacelle 1.3.0). La bande permet 10 % du temps. La nacelle tient un compte : il se remplit de
9,5 % du temps qui passe, avec un quart de seconde d'émission d'avance au plus, et chaque trame émise y prend sa
durée (15 ms sans tag, 23 ms avec 8 tags en SF7 ; 77 ms au plus en SF9). La trame courante part toujours ; une trame
rejouée ne part que si le compte la couvre. L'accusé du SOL dure 13 ms (41 ms en SF9), soit 2,6 % du temps.

**Relais.** Le SOL relaie en Bluetooth (« SOL-Frelons ») chaque trame qu'il n'avait pas déjà reçue, sous la forme de
la ligne `D` ou `d` de `appli/src/calc/vol.ts`. Il y ajoute le niveau et le rapport signal/bruit LoRa mesurés à la
réception. Toutes les 5 s, il envoie aussi la ligne `P,pile_pct,usb,mV,0`.
