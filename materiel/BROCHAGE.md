# Brochage des cartes (retrouvé à partir des fichiers de fabrication)

Les fichiers de conception d'origine sont perdus. Il n'existe pas de projet KiCad : les cartes ont été dessinées par script,
et seuls restent les Gerber, les perçages, les nomenclatures et les fichiers de placement envoyés à PCBWay (commande W1173826AS3).
Le câblage ci-dessous a été retrouvé en suivant le cuivre :

- chaque îlot de cuivre de chaque couche ;
- les trous métallisés, qui relient les couches entre elles ;
- les pastilles (couche de pâte) et le placement des composants.

Les outils sont dans `outils/` (`nets.py`, `e73.py`).

**Module E73-2G4M08S1CX (nRF52840).** La numérotation des 43 pastilles suit la notice Ebyte. Elle est confirmée sur les deux
cartes par les broches dont le rôle est sûr :

| Pastille | Rôle | Relié à |
|---|---|---|
| 19, 23 (et 25/26) | VDD | 3V3 |
| 5, 21, 24 | GND | masse |
| 27 | VBUS | VBUS de l'USB-C |
| 29, 31 | D-, D+ | USB-C |
| 37, 39 | SWDIO, SWCLK | connecteur SWD |

La pastille 25 (DCCH) est reliée au 3V3 sur toutes les cartes. C'est voulu, d'après le script de la carte voie.
La pastille 26 (RESET, P0.18) n'est câblée que sur la voie : elle y sert de reset commandé par le chef.

Les cartes à module E73 sont toutes vues de la même façon, module tourné de 180°. La position de chaque pastille est dans `outils/e73.py`.

## Toit, carte chef (`toit_chef`, 112 × 84 mm)

| Fonction | Broche nRF52840 | Remarque |
|---|---|---|
| Bus I2C des voies : SDA | P0.04 | rappel 2,2 kΩ (R11) au 3V3, commun aux 4 connecteurs J3 à J6 |
| Bus I2C des voies : SCL | P0.12 | rappel 2,2 kΩ (R10) au 3V3 |
| SYNC des voies | P0.03 | top de départ commun aux 4 voies |
| RESET des voies | P0.28 | relié à la broche RESET (P0.18) des 4 voies : à tenir haut, bas = reset |
| GPS ATGM336H, TXD → nRF | P0.10 (NFC2) | il faut `CONFIG_NFCT_PINS_AS_GPIOS` |
| GPS ATGM336H, RXD ← nRF | P1.06 | |
| Mémoire W25Q32 : CS | P0.06 | |
| Mémoire W25Q32 : SCK | P0.08 | |
| Mémoire W25Q32 : MOSI (DI) | P1.09 | |
| Mémoire W25Q32 : MISO (DO) | P0.26 | WP et HOLD au 3V3 |
| LED rouge | P0.02 | active à l'état haut, 1 kΩ |
| Bouton SW1 | P0.29 | vers la masse : rappel interne |
| Tension de l'accu 18650 | P0.30 (AIN6) | pont 1 MΩ / 1 MΩ, soit la moitié de la tension |
| Charge en cours (TP4056 CHRG) | P1.11 | collecteur ouvert, bas pendant la charge : rappel interne |
| Présence de l'alimentation | VBUS (détection USB) | contact coupé = plus de VBUS |
| Antenne | IPEX du module | antenne omni (la « voie omni ») |

Connecteurs des voies J3 à J6 (JST PH 6 points, câble droit), même brochage que J3 sur la voie (`toit_voie/voie_pcb.py`) :

| Broche | Signal |
|---|---|
| 1 | VSYS (USB ou accu, avant le 3,3 V) |
| 2 | RST |
| 3 | GND |
| 4 | SCL |
| 5 | SDA |
| 6 | SYNC |

## Toit, carte voie (`toit_voie`, × 4 identiques)

Source : le script de dessin `toit_voie/voie_pcb.py` (avec les noms des signaux), la nomenclature et le placement, puis les
Gerber de la commande (`toit_voie/gerber/`). Ceux-ci portent, à la place des ponts de soudure JP1 à JP3 du script, un
connecteur J5 à 2 × 3 broches : l'identité se règle par des cavaliers, sans soudure.

| Fonction | Broche nRF52840 | Remarque |
|---|---|---|
| I2C esclave : SDA | P0.04 | adresse 0x30 + ID |
| I2C esclave : SCL | P0.12 | |
| SYNC (venant du chef) | P0.03 | |
| ID bit 0 (J5, paire de droite) | P1.11 | cavalier vers la masse = 0 ; rappel interne, sans cavalier = 1 |
| ID bit 1 (J5, paire du milieu) | P1.10 | |
| ID bit 2 (J5, paire de gauche) | P0.28 | carte vue de dessus, SMA en haut |
| LED d'activité | P0.29 | active à l'état haut, 1 kΩ |
| RESET | P0.18 (pastille 26) | relié au RST du connecteur |
| Préampli SKY65405 | toujours alimenté | SMA (panneau patch) → préampli → U.FL → IPEX du module |

## Portatif (`recepteur_v21`, 72 × 140 mm)

| Fonction | Broche nRF52840 | Remarque |
|---|---|---|
| Écran TFT 2" (J2) : DIN (MOSI) | P1.04 | bus SPI partagé avec la mémoire |
| Écran : CLK | P1.02 | |
| Écran : CS | P0.13 | |
| Écran : DC | P0.22 | |
| Écran : RST | P0.24 | |
| Écran : rétroéclairage BL | P1.00 | |
| Mémoire W25Q32 : CS | P0.06 | même bus SPI que l'écran |
| Mémoire W25Q32 : MISO (DO) | P0.26 | |
| Bus I2C : SDA ou SCL | P0.04 | rappel 4,7 kΩ (R12) |
| Bus I2C : SCL ou SDA | P0.12 | rappel 4,7 kΩ (R13). Sur le bus : boussole IIS2MDC (0x1E), horloge PCF8563 (0x51), jauge MAX17048 (0x36) |
| GPS ATGM336H, TXD → nRF | P0.10 (NFC2) | il faut `CONFIG_NFCT_PINS_AS_GPIOS` |
| GPS ATGM336H, RXD ← nRF | P1.06 | |
| Choix de l'antenne GPS (U12) | P1.09 | 1 = antenne céramique ANT1, 0 = SMA externe J6 |
| Aiguillage RF côté module (U15, J8) | P0.09 (NFC1) | 1 = sortie du préampli (et préampli allumé), 0 = direct |
| Aiguillage RF côté antenne (U13, J7) | P0.15 | 1 = direct, 0 = entrée du préampli |
| Bouton SW1 | P1.10 | vers la masse |
| Bouton SW2 | P0.03 | vers la masse |
| Bouton SW3 | P0.29 | vers la masse |
| Bouton SW4 | P0.31 | vers la masse |
| Buzzer MLT-8530 (transistor Q1) | P1.13 | PWM vers 2,7 kHz |
| Vibreur (transistor Q2) | P0.02 | |
| LED rouge | P0.08 | |
| Capteur de lumière ALS-PT19 | P0.30 (AIN6) | |
| Tension de l'accu | P0.05 (AIN3) | pont 1 MΩ / 1 MΩ |
| Charge en cours (TP4056 CHRG) | P1.11 | bas pendant la charge |
| Survolteur SX1308 : marche | P0.28 | voir la remarque ci-dessous |

**Raccordement des antennes (important).** Le bloc préampli a été copié de la carte voie, mais il est branché à l'envers :
- son entrée est du côté de l'aiguillage U13, relié au U.FL J7 ;
- sa sortie est du côté de U15, relié à la SMA J8.

Sans retoucher le circuit, il suffit d'**inverser les câbles** :
- l'**antenne** se branche sur **J7 (U.FL)**, avec une rallonge U.FL → SMA femelle de traversée fixée dans le boîtier ;
- le **module** (IPEX) se branche sur **J8 (SMA)**, avec une rallonge IPEX → SMA mâle.

La sérigraphie « J8 SMA ANTENNE » est donc à ignorer. Le préampli est alimenté par P0.09 au travers de R19 : il n'est allumé
qu'en mode préampli.

Le survolteur 5 V (U9, L1, D3, C6, R14, R15) n'alimente rien : il est retiré de la nomenclature et du placement (BOM rév. B).

