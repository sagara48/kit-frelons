# Protocoles internes du kit (version 2, reconstruite en décembre 2026)

Les lignes échangées avec l'appli et l'écran (`appli/src/proto/toit.ts`, `portatif.ts`, `calc/vol.ts`) font
référence et ne changent pas. Ce document décrit ce que l'appli ne voit pas :
- l'annonce radio des tags ;
- les ordres envoyés aux tags ;
- le bus entre le chef du toit et ses voies.

## 1. Annonce des tags (BLE 1M, non connectable)

Toutes les 500 ms par défaut, sur les 3 canaux d'annonce. La puissance dépend de la pile (+8 dBm à partir de 50 %, +4 dBm à
partir de 16 %, 0 dBm en dessous). Un seul champ « données du fabricant » :

| Octet | Contenu |
|---|---|
| 0-1 | identifiant de fabricant 0xFFFF (réservé aux essais) |
| 2-3 | « FR » (0x46 0x52) |
| 4 | version du format : 2 |
| 5 | numéro du tag (1 à 250) |
| 6 | compteur de trames (0 à 255, + 1 à chaque annonce) |
| 7 | pile : tension en dizaines de mV − 200 (ex. 100 = 3,00 V) |
| 8 | état, au format de l'appli (`calc/activite.ts`) : bit 7 = obscurité (au nid), bits 0-6 = température + 40 °C (0 = inconnue) |
| 9 | accusé d'ordre : numéro du dernier ordre exécuté (0 = aucun) |
| 10 | drapeaux : bit 0 = posé sur le chargeur, bit 1 = mode recherche, bits 2-3 = puissance d'émission (0 : +8 dBm, 1 : +4 dBm, 2 : 0 dBm), bits 4-7 = version du firmware du tag |
| 11 | (tag firmware 5) chrono du tag : durée codée de la période précédente — dehors : dernier séjour au nid ; au nid : dernière sortie |
| 12 | (tag firmware 5) chrono du tag : durée codée écoulée dans l'état actuel (au nid ou dehors, bit 7 de l'état) |

Les récepteurs recopient l'octet d'état tel quel dans le champ `etat` des lignes R. Le nom BLE est absent : on ne perd pas de place dans l'annonce, et le tag reste discret.

En **mode recherche** (ordre « rech », 10 min), le tag annonce toutes les 100 ms à +8 dBm.

Le firmware 3 du tag ajoute :

- **Niveaux ramenés à +8 dBm** : les voies, le chef (omni), le portatif et la nacelle ajoutent `8 − puissance` au niveau reçu.
  Les distances ne dérivent donc pas quand la pile baisse.
- **Trame longue portée** : la même annonce part aussi en PHY codée S8 (annonce étendue), 10 fois moins souvent que
  l'annonce 1M. La portée est environ 4 fois plus grande. Les récepteurs la reconnaissent au PHY.
  Ordre « loin » (tag firmware 4) : une fois sur 2 au lieu d'une sur 10, soit une trame longue portée par seconde,
  jusqu'à l'ordre « pres », à l'extinction, ou au bout de 2 h (firmware 5). Coût estimé : environ un tiers d'autonomie en moins (à mesurer).
