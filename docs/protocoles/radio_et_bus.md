# Protocoles internes du kit (version 2, reconstruite en décembre 2026)

Les lignes échangées avec l'appli et l'écran (`appli/src/proto/toit.ts`, `portatif.ts`, `calc/vol.ts`) font
référence et ne changent pas. Ce document décrit ce que l'appli ne voit pas :
- l'annonce radio des tags ;
- les ordres envoyés aux tags ;
- le bus entre le chef du toit et ses voies.

## 1. Annonce des tags (BLE 1M, non connectable)

Toutes les 500 ms par défaut, sur les 3 canaux d'annonce, puissance +4 dBm. Un seul champ « données du fabricant » :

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
| 10 | drapeaux : bit 0 = posé sur le chargeur, bit 1 = mode recherche, bits 4-7 = version du firmware du tag |

Les récepteurs recopient l'octet d'état tel quel dans le champ `etat` des lignes R. Le nom BLE est absent : on ne perd pas de place dans l'annonce, et le tag reste discret.

En **mode recherche** (ordre « rech », 10 min), le tag annonce toutes les 100 ms à +8 dBm.

## 2. Ordres aux tags (ping, rech, fin, off)

L'émetteur (chef du toit ou portatif) diffuse pendant 60 s au plus, toutes les 100 ms, une annonce non connectable :

| Octet | Contenu |
|---|---|
| 0-1 | identifiant de fabricant 0xFFFF |
| 2-3 | « FO » (« Frelons Ordre ») |
| 4 | numéro du tag visé |
| 5 | numéro d'ordre (1 à 255, différent à chaque nouvel ordre) |
| 6 | ordre : 1 ping, 2 rech, 3 fin, 4 off |
| 7-10 | 4 premiers octets de HMAC-SHA256 (clé du kit, octets 2 à 6) : seul le kit peut éteindre un tag. Avec un appareil sans code, ces 4 octets valent 0 |

Après chaque annonce, le tag écoute 30 ms, toutes les 2 s. Quand il a exécuté un ordre, il en renvoie le numéro dans
l'octet 9 de ses propres annonces. L'émetteur répond alors à l'appli `K,TAG,<tag>,<ordre>,ok,<ms>`, ou `echec` au bout de 60 s.

## 3. Bus du toit : chef ↔ voies (I2C, 100 kHz)

Le connecteur JST PH 6 points porte : VSYS, RST, GND, SCL, SDA, SYNC. Adresse d'une voie : 0x30 + ID. L'ID (0 à 3)
est réglé par les ponts JP1 à JP3 :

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
| 0x01 INFO | 8 octets : version du firmware, protocole (2), ID, cause du dernier redémarrage, temps depuis le démarrage (s, 4 octets LE) |
| 0x02 RAPPORT | 1 octet n (au plus 12), 1 octet numéro de fenêtre, puis n × 7 octets : tag, RSSI max (int8), RSSI moyen (int8), nombre de trames, dernier compteur du tag, état du tag, pile du tag |
| 0x03 RAPPORT_LP | même format, trames en PHY codée (longue portée) seulement |
| 0x10 MAJ | la voie passe 10 min en mode mise à jour (nom `VOIE-AV-MAJ`…, SMP), puis redémarre |
| 0x11 RAZ | redémarrage de la voie |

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