Voies RF avec ce raccordement (protocole de l'appli : 0 préampli, 1 direct, 2 atténuateur) :

| Voie | P0.09 | P0.15 |
|---|---|---|
| 0, préampli | 1 | 0 |
| 1, direct | 0 | 1 |
| 2, atténuateur | 0 | 0 |

L'atténuateur correspond aux deux aiguillages croisés : le signal ne passe que par la fuite des commutateurs, soit environ 25 dB de moins.

Points à vérifier sur la carte montée (le suivi du cuivre ne les explique pas) :

- la sortie du survolteur SX1308 ne va nulle part : il n'est pas monté (voir plus haut) ;
- R19 relie bien P0.09 à la broche de mise en marche du préampli : sa pastille touche celle du SKY65405.

## Nacelle du drone (`nacelle_drone`, 92 × 52 mm, 2 couches)

L'antenne patch 2,4 GHz est gravée sur la face inférieure.

| Fonction | Broche nRF52840 | Remarque |
|---|---|---|
| LoRa E22-900M22S (SX1262) : NSS | P0.22 | |
| LoRa : SCK | P0.24 | |
| LoRa : MOSI | P1.00 | |
| LoRa : MISO | P1.02 | |
| LoRa : NRST | P1.04 | |
| LoRa : BUSY | P1.06 | |
| LoRa : DIO1 (interruption) | P0.10 (NFC2) | `CONFIG_NFCT_PINS_AS_GPIOS` |
| LoRa : RXEN | P0.13 | TXEN est relié à DIO2 : le SX1262 commande lui-même l'émission (`DIO2 as RF switch`) |
| GPS ATGM336H, TXD → nRF | P0.01 (XL2) | pas de quartz 32 kHz : horloge basse fréquence interne (RC) |
| GPS, RXD ← nRF | P0.00 (XL1) | |
| Alimentation du GPS (transistor P Q2) | P1.13 | rappel 100 kΩ au 3V3 : haut = GPS éteint, bas = GPS allumé. VBAT du GPS sur le 3V3 (démarrage à chaud) |
| Bouton SW1 | P1.11 | vers la masse |
| LED | P1.10 | active à l'état haut, 1 kΩ |
| Charge en cours (TP4056 CHRG) | P0.28 | bas pendant la charge |
| Présence USB | VBUS | |

U.FL J2 : antenne GPS externe. Le U.FL J1 ne paraît relié à rien côté dessus : il sert sans doute au raccord avec l'antenne patch.

**Version V1.1** (fichiers de ce dossier) : ajout de la mesure de la LiPo, qui manquait. Pont 1 MΩ (R4) et 1 MΩ (R5),
plus 100 nF (C5), sous la carte, vers **P0.05 (AIN3)** : la tension lue est la moitié de celle de la LiPo.
Le cuivre a été modifié directement dans les Gerber (`outils/nacelle_v2.py`). Le contrôle des liaisons (`outils/comparer.py`)
ne montre aucune autre différence avec la V1.

| Fonction ajoutée | Broche |
|---|---|
| Tension de la LiPo (pont 1/2) | P0.05 (AIN3) |

## Dos de l'écran (`dos_ecran`, 142 × 52 mm, 4 couches) : récepteur SOL-Frelons et batterie de l'écran

| Fonction | Broche nRF52840 | Remarque |
|---|---|---|
| LoRa E22-900M22S : NSS | P1.11 | |
| LoRa : SCK | P1.10 | |
| LoRa : MOSI | P0.03 | |
| LoRa : MISO | P0.28 | |
| LoRa : NRST | P1.13 | |
| LoRa : BUSY | P0.02 | |
| LoRa : DIO1 | P0.29 | |
| LoRa : RXEN | P0.31 | TXEN relié à DIO2 |
| Survolteur 5 V de l'écran (SX1308 U9) : marche | P0.09 (NFC1) | alimente l'écran par l'USB-C J2 (sortie 5 V, CC 22 kΩ) |
| Tension des accus (2 × 18650) | P0.05 (AIN3) | pont 1 MΩ / 1 MΩ |
| Bouton SW1 | P0.24 | vers la masse |
| LED | P0.13 | active à l'état haut, 1 kΩ |
| Présence USB (charge par J1) | VBUS | |

## Tag V4.2 (`tag_v42`, nRF52820 WLCSP)

La V4.1 (`tag_v41`) avait une empreinte U1 en miroir : PCBWay n'a pas pu poser la puce (décembre 2026).
La V4.2 corrige l'empreinte (vue de dessus Nordic tournée de 90° ; bille A1 en haut à droite, rotation de pose 270)
et ne change rien d'autre : mêmes composants, pastilles du chargeur et du programmateur aux mêmes positions.
Contrôle : `python3 materiel/outils/verifier_wlcsp.py <F_Mask.gts> <x> <y>` (refuse la V4.1, accepte la V4.2).

Brochage tiré de la table Nordic (nRF52820 PS v1.5, section 7.1.2), conforme au firmware (`firmware/boards/frelons/frelons_tag`) :

| Fonction | Bille | Broche | Remarque |
|---|---|---|---|
| Phototransistor ALS-PT19 (émetteur, 10 MΩ vers GND) | C7 | P0.00 | lecture tout-ou-rien : le nRF52820 n'a pas de convertisseur analogique |
| Contact « chargeur » (3e pastille) | D7 | P0.01 | tiré au 3,0 V par 1 kΩ quand le tag est posé sur le chargeur |
| SWDIO / SWDCLK | G1 / G2 | | pastilles de programmation |

Sur la V4.1 (inutilisable) les deux signaux étaient inversés : phototransistor sur D7 (P0.01), contact sur C7 (P0.00).

Pastilles de contact du tag, au pas de 1,75 mm :

| Rangée | Pastilles |
|---|---|
| Rangée du chargeur | VDD (+ pile), GND, C7 |
| Pastilles SWD | SWDCLK, SWDIO |

## Chargeur 6 places (`chargeur6v3`, CH32V003F4P6)

Les révisions rev2 (fichiers de la commande) et rev3 donnent le même câblage du microcontrôleur.

Pour chaque place, 3 pointes :
- P1 : + de la pile du tag, par 2,2 kΩ depuis le 3,0 V. Elle va aussi à une entrée analogique : mesure de la présence et de la charge.
- P2 : GND.
- P3 : contact C7 du tag, par 1 kΩ vers le 3,0 V.

| Place | Mesure (P1) | LED |
|---|---|---|
| 1 | PD3 (A4) | PC7 |
| 2 | PD4 (A7) | PC6 |
| 3 | PD5 (A5) | PC5 |
| 4 | PD6 (A6) | PC4 |
| 5 | PA1 (A1) | PC3 |
| 6 | PA2 (A0) | PC0 |

| Autre fonction | Broche |
|---|---|
| Écran OLED (J2) : SDA | PC1 |
| Écran OLED : SCL | PC2 |
| Programmation (J3) | PD1 (SWIO) |

Brochage de J2 : SDA, SCL, 3V3, GND.

**Défaut des rev2 et rev3, corrigé en rev2.1** (`gerber_rev2.1/`) : sous la carte, la piste de la place 6 croisait celle
de la place 5, ce qui mettait PA1 et PA2 en court-circuit. En rev2.1 :
- les deux pistes sont redessinées sans croisement ;
- l'écart entre le cuivre et une pastille de J3 passe de 0,10 à 0,25 mm.

Le contrôle des liaisons ne montre aucune autre différence. La BOM et le CPL ne changent pas.

**Les cartes livrées sont en rev2 : il faut les réparer** (`rev2_reparation.png`, vue de dessous) :
1. Couper la piste juste sous la via de PA2, la plus à gauche des 5 vias vue de dessous.
2. Couper la piste verticale qui descend vers la via de la place 6.
3. Relier ces deux vias par un fil émaillé.

Après réparation : place 5 = PA1, place 6 = PA2. Le firmware vérifie au démarrage que les deux mesures sont bien séparées.

## Platine de programmation (`programmation`)

Elle ne porte pas de microcontrôleur, donc pas de firmware :
- USB-C → régulateur 3,0 V → LED ;
- 4 pointes : VDD, GND, SWDIO, SWDCLK, au pas de 1,75 mm comme les pastilles du tag ;
- connecteur Cortex 10 points 1,27 mm pour la sonde J-Link.

**Défaut de la rev2, corrigé en rev2.1** (`gerber_rev2.1/`) : les broches de masse 3, 5 et 9 du connecteur Cortex ne
touchaient leurs vias de masse que par un point (bord de la pastille tangent au cercle de la via). La liaison risquait de ne
pas exister sur la carte fabriquée. En rev2.1, un pont de cuivre de 0,5 mm les relie.

**Boîtier imprimé** : `boitier/` (fond, couvercle avec puits qui place le tag sur les pointes).

**J2 en miroir (rev2, rev2.1 et rev3, constaté le 13 décembre 2026)** : sur la carte, la broche 2 (SWDIO) est en dessous
de la broche 1 et la broche 3 à sa droite (vue de dessus, Y vers le haut) : 1 (31,46 ; 23,6), 2 (31,46 ; 20,4),
3 (32,73 ; 23,6). Le brochage Cortex vu de dessus place la broche 2 à droite de la broche 1 et la 3 en dessous : notre
empreinte en est l'image dans un miroir, et aucun sens de la fiche ne met la broche 1 de la sonde sur notre broche 1.
Symptôme : VTref à 0 V dans les deux sens (la broche 1 de la sonde tombe sur SWDIO, ou sur une masse). Contournement
sur la carte livrée : programmer par les quatre points de mesure (3V1 = VTref, GND, DIO = SWDIO, CLK = SWCLK), au
pas de 2,54 mm, avec une barrette de 4 broches soudée dans ces trous.

**Corrigé en rev2.2** (`gerber_rev2.2/`, produite par `outils/prog_rev22.py` depuis la rev2.1, `rev2.2_avant_apres.png`) :
les deux rangées de signaux sont échangées. Rangée du bas (Y = 20,4) : 1 VTref (3V1), 3, 5, 9 GND, 7 libre ; rangée du
haut (Y = 23,6) : 2 SWDIO, 4 SWCLK, 6, 8, 10 libres. Le 3V1 descend par X = 30,4 ; DIO et CLK passent sous la carte
entre deux paires de vias ; les masses du bas sont reliées par une piste et une via vers le plan ; les vias qui mettaient
les broches 6 et 10 à la masse sont supprimées ; point de la broche 1 en bas à gauche. Même placement de J2, même
liste de pièces. `brochages_cartes.py` décrit maintenant le connecteur vu de dessus (impaires en bas, 1 à gauche) :
il signale « MIROIR » sur la rev2 et la rev2.1 (écart connu) et « OK » sur la rev2.2.

**Carte livrée en rev2** (`rev2_verification.png`) : vérifier au multimètre la continuité entre les broches 3, 5 et 9 de J2 et la
masse. Si elle manque, faire une goutte de soudure entre chaque pastille et sa via.

**Pointes soudées sur la première platine (11 décembre 2026).** Deux photos de dessus, calées sur le cuivre (points de
mesure, vias, trou de fixation) : une fois retirés le décalage et le grossissement communs dus à la hauteur des
sommets (3,5 mm), l'écart de chaque sommet au motif du dessin est de 0,1 mm (DIO, CLK), 0,2 mm (3V1) et 0,2 à 0,3 mm
(GND), à ± 0,15 mm près ; les pastilles du tag font 0,9 mm, la limite est donc 0,45 mm. Après nettoyage du flux :
3,0 V entre 3V1 et GND, aucune continuité entre pointes voisines.

## Contrôle des autres cartes (1er décembre 2026)

Les liaisons de chaque carte ont été relues en suivant le cuivre :

| Carte | Points vérifiés | Résultat |
|---|---|---|
| Toit chef | chargeur TP4056 et protection DW01A + FS8205A, partage USB/accu par le transistor Q1, régulateur, pont de mesure, GPS, mémoire, USB | conforme |
| Dos de l'écran | chargeur et protection des 2 × 18650, survolteur 5 V réglé par R14/R15 (5,0 V), alimentation de l'écran par l'USB-C J2 (22 kΩ sur les CC = 1,5 A annoncés), LoRa, mesure | conforme |
| Tag V4.2 | quartz, découplages DEC1/DEC4/DEC6, antenne, capteur de lumière, contacts ; empreinte U1 vérifiée contre la table Nordic | conforme |

Remarques :
- **Toit chef** : les pastilles de R12 et de la grille de Q1 se touchent. Elles sont du même signal, il n'y a donc pas de défaut électrique.
- **Écarts de 0,07 mm** sur les connecteurs USB-C (toit, dos de l'écran, portatif) : ils séparent deux pastilles de masse de la même empreinte, sans conséquence.
- **Carte voie** : sans ses Gerber, seul son script a pu être relu. Le préampli y est bien dans le bon sens (antenne → préampli → module).

## Contrôle des empreintes et des brochages (2 décembre 2026)

Après l'empreinte en miroir du tag V4.1, toutes les cartes (hors programmation et chargeur) ont été relues **dans les
Gerber envoyés à PCBWay** : pour chaque composant à plusieurs broches, les 8 orientations possibles (4 rotations,
4 miroirs) de son brochage officiel sont essayées contre les pastilles et les liaisons cuivre (masse, 3,3 V, broches
du module E73 utilisées par le firmware). Une empreinte juste n'est compatible qu'avec des rotations.
Outil : `python3 materiel/outils/brochages_cartes.py` (fiches : manuels Ebyte E73 et E22, Nordic, ST, Skyworks, pSemi…).

| Carte | Composants vérifiés | Résultat |
|---|---|---|
| Toit chef | E73, TP4056, FS8205A, DW01A, ME6211, W25Q32, ATGM336H, USBLC6, AO3401A | conformes |
| Portatif | E73, FS8205A, DW01A, ME6211, W25Q32, IIS2MDC, PCF8563T, MAX17048, 3 × PE4259, SKY65405, ATGM336H, USBLC6, 2 × S8050 | conformes |
| Portatif | **U2 TP4056** | **empreinte en miroir en V2.1, corrigée en V2.1.1** (voir ci-dessous) |
| Dos de l'écran | E73, E22, TP4056, FS8205A, DW01A, SX1308, ME6211, AO3401A | conformes |
| Nacelle | E73, E22, TP4056, ME6211, AO3401A, ATGM336H | conformes |
| Chargeur 6 places (rev2 livrée, rev2.1) | CH32V003F4P6, 2 × XC6206, BAT54 ; mesures PD3-PD6/PA1/PA2 vers les pointes + des places 1 à 6, LED PC7…PC0 vers les places 1 à 6, OLED PC1/PC2, SWIO PD1 | conformes (court-circuit PA1/PA2 de la rev2 déjà connu) |
| Platine de programmation (rev2 livrée, rev2.1) | XC6206, BAT54, connecteur Cortex (1 VTref, 2 SWDIO, 4 SWCLK) ; pointes : P1 VDD, P2 GND, P3 SWDIO, P4 SWDCLK, miroir des pastilles du tag posé face contre les pointes | conformes (masses 3/5/9 de J2 de la rev2 déjà connues) |
| Voie (Gerber de la commande, `toit_voie/gerber/`) | E73, ME6211, SKY65405 ; E73 : ID0/ID1/ID2 (P1.11, P1.10, P0.28) vers J5, LED P0.29, SYNC P0.03, I²C P0.04/P0.12, RESET et SWD conformes au firmware ; J3 : SYNC, SDA, SCL, GND, RESET, VSYS de gauche à droite, même ordre que J3-J6 du toit chef (câble droit) | conformes |

Diodes et LED : sens électrique juste partout (LED : cathode à la masse ; SS34 : anode côté VBUS ou côté inductance ;
1N4148WS du portatif : cathode au 3,3 V). Les SS34 ont un trait de cathode en sérigraphie ; **les LED et les 1N4148WS n'ont
aucun repère de polarité** : à préciser au monteur (cathode = pastille reliée à la masse pour les LED, au 3,3 V pour D1/D2).

Portatif, pastilles relevées dans le cuivre (coordonnées du fichier de placement) et données à PCBWay le 7 décembre
(notice de l'archive, colonne « Notes » de la nomenclature, réponses au devis) :

| Repère | Pastille à repérer | Sérigraphie |
|---|---|---|
| LED1 | cathode sur la pastille reliée à la masse, à Y = 77,55 mm (la plus éloignée de R11) | aucun repère |
| D1, D2 | cathode sur la pastille de gauche, reliée au 3,3 V (D1 : X = 29,85 mm ; D2 : X = 46,35 mm) | côté gauche du cadre à peine plus épais (0,25 mm contre 0,16) : illisible |
| LS1 (ALS-PT19) | collecteur (côté marqué du composant) sur la pastille de gauche, reliée au 3,3 V, à X = 60,55 mm ; émetteur vers R16 et P0.30 | un « C » imprimé, mais sous l'étiquette « LS1 lum. » |

Les rotations du fichier de placement ne donnent pas ce sens de façon sûre (LED1 à 90 avec la cathode en bas, D1 et D2
à 180 avec la cathode à gauche) : c'est la pastille désignée qui fait foi.

### Portatif : U2 (TP4056) en miroir, corrigé en V2.1.1 (et en V2.1.2, qui la reprend)

Posé selon le fichier de placement (rotation 180, point de broche 1 en haut à droite), le TP4056 de la V2.1 aurait eu VCC (4)
sur la masse, BAT (5) sur le 5 V de l'USB, GND (3) sur la résistance de PROG et CE (8) sur la batterie : charge impossible
et circuit détruit au premier branchement USB.

**V2.1.1** (`portatif/gerber_v211/`, `recepteur_v211_pcbway.zip`, script `portatif/corriger_u2.py`) : mêmes pastilles, même
placement ; seul le cuivre de la face dessus sous U2 est refait, et deux vias de masse devenues inutiles sont retirées.
Contrôles : U2 compatible avec la rotation 180 du placement, aucune autre liaison changée (320 pastilles comparées),
écart mini 0,15 mm (carte à 0,127 mm).

### USB-C (C165948, HRO TYPE-C-31-M-12) : toutes les cartes qui en ont un

Ordre réel des 8 petites pastilles (vue de dessus, ouverture vers soi) : SBU2, CC1, D−, D+, D−, D+, SBU1, CC2.
Les cartes ont été dessinées avec un ordre symétrique (NC, CC, D+, D−, D−, D+, CC, NC) :
- **CC** : les résistances (5,1 kΩ ; 22 kΩ sur J2 du dos) sont sur les pastilles 2 et 7. L'une est bien un CC, l'autre est
  un SBU ; le second CC reste en l'air. Avec un câble USB-A → USB-C : aucun effet. Avec un chargeur USB-C → USB-C :
  le 5 V n'arrive que dans un sens de la fiche (la retourner). Dos J2 (alimentation de l'écran) : dans un sens, l'écran ne
  voit pas les 1,5 A annoncés. Retouche possible : un pont de soudure entre les pastilles 1-2 et un autre entre 7-8 (petites
  pastilles des deux extrémités) donne une résistance aux deux CC quel que soit le sens.
- **Chargeur et platine de programmation** : les 5,1 kΩ sont sur les pastilles 2 et 8, c'est-à-dire sur les deux SBU ;
  aucun CC n'a sa résistance. Elles ne s'allument qu'avec un câble USB-A → USB-C (un chargeur USB-C → USB-C ne donnera
  pas de 5 V). Test simple : si la LED s'allume avec un câble USB-C → USB-C, l'ordre réel est l'inverse et tout est bon.
  Les mêmes deux ponts de soudure (pastilles 1-2 et 7-8) corrigent.
- **D+/D−** (toit chef et portatif seulement) : les pastilles centrales réunies mettent D+ et D− en court-circuit. Aucun
  firmware n'utilise les données USB : sans effet aujourd'hui, mais l'USB données est inutilisable sur ces cartes.

### Boutons TS-1102S : entrée et masse chacune d'un côté (corrigé sur le portatif V2.1.2, le dos de l'écran V1.1 et le toit chef V1.1)

Sur les fichiers d'origine du toit chef, du dos de l'écran et de la nacelle, et sur le portatif jusqu'à la V2.1.1, les
deux pastilles d'un même côté du bouton sont sur le même signal (sur le portatif : entrée à gauche, masse à droite). Or, sur un bouton 6 × 6 ordinaire,
ce sont les deux pattes **face à face** (de part et d'autre du corps) qui forment une même borne : dans la bibliothèque
KiCad, les empreintes C&K PTS645, Omron B3S-1000, E-Switch TL3342 et l'empreinte générique 6 × 6 portent le même numéro
de pastille à gauche et à droite. Le dessin de la fiche du TS-1102S n'a pas pu être lu ; s'il est fait comme les autres,
chaque borne relie l'entrée à la masse et **le bouton est vu enfoncé en permanence**.

- **Portatif V2.1.2** (`portatif/gerber_v212/`, `recepteur_v212_pcbway.zip`, script `portatif/corriger_boutons.py`) :
  câblage en diagonale, sans toucher aux pastilles. La pastille haut gauche garde l'entrée (son via est juste au-dessus),
  la pastille bas droite garde la masse ; les deux autres n'ont plus de liaison. Le bouton marche alors quel que soit le
  sens des liaisons internes. Seul le cuivre de la face dessus change : deux bouts de piste retirés par bouton
  (6,56 mm² en tout). Contrôles du script : rien d'ajouté, rien de retiré ailleurs, les 11 autres fichiers identiques à
  la V2.1.1, 321 pastilles sur les mêmes liaisons, entrées toujours sur P1.10, P0.03, P0.29 et P0.31 ; fichier relu par
  un second lecteur Gerber (232 îlots de cuivre au lieu de 224).
- **Dos de l'écran V1.1 et toit chef V1.1** (`dos_ecran/gerber_v11/`, `toit_chef/gerber_v11/`, archives
  `dos_ecran_v11_pcbway.zip` et `toit_chef_v11_pcbway.zip`, outil `outils/boutons_diagonale.py`) : même correction, un
  bouton par carte, un bout de piste retiré de chaque côté. Dos de l'écran : entrée (P0.24) en bas à gauche, masse en
  haut à droite, 1,56 mm² retirés. Toit chef : entrée (P0.29) en bas à droite, masse en haut à gauche, 0,74 mm² retirés.
  Mêmes contrôles : rien d'ajouté, rien de retiré ailleurs, tous les autres fichiers identiques à ceux d'origine (ceux
  que PCBWay a reçus), 204 et 215 pastilles sur les mêmes liaisons, relecture par un second lecteur Gerber.
- **Nacelle (un bouton)** : le cuivre n'est pas corrigé. Le bouton n'est pas monté par PCBWay (voir plus bas) : le
  souder à la main sur **deux pastilles en diagonale seulement** (une de chaque côté), après avoir coupé au ras du corps
  les deux autres pattes. Sur toute autre carte fabriquée avec les fichiers d'origine et bouton monté : bouton relâché,
  mesurer au multimètre entre les deux côtés ; continuité → dessouder et relever deux pattes en diagonale.
- Contrôle automatique : `brochages_cartes.py` rend pour chaque bouton « OK » (marche dans les deux cas) ou « MEME COTE »
  (enfoncé en permanence si les pattes face à face sont reliées).

Par ailleurs, les pastilles (centre à ± 3,1 mm) sont plus rentrées que l'écartement des pattes du TS-1102S (8,6 mm hors tout) :
soudure à surveiller sur les photos de pose. Sur le portatif, les boutons sont au pas de 9 mm : il reste 0,4 mm entre
les pattes de deux boutons voisins.

**10 décembre 2026 : PCBWay ne monte pas le bouton de la nacelle** (commande T-3FR10W1173826A) : « the received component
TS-1102S-B-L-B is larger than the pads, so it cannot be assembled. Could you please confirm the correct part number? »
- Mesure sur sa photo, à l'échelle des pastilles (7,4 mm d'un bord extérieur à l'autre) : pattes à 8,6 mm hors tout,
  soit 0,6 mm de dépassement de chaque côté ; il ne reste que 0,4 mm du pied de chaque patte sur sa pastille, plus le
  talon. La référence est la bonne (pattes en aile de mouette) : c'est l'empreinte qui est trop courte, sur les quatre
  cartes qui portent ce bouton (nacelle, portatif, dos de l'écran, toit chef ; pastilles de 1,2 × 1,5 mm à ± 3,1 mm).
- **Nacelle** : réponse préparée (`nacelle/pcbway/mail_2026-12-10_SW1.txt`) : ne pas monter le bouton, laisser les
  pastilles libres et envoyer les boutons en vrac. Une référence qui tient sur les pastilles ne suffirait pas : sur
  cette carte, soudé sur ses quatre pastilles, le bouton serait vu enfoncé en permanence (câblage du même côté,
  ci-dessus). Soudure à la main, avec du flux : couper deux pattes en diagonale, poser le talon des deux autres sur
  leur pastille, souder au talon et le long des 0,4 mm de pied, puis une goutte de colle sous le corps pour la tenue.
  Contrôle au multimètre : pas de continuité bouton relâché, continuité enfoncé.
- **Portatif, dos de l'écran, toit chef** (câblage déjà en diagonale, montage pas encore commencé) : bouton 6 × 6 à
  pattes repliées sous le corps (« J-lead »), qui tient sur les pastilles actuelles. Fiches relues : C&K PTS645
  type J, 6,6 ± 0,5 mm hors tout au pas de 4,5 mm ; Würth 430 483 (J-bend), 7,2 mm hors tout, pastilles conseillées
  de 5,4 à 8,4 mm. Nos pastilles vont de 5,0 à 7,4 mm : elles dépassent encore la patte de chaque côté.
  Référence proposée, de même force et de même hauteur que l'actuelle : **E-Switch TL3301BF160QJ** (9,5 mm, 160 gf,
  en stock chez Digi-Key et Mouser) pour SW1 à SW4 du portatif ; **TL3301AF160QJ** (5,0 mm) pour le dos de l'écran et
  le toit chef, ou TL3301NF160QJ (4,3 mm), l'actuel faisant 4,5 mm. Le dessin coté d'E-Switch n'a pas pu être lu :
  le mail (`portatif/pcbway/mail_2026-12-10_boutons.txt`) demande à PCBWay de contrôler la pose à réception et
  accepte un équivalent de 7,2 mm hors tout au plus. Les nomenclatures ne sont pas modifiées tant que PCBWay n'a pas
  répondu. À défaut : boutons non montés, soudés à la main sur leurs quatre pattes, en vérifiant sur le portatif
  qu'aucune soudure ne relie les pattes de deux boutons voisins (0,4 mm entre elles).
- Empreintes de la bibliothèque KiCad pour les 6 × 6 à pattes en aile de mouette (PTS645, B3S-1000, B3FS) : pastilles
  de 1,55 à 1,6 mm centrées à ± 4 mm, soit de 3,2 à 4,8 mm du centre. Les nôtres s'arrêtent à 3,7 mm.
- Prochaines révisions : l'empreinte `bouton6x6` de `empreintes.py` (pastilles de 1,5 mm centrées à ± 3,85 mm, soit
  de 3,1 à 4,6 mm) couvre des pattes qui finissent à 4,3 mm : valeur confirmée par cette photo.