- **Écoute des récepteurs** (`firmware/commun/include/ecoute.h`). Depuis le toit 1.9.0, les voies 2.3.0, le portatif
  1.9.0 et la nacelle 1.3.0, le réglage par défaut est **1M seul** : le récepteur n'écoute que le format 1M, sans
  interruption. C'est le réglage des tags qui n'émettent pas en PHY codée (tag d'essai, firmware 6).
  Commande `ecoute 1m` ou `ecoute auto` sur le toit et le portatif (menu du portatif aussi) ; le réglage est gardé. Le
  toit le rappelle en 9ᵉ champ de sa ligne `C`, le portatif dans le champ `ecoute` de sa ligne `ver` (0 = 1M seul,
  1 = automatique). La nacelle n'a pas de réglage : 1M seul.
- **Écoute automatique, dite « loin »** (réglage `ecoute auto` ; seul comportement avant les versions ci-dessus) : pour
  des tags qui émettent aussi en PHY codée. À deux formats, la radio d'un récepteur partage son temps et manque environ
  une trame sur deux, dans chaque format. Après 10 s sans aucune trame 1M d'un tag, le récepteur n'écoute plus que la PHY
  codée. Retour à l'écoute double sur une trame codée forte (−85 dBm : le tag est assez près pour le 1M) ou au bout de
  60 s (pour 10 s au moins : un tag d'avant le firmware 3 n'émet qu'en 1M). Sur le toit, le chef décide pour l'omni et
  les 4 voies ensemble (commandes 0x12 / 0x13 du bus) : les 4 voies entendent alors la même trame, et la ligne `R` d'une
  trame longue portée porte un relèvement (qualité moins 10, 60 au plus) au lieu de −1.
  **Un tag sans PHY codée est inaudible jusqu'à 60 s de suite avec ce réglage.**
- **Canal d'écoute commun** (toit 1.7.0, voies 2.2.0) : un tag envoie chaque trame sur les trois canaux d'annonce
  (2402, 2426 et 2480 MHz) et un récepteur n'en écoute qu'un à la fois. Chaque seconde, le chef fait passer l'omni et
  les 4 voies ensemble au canal suivant (commandes 0x14 à 0x16 du bus, commande « scan channel map » du contrôleur
  Nordic) : les antennes comparent alors des niveaux pris sur la même copie de la trame, à la même fréquence. Si une
  voie présente ne connaît pas la commande, toutes restent sur les trois canaux.
  Depuis le toit 1.9.0 et les voies 2.3.0, le changement se fait **à l'impulsion SYNC** : le chef annonce le canal
  pendant une fenêtre, les voies et l'omni le prennent ensemble au début de la suivante. Chaque fenêtre de 200 ms se
  fait ainsi sur un seul canal, le même pour toutes les antennes.
- **Canal imposé sur le portatif et la nacelle** (portatif 1.9.0, nacelle 1.3.0, en 1M seul) : eux aussi imposent leur
  canal d'annonce et en changent chaque seconde. Un tag qui émet un canal à la fois (firmware 6 : les trois canaux à
  167 ms d'intervalle) est alors entendu une fois par cycle, à coup sûr ; avec un canal changé à chaque intervalle
  d'écoute de 60 ms, il l'était zéro, une ou deux fois.
- **Chrono du tag** (tag firmware 5, toit et portatif 1.8.0) : le tag mesure lui-même ses périodes dans le noir et au
  jour, même hors de portée. Code d'une durée : 0 = inconnue ; 1 à 150 = secondes ; 151 à 254 = 150 s + 10 s par pas
  (1 190 s au plus) ; 255 = davantage. Un récepteur plus ancien ignore ces deux octets (il lit les 11 premiers).
  Le toit les ajoute à la fin de la ligne `R` (deux champs après `lp` ; 0 = pas entendu par l'antenne centrale dans la
  période : le bus des voies ne les porte pas). Le portatif les donne dans sa ligne `st` (`prec`, `cours`).
  L'appli en tire, au retour du frelon à l'appât, le séjour au nid et les deux trajets (`calc/activite.ts`,
  `sejourDuTag`), sans qu'aucun récepteur ait entendu le tag au nid.
- **Ordres en longue portée** (toit et portatif 1.7.0, tag firmware 4) : l'annonce d'un ordre part aussi en PHY codée
  (annonce étendue, toutes les 50 ms) ; le tag écoute ce format 60 ms toutes les 8 s, en plus de ses 30 ms toutes les
  2 s en 1M. Un ordre porte ainsi aussi loin que les trames longue portée du tag.
- **Pause la nuit** : après 1 h sans interruption dans le noir, une annonce toutes les 15 s, avec retour au rythme normal dès
  qu'il y a de la lumière.
- **Fin de vie** : sous 2,4 V (mesurés par paliers de 0,1 V), l'intervalle est multiplié par 3 ; sous 2,1 V, par 10.

## 2. Ordres aux tags (ping, rech, fin, off, loin, pres)

L'émetteur (chef du toit ou portatif) diffuse pendant 60 s au plus, toutes les 100 ms, une annonce non connectable :

| Octet | Contenu |
|---|---|
| 0-1 | identifiant de fabricant 0xFFFF |
| 2-3 | « FO » (« Frelons Ordre ») |
| 4 | numéro du tag visé |
| 5 | numéro d'ordre (1 à 255, différent à chaque nouvel ordre) |
| 6 | ordre : 1 ping, 2 rech, 3 fin, 4 off, 5 loin, 6 pres (tag firmware 4, toit et portatif 1.6.0) |
| 7-10 | 4 premiers octets de HMAC-SHA256 (clé du kit, octets 2 à 6) : seul le kit peut éteindre un tag. Avec un appareil sans code, ces 4 octets valent 0 |

Après chaque annonce, le tag écoute 30 ms, toutes les 2 s. Quand il a exécuté un ordre, il en renvoie le numéro dans
l'octet 9 de ses propres annonces. L'émetteur répond alors à l'appli `K,TAG,<tag>,<ordre>,ok,<ms>`, ou `echec` au bout de 60 s.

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

**RST** : relié au RESET de toutes les voies. Le chef le tient à l'état haut. Une impulsion basse de 10 ms redémarre les 4 voies.

Le chef écrit un octet de commande, puis lit la réponse :

| Commande | Réponse |
|---|---|
| 0x01 INFO | 8 octets : version du firmware, protocole (2), ID, cause du dernier redémarrage (masque hwinfo de Zephyr sur un octet ; le blocage du processeur, bit 8, passe en bit 6), temps depuis le démarrage (s, 4 octets LE) |
| 0x02 RAPPORT | 1 octet n (au plus 12), 1 octet numéro de fenêtre, puis n × 7 octets : tag, RSSI max (int8), RSSI moyen (int8), nombre de trames, dernier compteur du tag, état du tag, pile du tag |
| 0x03 RAPPORT_LP | même format, trames en PHY codée (longue portée) seulement |
| 0x12 ECOUTE_LOIN | (protocole 3 des voies) aucune : la voie n'écoute plus que la PHY codée ; répétée toutes les 2 s |
| 0x13 ECOUTE_DOUBLE | aucune : écoute des deux formats (c'était l'écoute par défaut jusqu'au protocole 4) |
| 0x14 à 0x16 CANAL_37 à CANAL_39 | (protocole 4 des voies, 2.2.0) aucune : la voie n'écoute plus que ce canal d'annonce |
| 0x17 CANAL_TOUS | aucune : retour aux trois canaux à tour de rôle (aussi sans SYNC du chef depuis 2 s) |
| 0x18 ECOUTE_1M | (protocole 5 des voies, 2.3.0) aucune : la voie n'écoute que le 1M, sans interruption. C'est son écoute par défaut, au démarrage et sans SYNC du chef depuis 2 s ; une voie plus ancienne ignore la commande |
| 0x10 MAJ | la voie passe 10 min en mode mise à jour (nom `VOIE-AV-MAJ`…, SMP), puis redémarre |
| 0x11 RAZ | redémarrage de la voie |

**Protocole 5 (voies 2.3.0).** Une commande d'écoute (0x12 à 0x18) n'est plus appliquée à sa réception mais à
l'impulsion SYNC suivante, par les 4 voies ensemble. Le chef (1.9.0) fait de même pour l'omni. En 1M seul, il ne lit
plus les rapports longue portée (0x03). Avec une voie d'un protocole plus ancien, il lui demande l'écoute double et le
signale à l'appli par une ligne `K,ERR,voie … a mettre a jour`.

Le chef lit les 4 rapports juste après chaque SYNC. Une voie qui ne répond pas est comptée absente dans `voiesOk` de la ligne S.
Si une voie redémarre (sa cause de redémarrage change), le chef envoie la ligne `E,voie,...`.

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
- puissance : 22 dBm pour la nacelle, 14 dBm pour les accusés du SOL.

**Trame de la nacelle** (toutes les 500 ms, 14 à 22 ms d'émission), en petit-boutiste :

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

**Relais.** Le SOL relaie en Bluetooth (« SOL-Frelons ») chaque trame qu'il n'avait pas déjà reçue, sous la forme de
la ligne `D` ou `d` de `appli/src/calc/vol.ts`. Il y ajoute le niveau et le rapport signal/bruit LoRa mesurés à la
réception. Toutes les 5 s, il envoie aussi la ligne `P,pile_pct,usb,mV,0`.