### Empreintes corrigées pour les prochaines révisions (`materiel/outils/empreintes.py`)

À utiliser avec `fp.py` (empreintes communes reprises du portatif V2, maintenant dans `materiel/outils/`) :
- `usb_c(ref, x, y, ouverture, cc1, cc2, dp, dm)` : ordre réel HRO (SBU2, CC1, D−, D+, D−, D+, SBU1, CC2), deux D+
  ensemble et deux D− ensemble, une résistance par CC (CC1 = CC2 refusé), SBU libres ; ouverture bas/haut/gauche/droite.
- `led0603`, `led0805`, `sod323` (1N4148WS), `sma_diode` (SS34) : trait de cathode en sérigraphie.
- `bouton6x6` (TS-1102S) : les deux signaux sur deux pastilles en diagonale. Le bouton fonctionne alors quel que soit le
  sens des liaisons internes : la réponse de PCBWay ne change plus le câblage, seulement l'écartement des pastilles
  (± 3,85 mm, confirmé le 10 décembre par la photo de PCBWay : pattes à 8,6 mm hors tout).
- Lancé seul (et dans la CI « Matériel »), le fichier contrôle l'ordre des pastilles dans les 4 orientations.

### Divers
- Portatif U5 (ME6211) : la broche 4 (non connectée) n'a pas de pastille ; sans effet électrique.
- Buzzer BZ1 (MLT-8530) : « + » sur la pastille haut gauche, « − » en bas à gauche, pastilles factices à droite, comme la fiche Huaneng.
- Connecteurs des voies (JST PH 6) : même empreinte et même ordre des deux côtés, câble droit.

## Composants remplacés à la commande PCBWay (décembre 2026)

PCBWay renvoie pour chaque carte un devis de composants (`.xls`) avec ses questions ; les réponses vont dans la colonne
« Customer Reply ». Outil : `python3 materiel/outils/repondre_pcbway.py devis.xls reponses.csv sortie.xls` (il refuse
d'écrire si une question reste sans réponse et vérifie que rien d'autre ne change). Fichiers dans `<carte>/pcbway/`.
Le devis final d'une carte (assemblage et circuits imprimés chiffrés) n'a plus de colonne de questions : l'outil y
demande une réponse aux lignes qui portent une référence d'achat ou un délai.

| Carte | Repère | Nomenclature | Retenu | Pourquoi |
|---|---|---|---|---|
| Portatif, dos de l'écran | U3 | Fortune FS8205A (C14212) | HXY MOSFET 8205A (LCSC C5148694), TSSOP-8 | FS8205A arrêté. Même brochage (1 et 8 drains ; 2, 3 source 1 ; 4 grille 1 ; 5 grille 2 ; 6, 7 source 2), 20 V, 6 A |
| Portatif | FB1 | référence LCSC C1017 | Sunlord GZ1005D601TF (C14182), 0402, 600 Ω | la référence de la nomenclature était une perle en 0805 ; l'empreinte est en 0402 |
| Dos de l'écran | U4 | DW01A | DW01A (ou DW01) de marque Slkor | proposé par PCBWay. Même brochage, seuil de surcharge de 4,25 à 4,30 V ; la broche 4 (TD) n'est reliée à rien sur la carte. La référence LCSC C351410 de la nomenclature est d'ailleurs un DW01A PUOLOP, pas Fortune |
| Toit chef | U3 | FS8205A (Fortune) | 8205A HXY MOSFET (C5148694), TSSOP-8 | même composant arrêté, même câblage : remplacé d'avance dans la nomenclature rev B jointe aux Gerber V1.1 |

Les autres références d'achat proposées par PCBWay (résistances, condensateurs, LED, USB-C, TP4056-42-ESOP8,
ME6211C33M5G-N) sont celles des numéros LCSC de la nomenclature : valeur, boîtier et tension relus une à une.

**Portatif** (`portatif/pcbway/`) : devis final du 7 décembre pour 2 cartes, les deux remplacements pris en compte :
composants 136,66 $, assemblage 88 $, circuits imprimés 255,48 $, soit 480,14 $. Les mêmes références y sont comptées
plus cher que sur le devis du dos de l'écran (module E73 : 12,35 $ contre 8,23 $ ; 14,73 $ d'écart en tout).
Contrôles : les 68 composants montés du devis sont ceux de la nomenclature du dépôt, les six non montés aussi (U9, L1,
D3, C6, R14, R15) ; seules les lignes U3 et FB1 ont changé depuis le devis du 2 décembre. Ce que PCBWay n'avait pas
encore : le dossier d'origine (11 novembre) ne donnait pas le sens de LED1, D1 et D2, et ses Gerber sont ceux de la V2.1.
- `reponses_2026-12-07.csv` et fichier `..._reply.xls` à renvoyer : U3 et FB1 confirmés (les anciens « NO » remplacés),
  sens de LED1, D1, D2 et LS1, rappel sur la ligne U2 de ne pas fabriquer avec les Gerber V2.1.
- Nomenclature **rev C** (`recepteur_v21_BOM.csv`) : U3 et FB1 tels qu'achetés, sens des composants sans repère en
  colonne « Notes ».
- Archives à joindre, reconstruites à l'identique par `outils/dossier_pcbway.py` : `recepteur_v212_pcbway.zip`
  (U2 et boutons corrigés) ou `recepteur_v211_pcbway.zip` (U2 seul) ; notice, 12 fichiers Gerber et perçages,
  nomenclature, placement.
- `mail_2026-12-07.txt` : les projets de mail.

**Dos de l'écran** (`dos_ecran/pcbway/`) : devis du 7 décembre, 20 questions ; réponses dans `reponses_2026-12-07.csv`
et dans le fichier `..._reply.xls` à renvoyer. Contrôles faits avant de répondre : nomenclature du devis identique à
celle du dépôt (28 lignes) ; écartement des pastilles de chaque composant à deux broches relu dans les Gerber
(0402, 0603, 0805, SMA, 4 × 4) ; câblage de la protection (U3, U4) relu. Sens de LED1, sans repère en sérigraphie :
cathode sur la pastille reliée à la masse, à X = 140,4 mm (côté bord de carte) ; indiqué à PCBWay dans la réponse.
Restent à chiffrer par PCBWay : U3, l'assemblage et les circuits imprimés.
À envoyer avec les réponses : `dos_ecran_v11_pcbway.zip` (bouton corrigé ; nomenclature rev B : U3 = 8205A HXY, DW01A
Slkor accepté, sens de LED1 en colonne « Notes »). Projets de mail dans `dos_ecran/pcbway/mail_2026-12-07.txt`.

**Toit chef** (`toit_chef/pcbway/`) : pas encore en fabrication le 7 décembre, pas de devis de composants reçu. À envoyer :
`toit_chef_v11_pcbway.zip` (bouton corrigé ; nomenclature rev B). Sa nomenclature d'origine portait le même FS8205A
arrêté : il y est remplacé d'avance par le 8205A HXY (C5148694), le câblage de la protection étant le même que sur les
deux autres cartes (contrôlé dans le cuivre, broche TD du DW01A sans liaison). Sens de LED1, sans repère en sérigraphie :
cathode sur la pastille reliée à la masse, à Y = 36,6 mm (la plus éloignée de R9). Projet de mail dans
`toit_chef/pcbway/mail_2026-12-07.txt`.

Devis final du 9 décembre pour 2 cartes (`T-3FR14W1173826A-2units-toit_chef_BOM_PCBWAY2026-12-09.xls`) : composants
50,02 $, assemblage 88 $, circuits imprimés 280,85 $, soit 418,87 $. Réponses dans `reponses_2026-12-09.csv` et dans le
fichier `..._reply.xls` à renvoyer (22 lignes) ; projet de mail dans `toit_chef/pcbway/mail_2026-12-09.txt`.
- Contrôles : les 30 lignes du devis sont celles de la nomenclature du dépôt (repères, quantités, références LCSC,
  boîtiers, type de pose) ; la somme des lignes est bien le coût des composants.
- Le devis part de la nomenclature d'origine, où PCBWay a remplacé U3 à la main (8205A, C5148694), comme demandé le
  7 décembre. Les notes de la rev B n'y sont donc pas : le sens de LED1 est redonné dans les réponses (pastille à la
  masse relue dans le cuivre V1.1, à Y = 36,6 mm), ainsi que le DW01A Slkor accepté.
- Références d'achat (20 lignes) : valeur, boîtier et tension relus dans chaque référence. Deux n'étaient sur aucun
  autre devis et ont été relues sur leur page LCSC : F1 = Ruilon SMD1812P150TF/16 (C20810 ; 1,5 A, 16 V, pour 5 V au
  plus sur la carte) et J2 = Zhouri 2.54-1*4 (C5116483 ; barrette mâle 1 × 4 au pas de 2,54 mm, traversante).
- U5 (W25Q32JVSSIQ) : 3,55 $ pièce et 7 à 10 jours ouvrés d'approvisionnement, acceptés. Pas de remplacement : le
  firmware du chef contrôle l'identifiant de la puce (`jedec-id` EF 40 16 dans `firmware/chef/app.overlay`).
- Note de PCBWay du 11 décembre sur les marques réellement livrées (« please kindly note it ») : U3 = 8205A HXY
  MOSFET, « the same as that supplied for T-3FR8W1173826A U3 », Fortune étant arrêté ; U4 = DW01A PUOLOP (迪浦), comme
  sur le portatif. Le devis du toit chef portait encore « Fortune » sur ces deux lignes. Rien ne change à l'achat : ce
  sont les deux références LCSC de la nomenclature (C5148694 et C351410). DW01A PUOLOP relu : boîtier SOT-23-6L, même
  brochage (1 OD, 2 mesure du courant, 3 OC, 4 TD à laisser sans liaison, 5 VCC, 6 GND), coupure de charge à 4,3 V et
  de décharge à 2,5 V d'après la fiche de la référence chez JLCPCB ; la fiche technique elle-même n'a pas pu être
  ouverte. Accepté : `toit_chef/pcbway/mail_2026-12-11_U3_U4.txt`. Le portatif reçoit donc lui aussi un DW01A PUOLOP ;
  pour le dos de l'écran, c'est le Slkor proposé par PCBWay et accepté le 7 décembre.
- Le devis ne dit pas de quels Gerber la carte sera faite : la confirmation de la V1.1 est redemandée dans le mail.
  L'USB-C (plus haut) n'est pas corrigé dans la V1.1.

**Voie** (`toit_voie/pcbway/`) : photo du 8 décembre d'une carte nue portant le seul connecteur SMA J1, soudé à la main
(essai de pose, avant les composants). Lecture de la photo, mise à l'échelle sur les pastilles de J2 (84 points par mm) :
connecteur du bon côté, broche centrale sur la pastille de la piste d'antenne, pattes de masse sur leurs pastilles, pas de
pont de soudure ; résidus de flux sans importance. Le connecteur n'est pas en butée : il reste environ 1 mm entre le bord
de la carte et son corps, le bout des pattes (4,2 mm) ayant été aligné sur le fond des pastilles (de 0,4 à 3,2 mm du
bord). Effet négligeable à 2,4 GHz (1 mm de broche en l'air, de l'ordre de 0,2 nH), mais la carte ne soutient plus le
connecteur quand on visse le câble. À demander pour les cartes de série : connecteur poussé contre le bord (les pattes
dépassent alors un peu des pastilles, sur le vernis, sans rien toucher) et les deux pattes du dessous soudées, la photo
ne montrant pas cette face. Projet de réponse dans `toit_voie/pcbway/mail_2026-12-08.txt`. Suite : photos de la première
carte montée, à la fin de ce document.

## Cuivre en pistes et pastilles (question de PCBWay du 9 décembre 2026)

Question reçue sur le circuit imprimé du portatif (W1173826AS3FR7) : « all track layers in the files you sent are solid
copper. We cannot optimize the data under this condition. Please provide revised files ». L'outil de dessin des cartes
écrit chaque couche de cuivre en surfaces (G36/G37), pistes et pastilles réunies île par île : le fabricant ne peut ni
compenser la gravure des pistes ni ajuster la largeur des pistes à 50 Ω, ce que la notice lui demande pourtant.
La capture jointe à la question montre la couche « gtl+1 » avec 224 surfaces sombres et 1 claire : c'est le cuivre du
dessus de la V2.1.1 (225 surfaces), pas celui de la V2.1.2 (233) ni de la V2.1 (227). Les boutons corrigés n'étaient
donc pas dans ce dossier de travail.

**Portatif V2.1.3** (`portatif/gerber_v213/`, notice `README_v213.txt`, archive `recepteur_v213_pcbway.zip`) : les
quatre couches de cuivre de la V2.1.2 récrites par `python3 materiel/outils/pistes_pastilles.py`, sans changer leur
image. Les huit autres fichiers sont ceux de la V2.1.2, à l'octet près.

| Couche | Pastilles | Traits | Surfaces | Écart avec la V2.1.2 |
|---|---|---|---|---|
| Dessus | 467 (299 CMS lues sur la pâte, 17 lues sur le vernis, 149 vias, 2 de l'USB-C) | 354, de 0,15 à 0,8 mm | 14 : le carré sous l'antenne GPS et 13 coins de bouts carrés | 0,5 µm au plus |
| Dessous | 170 (151 vias, 19 lues sur le vernis) | 79, de 0,2 à 0,8 mm | aucune | 0,5 µm au plus |
| Plan L2 | 82 dégagements ronds, en clair | — | le plan, 13 dégagements non ronds en clair | 0,7 µm au plus |
| Plan L3 | 118 dégagements ronds, en clair | — | le plan, 17 dégagements non ronds en clair | 0,7 µm au plus |

- Méthode : une pastille est un rectangle de pâte, une ouverture simple du vernis rétrécie de 0,04 mm ou le cercle d'un
  via ; un bord droit qui n'est pas celui d'une pastille est le flanc d'une piste, dont la largeur est lue sur l'arrondi
  qui le termine ou sur le flanc d'en face ; ce qui n'est ni l'un ni l'autre reste une surface. Les traits de 0,35 mm
  (29 dessus, 4 dessous) sont les pistes à impédance contrôlée, plus une liaison de U2 (2 traits du dessus, voir la
  section suivante).
- L'écart vient des arrondis : un cercle vrai dépasse d'une flèche le polygone de 64 à 128 côtés qu'il remplace. Les
  13 coins sont ceux des pistes à bout carré laissées par les coupes des V2.1.1 et V2.1.2 (8 aux boutons, 3 près de U2)
  et du pont entre deux pastilles (2) : un trait à bout rond ne les couvre pas.
- Contrôles : image relue par `outils/gbr.py`, qui lit désormais pastilles et traits (tableau ci-dessus ; même nombre
  d'îles, 232, 1, 1 et 126, et de trous) ; même résultat en faisant lire les fichiers par la bibliothèque gerbonara ;
  images dessinées par pygerber avant et après : aucune différence de plus de deux points à 12,5 µm par point sur les
  faces, plans identiques au point près à 25 µm par point ; 106 signaux avant et après, les 1 009 points sondés
  (ouvertures de vernis des deux faces, trous sur les quatre couches) répartis de la même façon ; brochages des
  21 composants contrôlés identiques à ceux de la V2.1.2 (`outils/brochages_cartes.py`). `pistes_pastilles.py
  --verifier` refait le premier contrôle dans la CI « Matériel ».
- Limites : vernis, pâte et sérigraphie restent en surfaces (PCBWay ne parle que des couches de pistes) ; une pastille
  sans pâte ni ouverture de vernis simple resterait une surface ; le fichier écrit dépend de la version de shapely à la
  dernière décimale, le contrôle non.
- `outils/nets.py` cherchait `gbr.py` dans un dossier de travail hors du dépôt, avant celui du dépôt : corrigé.
- Projet de réponse : `portatif/pcbway/mail_2026-12-09.txt`.

Le toit chef V1.1 et le dos de l'écran V1.1 sortent du même outil de dessin et auront sans doute la même question.
Essai à blanc de `pistes_pastilles.py` sur leurs fichiers, le 9 décembre : même nombre d'îles, écart de 0,7 µm au plus.
Leurs fichiers ne sont pas refaits tant que ce n'est pas demandé.

## Empilage, impédance et sérigraphie du portatif (questions de PCBWay du 10 décembre 2026)

PCBWay a relu la V2.1.3 (« We reviewed the new file ») et pose deux questions sur le circuit W1173826AS3FR7, chacune
avec une seule réponse proposée. Réponse : A et A (`portatif/pcbway/mail_2026-12-10.txt`).

**1. Empilage et impédance** : fiche reçue, `portatif/pcbway/W1173826AS3FR7_stackup_impedance_2026-12-10.pdf`.

| Couche | Matière | Épaisseur |
|---|---|---|
| L1, dessus | cuivre « 0.5_PT_1 OZ » (0,5 oz rechargé à 1 oz) | 0,0356 mm |
| Isolant | préimprégné S1000HB, 7628 (46) | 0,1902 mm |
| L2, plan de masse | cuivre de 1 oz | 0,0351 mm |
| Âme | S1000H de 1,1 mm, cuivre compris | 1,029 mm |
| L3, plan du 3,3 V | cuivre de 1 oz | 0,0351 mm |
| Isolant | préimprégné S1000HB, 7628 (46) | 0,1902 mm |
| L4, dessous | cuivre « 0.5_PT_1 OZ » | 0,0356 mm |

Épaisseur calculée après pressage 1,51 mm, carte finie 1,60 mm. Une seule ligne d'impédance : microruban sous vernis,
L1 au-dessus de L2, 50 Ω demandés ; largeur dessinée 0,35 mm, ramenée à 0,3048 mm (12 mil au pied de la piste, 11,5 mil
au sommet), 49,4 Ω ± 5 annoncés. Paramètres du calcul de PCBWay : isolant de 7,487 mil et de permittivité 4,74, cuivre
de 1,4 mil, vernis de 0,8 mil sur l'isolant et de 0,6 mil sur la piste, de permittivité 4,2.

Contrôles faits avant d'accepter :
- **Impédance refaite** par `python3 materiel/outils/microruban.py` (calcul du champ sur une grille, piste en trapèze
  et vernis compris) : 49,4 Ω pour 0,3048 mm, comme la fiche ; 45,9 Ω pour les 0,35 mm dessinés. Le même calcul, sans
  vernis, tombe à 0,1 % des formules de Hammerstad et Jensen. Le dessin supposait un isolant de 0,21 mm (0,35 mm y
  donne 50 Ω) : l'isolant de PCBWay étant plus mince, la piste doit être plus étroite.
- **Aucune piste ne se détache** : `python3 materiel/outils/largeur_pistes.py` redessine les traits de 0,35 mm à
  0,3048 mm sur le même axe. Mêmes îles (232 dessus), y compris en rognant tout le cuivre de 0,05 mm, et chaque bout
  de piste est à l'intérieur d'une pastille, d'un via ou d'une autre piste (à 0,025 mm du bord au moins) : les
  raccords se font donc sur toute la nouvelle largeur.
- **Inventaire des traits de 0,35 mm** : dessus, 29 traits en 12 pistes, 57,90 mm ; dessous, 4 traits en 2 pistes,
  22,15 mm. Le plan L2 est continu sous les pistes du dessus, sauf aux dégagements des vias en bout de piste.
- Deux des 29 traits du dessus ne sont pas des pistes radio : la liaison de la broche 8 (CE) de U2 au 5 V (6,80 mm,
  refaite en 0,35 mm à la V2.1.1). Sans elle, la broche 4 reste reliée au 5 V : elle n'alimente que l'entrée CE, donc
  l'affiner avec les autres est sans effet.
- Les deux pistes du dessous sont des tronçons radio au-dessus du plan L3 : la liaison de l'antenne GPS ANT1 au
  commutateur U12 (14,20 mm) et le passage du commutateur U15 vers C15 et le préampli (7,95 mm, sous la piste de
  dérivation). La notice envoyée ne signalait que le premier. La fiche de PCBWay ne traite que L1 : ces tronçons
  restent à 0,35 mm, soit 45,9 Ω. L'écart ne se mesure pas : coefficient de réflexion de 0,07 au plus (affaiblissement
  de réflexion de 23 dB), soit 0,02 dB de perte. Le mail dit qu'ils peuvent rester ainsi, pour éviter une question.
- Rien d'autre sur la carte ne dépend de l'empilage : pas d'antenne gravée, connecteurs SMA de bord prévus pour 1,6 mm.

**2. Sérigraphie** : « all the silkscreen characters in your design are too small in height to be printed », seule
réponse proposée « Accept that the characters will be blurry and illegible ». Minimum de PCBWay : 0,8 mm de haut et
0,15 mm de trait (pages « Capabilities » et « PCB Manufacturing tolerances » de son site). Mesure par
`python3 materiel/outils/hauteur_textes.py` :

| Carte | Textes | Hauteur | Trait médian | Sous 0,8 mm |
|---|---|---|---|---|
| Portatif V2.1.3 | 84 | 0,26 à 1,21 mm, médiane 0,33 | 0,08 mm | 83 |
| Toit chef V1.1 | 29 | 0,20 à 0,53 mm, médiane 0,34 | 0,08 mm | 29 |
| Toit voie | 17 | 0,20 à 0,56 mm, médiane 0,34 | 0,08 mm | 17 |
| Dos de l'écran V1.1 | 24 | 0,20 à 1,48 mm, médiane 0,36 | 0,09 mm | 22 |
| Platine de programmation rev2, livrée | 15 | 0,45 à 0,68 mm, médiane 0,61 | 0,15 mm | 15 |

- Sur la platine livrée (photo du 9 décembre), les textes de 0,6 mm se lisent et ceux de 0,45 mm sont flous. Ceux du
  portatif, plus petits et deux fois plus fins, seront illisibles.
- Sans conséquence : la pose des composants se fait d'après le fichier de placement, les brochages sont dans ce
  document, et les repères utiles ne sont pas des textes ou sont assez gros : contours (traits de 0,16 mm au moins),
  points de broche 1 (0,3 mm au moins), « 18650 » (1,2 mm de haut) et le « + » du support de pile (0,88 mm, trait de
  0,23 mm).
- Pas de sérigraphie refaite : les textes n'existent que sous forme de surfaces dans le Gerber, il faudrait les
  redessiner un par un, pour une carte de plus à faire relire.
- Les trois autres cartes en fabrication auront la même question, avec la même réponse.
- Pour une prochaine carte : `pcblib.text` avec `size` de 1,1 au moins (majuscule = 0,73 × `size`, trait = 0,2 × `size`).

**12 décembre 2026 : photos de la première nacelle montée** (T-3FR10W1173826A, huit photos du 11 décembre, avant la
soudure à la main). Photo de dessus redressée sur les trois trous de fixation (`photo_montage.py nacelle … --reperes`),
puis chaque pièce relue sur l'image d'origine : tout est en place et dans le bon sens.
- LED1 : cathode sur la pastille loin de R9 (repère vert de la pièce de ce côté) ; PCBWay a marqué « K » et « A » au
  même endroit. U2 (TP4056) : broche 1 au point de sérigraphie, R3 sur PROG.
- U7 (E22) : son IPEX est à côté de la pastille d'antenne, la seule de la colonne gauche du bas qui n'est reliée à
  rien (cuivre relu : (66,00 ; 29,27)). Les sept signaux du haut vont bien vers U1.
- U5 (ATGM336H) : point du module au point de sérigraphie ; sa broche RF (11) est à Y = 12,7 mm, en face de J2.
- U6 (SOT-23-5) : trois pattes vers le bas ; Q2 (SOT-23) : une patte en haut, deux en bas ; U1, J1, J2, J4 en place.
- Dessous : C10, C11, R4, R5, C5 posés. SW1 non monté, comme convenu.
- Réponse préparée : `nacelle/pcbway/mail_2026-12-12.txt`.

## Sens des LED (question de PCBWay du 10 décembre 2026 sur la nacelle)

Question reçue pendant le montage de la nacelle, avec une image de LED1 et de R9 : « The incoming part KT-0603R has
no polarity and can be placed freely. Could you please confirm the pad orientation requirement? » La KT-0603R (LCSC
C2286, LED rouge 0603 de KENTO) a bien un sens : sa fiche technique nomme ses deux bornes cathode et anode, avec un
repère vert sur la pièce. Ce qui manque, c'est le repère sur la carte : aucune LED n'en a en sérigraphie (contrôle du
2 décembre), et la nomenclature de la nacelle, comme celle du toit voie, ne disait pas quelle pastille est la cathode.

Toutes ces LED sont commandées à l'état haut (broche du nRF52840, résistance série de 1 kΩ, anode ; cathode à la masse).
`python3 materiel/outils/sens_led.py` relit le cuivre : la cathode est la pastille reliée à la masse, l'anode celle reliée
à la résistance, dont l'autre pastille part vers la broche de commande.

| Carte | LED | Cathode (masse) | Anode | Donné à PCBWay |
|---|---|---|---|---|
| Nacelle | LED1 | X = 41,60 mm, à gauche, loin de R9 | X = 43,20 mm, contre R9 | le 10 décembre (réponse ci-dessous) |
| Toit voie | LED1 | X = 3,80 mm, à gauche, côté bord de carte | X = 5,40 mm, contre R1 | le 10 décembre, dans la même réponse |
| Dos de l'écran V1.1 | LED1 | X = 140,40 mm, côté bord de carte | X = 138,80 mm, contre R9 | le 7 décembre |
| Toit chef V1.1 | LED1 | Y = 36,60 mm, loin de R9 | Y = 38,20 mm, contre R9 | les 7 et 9 décembre |
| Portatif V2.1.3 | LED1 | Y = 77,55 mm, loin de R11 | Y = 79,45 mm, contre R11 | le 7 décembre |

La règle est la même partout : la cathode est la pastille la plus éloignée de la résistance série.

- Réponse préparée : `nacelle/pcbway/mail_2026-12-10.txt`, avec deux schémas de pose tracés par le même outil
  (`--images`) : `nacelle/pcbway/nacelle_drone_LED1_polarity.png` et `toit_voie/pcbway/toit_voie_LED1_polarity.png`.
- Le toit voie était déjà en montage le 8 décembre (photo du connecteur SMA) : la réponse demande de contrôler le sens
  de LED1 sur ces cartes. À vérifier aussi à la réception : une LED posée à l'envers ne s'allume pas, sans autre dégât
  (3,3 V en inverse pour 5 V admis).
- La note de polarité est ajoutée à la ligne LED1 des nomenclatures de la nacelle et du toit voie, comme sur les autres
  cartes.
- Le sens des LED est désormais contrôlé à chaque modification (`sens_led.py --verifier` dans la CI « Matériel »).
- Toit voie : LED1 est posée dans ce sens sur la première carte montée (photos du 9 décembre, section suivante).

## Photos de la première carte voie montée (PCBWay, 10 décembre 2026)

Huit photos de la première carte de la commande T-3FR16W1173826A, prises le 9 décembre avant la soudure à la main :
« Please check if components are assembled at the right positions and confirm if the polarity and orientation for
parts are OK? If no problem, we will proceed with post-soldering ASAP ». Deux vues de dessus, dont une recopiée avec
les repères de PCBWay (« K » et « A » aux deux bouts de LED1, « 1 » à un coin de U3), une vue de dessous et quatre vues
de côté.

`python3 materiel/outils/photo_montage.py toit_voie photo.jpg sortie/` redresse une photo dans le repère de la carte
à partir des quatre trous de fixation, puis trace par-dessus les ouvertures du vernis, la sérigraphie et les points du
fichier de placement : chaque composant se compare à sa place. Quatre trous en rectangle laissent deux sens possibles ;
c'est l'accord de l'image avec les pastilles et la sérigraphie qui tranche (0,54 dans le bon sens contre 0,11 à
l'envers sur la vue de dessus principale, à 61 points par mm).

| Composant | Relevé sur les photos | Attendu | Résultat |
|---|---|---|---|
| Les 23 composants du fichier de placement | présents, chacun sur ses pastilles ; aucune pastille vide | | conforme |
| U1 (E73-2G4M08S1CX, gravé sur le blindage) | prise IPEX du côté du préampli, crénelures en face des pastilles sur trois côtés | rotation 180 du fichier de placement | conforme |
| U3 (SKY65405-21) | point de broche 1 dans le coin (17,7 ; 43,5), contre R2 ; c'est le coin marqué « 1 » par PCBWay | broche 1 (mise en marche) sur la pastille reliée à R2 | conforme |
| LED1 (KT-0603R) | repère vert sur la pastille à X = 3,8 mm, côté bord de carte ; bout marqué « K » par PCBWay | cathode à X = 3,8 mm (tableau des LED) | conforme |
| R1 | marquée 01B, soit 1 kΩ | 1 kΩ | conforme |
| U2 (ME6211, marqué S2…) | trois pattes vers J3, deux vers C2 | un seul sens possible | conforme |
| J2 (U.FL), J3 (JST PH) | languette du signal vers C15 ; entrée du JST vers le bord de la carte | un seul sens possible | conforme |
| Condensateurs, inductances, perle, R2 et R3 | L3 et L4 identiques, C13 et C15 identiques, aspect de chaque pièce conforme à sa nature | | conforme, valeurs non lisibles |
| J4, J5 | sur le dessus, une broche soudée par barrette | le reste est la soudure à la main que PCBWay attend de faire | en attente |
| J1 (SMA) | bon côté, broche centrale sur sa pastille, deux pattes soudées dessus et deux dessous | demandes du 8 décembre | conforme, mais à 0,8 mm du bord |

**Connecteur SMA J1.** Les pattes du dessous sont soudées, comme demandé le 8 décembre. Le connecteur n'est toujours
pas en butée : il reste 0,8 mm entre le bord de la carte et la face de sa bride, le bout des pattes (Y = 50,0) étant
aligné sur le fond des pastilles (de Y = 49,8 à 52,6), comme sur la photo d'essai du 8. La bride monte à 3,6 mm
au-dessus de la carte (bride de 6,35 mm de côté, dont l'axe est à 0,4 mm au-dessus de la carte : la broche centrale
est posée dessus) : elle paraît décalée sur une photo, et la mesure corrige cette parallaxe.
- La position de l'appareil se retrouve à partir des quatre trous et de la focale notée dans la photo (100 mm en
  équivalent 24 × 36) : à 192 mm au-dessus de la carte, à la verticale de (38,0 ; 26,4), pour la vue principale ; à
  252 mm et (14,0 ; −9,0) pour la seconde ; à 217 mm sous la carte et (−16,9 ; 22,4) pour la vue de dessous.
- Contrôle sur les barrettes (`--barrettes J4,J5`) : le sommet des dix broches, à 8,5 mm au-dessus de la carte, est vu
  décalé de 0,3 à 1,7 mm ; il est à 0,12 mm en moyenne de la place calculée (0,21 mm sur la seconde vue).
- Face de la bride, six relevés sur trois photos, le bord de la carte étant à Y = 53,00. Chaque relevé est un Y lu
  sur l'image redressée et une hauteur au-dessus du plan photographié, ramenés à la vraie place par `--point` :
  vue principale, arête du haut de la bride (54,17 ; 3,56 mm) → 53,65, haut du disque isolant (54,14 ; 2,4) → 53,79,
  bas du disque (53,66 ; −1,64) → 53,89 ; seconde vue, arête du haut (54,72 ; 3,56) → 53,82, centre du disque
  (53,95 ; 0,38) → 53,86 ; vue de dessous, arête du bas de la bride (53,95 ; 1,2) → 53,78. Moyenne 53,8 mm : il
  reste 0,8 mm, entre 0,65 et 0,9 selon le relevé.

Effet négligeable à 2,4 GHz, comme le 8 décembre, et la carte est acceptée ainsi. Poussé en butée, le connecteur
dépasserait le fond des pastilles de 0,6 mm, sur le vernis, sans rien toucher : c'est redemandé pour les autres cartes.

- Ce que les photos ne montrent pas : les soudures sous U3 et sous le module, et la valeur des pièces sans marquage.
  Les essais de `docs/MISE_EN_ROUTE.md` les couvrent (3,3 V, programmation, essai radio de chaque voie).
- Réponse préparée : `toit_voie/pcbway/mail_2026-12-10.txt` (accord pour continuer, toutes les broches de J4 et J5 à
  souder, J1 en butée sur les autres cartes).
- Images gardées, tirées des photos par l'outil (les photos d'origine ne sont pas dans le dépôt) :
  `toit_voie/pcbway/photos_2026-12-09_dessus.jpg` (carte entière, superposition), `…_U3.jpg` (boîtier éclairci, point
  de broche 1 en bas à droite), `…_LED1.jpg` et `…_J1.jpg` (règle en mm).
- L'outil est contrôlé dans la CI « Matériel » sur deux photos de synthèse, dessus et dessous, dont la réponse est
  connue (`photo_montage.py --verifier`) : recalage à 0,03 mm, appareil retrouvé à 0,2 mm près, parallaxe corrigée à
  0,04 mm. Il sert aussi pour les photos des quatre autres cartes (`nacelle`, `dos_ecran`, `toit_chef`, `portatif`) ;
  la nacelle n'a que trois trous de fixation : lui donner quatre repères à la main (`--reperes`).

**11 décembre : « Did you check the orientation of LED1 for this project? Is it correct? »** PCBWay renvoie la même
archive (même empreinte SHA-256, mêmes huit photos). Réponse : oui (`toit_voie/pcbway/mail_2026-12-11.txt`).
- Sur la photo aux repères de PCBWay, redressée dans le repère de la carte, « K » est écrit à gauche de la LED, côté
  bord de carte (pastille à X = 3,8 mm, à la masse), et « A » entre la LED et R1 (pastille à X = 5,4 mm) : c'est le
  sens du tableau des LED. Le repère vert de la LED est du côté « K » sur les deux prises de vue.
- Le repère vert des LED KENTO désigne la cathode : la fiche de la KT-0805G numérote l'anode ① et fait poser la pièce
  d'après son repère vert de cathode (relevé dans github.com/boernerc20/esphome-room-node/pull/18), et le dessin de la
  KT-0603B porte un triangle vert tourné vers la borne 2, négative (guide de la KT-0603B sur flux.ai). Le dessin de
  la KT-0603R elle-même n'a pas pu être relu : la preuve reste l'allumage de la LED à la mise sous tension.

## Toit chef : piste du GPS, pastilles de J1, empilage et sérigraphie (questions de PCBWay du 11 décembre 2026)

Quatre questions sur le circuit W1173826AS3FR13 (toit chef V1.1), avec trois images et la fiche d'empilage
`toit_chef/pcbway/W1173826AS3FR13_stackup_impedance_2026-12-11.pdf`. Réponse : a aux quatre
(`toit_chef/pcbway/mail_2026-12-11.txt`).

**1. « Please confirm whether the impedance traces we selected are correct »** : oui. Le cuivre du toit chef est
écrit en surfaces : la piste et ses deux pastilles n'en font qu'une, et PCBWay donne le centre de celle qu'il a
choisie sur le dessous (« Surface, XC=99.475, YC=53.675 »). C'est exactement le centre de l'île du réseau GPS_RF.
- Dessous : de la traversée (103,60 ; 40,70), pastille de 0,5 mm, à la broche de l'antenne ANT1 (96,00 ; 66,00),
  pastille de 1,8 mm, en passant par (103,60 ; 66,00). Axe de 32,90 mm, piste de 0,35 mm : la surface du fichier est
  cet axe épaissi plus ses deux pastilles, à 0,0008 mm² près sur 13,86.
- Dessus : 2 mm de piste entre la broche 11 de U10 (entrée radio du module GPS) et la même traversée. Ils restent à
  0,35 mm, soit 45,9 Ω sur moins d'un trentième de longueur d'onde à 1,575 GHz : réflexion inférieure à 0,02.
- C'est la seule piste à impédance contrôlée de la carte (note de `toit_chef/README_v11.txt`).

**2. « The IC spacing is very tight and short circuits may occur »**, avec la proposition de rogner une pastille de
1 mil : accepté. L'image montre le connecteur USB-C J1, pas une puce. Il y a 0,07 mm (2,76 mil) entre la pastille
d'une patte du capot (2,5 × 1,4 mm, percée à 0,6 mm) et celle de la broche de masse voisine, aux deux bouts du
connecteur : en (5,93 ; 20,38) et en (5,93 ; 27,55). Les deux pastilles sont à la masse, et l'ouverture du vernis les
réunit déjà : un pont entre elles est sans effet.
- `python3 materiel/outils/ecarts_cuivre.py` cherche tous les écarts de cuivre sous les 5 mil annoncés dans les
  notices : ce sont les deux seuls du toit chef. Le même dessin de connecteur en donne deux sur le portatif (J1) et
  quatre sur le dos de l'écran (J1 et J2), tous entre deux pastilles de masse ; aucun sur la nacelle ni le toit voie.
  La réponse le signale pour ces deux autres cartes.

**3. Empilage et impédance** : accepté. L'empilage est celui du portatif, à 0,3 µm près sur l'isolant du dessus
(0,1905 mm au lieu de 0,1902 ; 1,52 mm calculés après pressage, carte finie 1,60 mm). Une seule ligne d'impédance :
microruban sous vernis, L4 au-dessus de L3, 50 Ω demandés ; 13,78 mil dessinés, ramenés à 12 mil (11,5 au sommet),
49,4 Ω ± 5 annoncés, avec les mêmes paramètres de calcul que pour le portatif.
- `microruban.py` : 49,4 Ω à 0,3048 mm, 45,9 Ω aux 0,35 mm dessinés.
- `largeur_pistes.py` : L3 est le plan du 3,3 V ; il est plein sous 94,2 % de la piste, le reste étant ses deux
  dégagements autour de la traversée et de la broche de l'antenne (à 1,15 mm au plus d'un bout). Aucun autre cuivre
  du dessous à moins de 0,77 mm : la piste est bien un microruban. Redessinée en 0,3048 mm sur le même axe, elle
  reste d'un seul tenant avec ses pastilles. La réponse donne l'axe à PCBWay, qui doit redessiner une surface.

**4. Sérigraphie du dessous** : il n'y en a pas. `toit_chef_v11-B_Silkscreen.gbo` ne contient que son en-tête
(76 octets), d'où la question. Même fichier vide pour le toit voie et le portatif ; la nacelle (32 formes) et le dos de
l'écran (16 formes) ont une sérigraphie de dessous.

Les trois contrôles tournent dans la CI « Matériel » (`ecarts_cuivre.py --verifier`, `largeur_pistes.py --verifier`,
`microruban.py --verifier`).

**14 décembre 2026, hauteur des textes de sérigraphie** : PCBWay signale des textes de moins de 0,8 mm (« U6 LDO »,
« IPEX -> antenne emaj », « U10 ATGM336H », « R10 R11 2k2 », « 18650 »). Réponse 1 : les accepter tels quels, flous ou
incomplets ; ce ne sont que des notes, aucun repère de sens n'est en cause (`toit_chef/pcbway/mail_2026-12-14.txt`).

**Tag V4.2, questions de PCBWay du 17 décembre 2026 avant la soudure (W1173826AS3FR21)** : (1) fil d'antenne de 29 mm
non acheté par PCBWay, pastille ANT laissée vide, le fil est soudé après la découpe du panneau (il traverserait les
fentes) ; (2) BT1 ML414H soudée à la main après refusion, à plat dans le cercle, languette + sur la pastille « + »
(VBAT, près de R2), languette − sur « − » (GND), fer à 260 °C au plus, moins de 5 s par languette. Image de référence
`tag_v42/pcbway/BT1_soldering_2026-12-17.png`, réponse `tag_v42/pcbway/mail_2026-12-17.txt`.

**Portatif, pièces signalées par PCBWay le 18 décembre 2026 (T-3FR8W1173826A)** (`portatif/pcbway/`, tableau reçu et
réponse `mail_2026-12-18.txt`) :
- U5 ME6211 : pas de pastille pour la broche 4 (non connectée), voulu ; monter tel quel, broche 4 en l'air.
- J6, J8 SMA-KWE901 : la pièce achetée est traversante coudée ; les pastilles (trois, dessus seulement) attendent une
  SMA de bord de carte. Demandé : la même SMA de bord que J1 du toit voie (T-3FR16).
- LS1 ALS-PT19 (1,7 × 0,8) sur pastilles 0805 (écart intérieur 0,82 mm) : soudure plus petite acceptée.
- J2 A2541HWR-8P coudée : couchée, elle couvrirait U6 ou U1 ; non montée, envoyée en vrac.
- SMA traversantes : renvoyées avec les cartes (option C).

**18 décembre 2026, photo de BT1 posée (tag V4.2)** (`tag_v42/pcbway/BT1_photo_PCBWay_2026-12-18.png`) : pile à plat dans
son cercle, une languette sur la petite pastille du coin (« − », GND), l'autre sur la longue pastille du bord (« + »,
VBAT). La face visible ne dit pas à coup sûr quel côté est le +, d'où la demande d'un contrôle au multimètre sur la
première carte (longue pastille positive) avant de souder les autres (`tag_v42/pcbway/mail_2026-12-18.txt`).

### Tag V4.2 : mesure de BT1 par PCBWay (19 décembre)

Vidéo de PCBWay (`tag_v42/pcbway/BT1_mesure_PCBWay_2026-12-19.jpg`, image tirée de la vidéo) : pile posée selon les
repères + et − de la carte, multimètre entre ses pastilles. Lecture de 0,7 à 1,2 V, environ 1,0 V, alors que la
ML414H-IV01E est livrée entre 2,3 et 2,8 V à vide (fiche Seiko). Le signe et les pointes ne sont pas lisibles avec
certitude sur la vidéo. Réponse préparée (`tag_v42/pcbway/mail_2026-12-19.txt`) : refaire la mesure en continu,
pointe rouge sur la grande pastille + (VBAT), noire sur la petite − (masse), et mesurer une pile non soudée du même
lot ; arrêter la soudure si la pile non soudée est à 2,3–2,8 V et la soudée à 1 V (chauffe ou courant consommé).

### Tag V4.2 : tension de BT1, précision à PCBWay (20 décembre)

Explication probable des 1 V mesurés : la pile est reliée directement à l'alimentation de la nRF52820 (R2 = 0 Ω, ni
interrupteur ni régulateur) ; la puce vierge consomme et la ML414H ne contient que 1 mAh, d'où une pile vidée en
quelques heures après la soudure. Réponse à PCBWay (`tag_v42/pcbway/mail_2026-12-20.txt`) : mesurer une pile dans
les 5 minutes qui suivent sa soudure ; 2,3 à 2,8 V : continuer ; déjà vers 1 V alors qu'une pile seule est bonne :
arrêter (chauffe possible). À la réception, programmer les tags puis les charger sans attendre.

### Portatif : J6 et J8 non montés (21 décembre)

PCBWay ne peut pas souder la SMA sur J6 et J8 : pastilles sur une seule face, la prise s'arracherait
(`portatif/pcbway/SMA_J6_J8_PCBWay_2026-12-21.png`). Réponse (`portatif/pcbway/mail_2026-12-21.txt`) : J6 et J8 non
montés. Montage à la main :
- J8 (sortie du préampli vers le module) : câble U.FL court dont une extrémité est coupée, âme sur la pastille centrale,
  tresse sur les pastilles de masse ; l'autre extrémité sur l'IPEX du module. Aucun effort mécanique, câble intérieur.
- J6 (antenne GPS externe) : inutile tant que l'antenne céramique ANT1 suffit (P1.09 à 1) ; sinon, même câble vers
  une traversée SMA fixée dans le boîtier.

### Tag V4.2 : BT1 validée (22 décembre)

Vidéo de PCBWay (`tag_v42/pcbway/BT1_mesures_2026-12-22.jpg`, images tirées de la vidéo) : piles seules environ
2,47 V, pile tout juste soudée environ 2,45 V, dans la plage Seiko (2,3 à 2,8 V à la livraison). Bobine ML414H-IV01E,
LCSC C167511, code date 26+ (`BT1_bobine_2026-12-22.jpg`). Les 1 V du 19 décembre venaient donc de la puce vierge qui
vide la pile. Accord donné pour souder toutes les cartes (`tag_v42/pcbway/mail_2026-12-22.txt`).

### Toit chef : sens de LED1 redemandé (23 décembre)

PCBWay (T-3FR14W1173826A) redemande la cathode de LED1 sur une image de R7, R8, R9, LED1 et C5. Réponse avec l'image
annotée (`toit_chef/pcbway/LED1_cathode_2026-12-23.png`, `mail_2026-12-23.txt`) : cathode sur la pastille du bas, loin
de R9, reliée à la masse (Y = 36,6 mm), comme dans les réponses du 7 et du 9 décembre.

### Toit chef : antenne GPS ANT1 à broche décentrée (23 décembre)

La BWGNSCNX25-25W4 achetée a sa broche décentrée, alors que le trou de la carte est au centre du cadre de 25 × 25 mm
(`toit_chef/pcbway/ANT1_PCBWay_2026-12-23.png`). Réponse (`mail_2026-12-23_ANT1.txt`) : poser la pièce telle quelle,
céramique en haut, bords parallèles à ceux de la carte, corps de l'antenne décalé vers l'intérieur de la carte (côté
J2, X décroissant), broche du côté du bord X = 112 : le carré ne dépasse pas du bord et s'éloigne de U10 (96 ; 44).

Correction le même jour : PCBWay a proposé le corps vers le bord du haut (`ANT1_PCBWay_proposition_2026-12-23.jpg`), ce qui
masque le trou de fixation d'angle ; le côté J2 est pris par le support 18650. Pose retenue (`mail_2026-12-23_ANT1_b.txt`,
`ANT1_pose_corrigee_2026-12-23.jpg`) : tourner de 180° autour de la broche, corps vers U10, environ 2 mm de jeu avec U10. Confirmé par PCBWay le 23 décembre au soir.

### Toit chef : pose de ANT1 validée (26 décembre)

Photo PCBWay de l'antenne tournée (`toit_chef/pcbway/ANT1_PCBWay_pose_2026-12-26.jpg`) : broche côté bord de carte,
corps vers U10 sans contact (environ 1 à 2 mm), trou de fixation d'angle dégagé. Validée (`mail_2026-12-26_ANT1.txt`).

### Toit chef : échantillon PCBWay validé (29 décembre)

Photos de l'échantillon (`toit_chef/pcbway/echantillon_polarites_2026-12-29.jpg`, carte tournée de 180°) comparées
aux Gerber V1.1 et au fichier de placement : broche 1 de U1, U2, U3, U4, U5, U6, U10, U16 et Q1 sur le point ou le bon
côté, D1 cathode côté double trait, LED1 cathode à l'opposé de R9, « + » du support 18650 côté F1, ANT1 comme convenu.
Tout est conforme ; soudure des traversants autorisée (`mail_2026-12-29.txt`).

### Tag V4.2 : échantillon PCBWay validé (29 décembre)

Photos du panneau assemblé (`tag_v42/pcbway/echantillon_LS1_2026-12-29.jpg`, `echantillon_zoom_2026-12-29.jpg`) ;
PCBWay encadre LS1. Sur les 9 tags, la puce de l'ALS-PT19 (collée sur la patte collecteur, le fil va à l'émetteur) est
sur la pastille VDD (collecteur en haut dans le dessin) : correct. Point A1 de U1 et broche 1 de X1 côté point de
sérigraphie : corrects. Soudure de finition autorisée (`mail_2026-12-29.txt`).

### Tag V4.2 : radiographies PCBWay validées (30 décembre)

12 vues aux rayons X (`tag_v42/pcbway/rayons_X_2026-12-30.jpg`, zoom `rayons_X_U1_2026-12-30.png`) : 44 billes de U1
présentes, rondes et régulières, sans pont ; les 5 places vides (B1, B2, C3, D1, D2) sont celles sans bille du
boîtier. Réponse : `mail_2026-12-30.txt`.

### Portatif : échantillon PCBWay, support 18650 à l'envers (31 décembre)

Photo de l'échantillon (`portatif/pcbway/echantillon_2026-12-31.jpg`) redressée et superposée au Gerber V2.1.3
(`BT1_superposition_gerber_2026-12-31.jpg`) : le ressort (contact −) de BT1 est à droite, côté F1 et du « + » de
sérigraphie caché sous le support ; le contact plat + est à gauche, sur la pastille reliée à la protection (B−).
Demande de le tourner de 180° (`mail_2026-12-31.txt`, `BT1_inverse_2026-12-31.jpg`). LED1, D2, U2 (point), U10, U1,
U6, U8, U13 / U15 : corrects. Marquages de U3, U4, D1 et BZ1 illisibles sur les photos. Support retourné par PCBWay le 31 décembre (`BT1_corrige_2026-12-31.jpg`) : correct.
