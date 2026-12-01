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

Sur les deux cartes, l'une des pastilles 25/26 (DCCH ou RESET) est reliée au 3V3 : on ne se sert pas de P0.18.

## Toit, carte chef (`toit_chef`, 112 × 84 mm)

| Fonction | Broche nRF52840 | Remarque |
|---|---|---|
| Liaison aux 4 voies : SDA ou SCL | P0.04 | rappel 2,2 kΩ (R11) au 3V3, commune aux 4 connecteurs J3 à J6 |
| Liaison aux 4 voies : SCL ou SDA | P0.12 | rappel 2,2 kΩ (R10) au 3V3, commune aux 4 connecteurs |
| Ligne commune aux voies n° 1 | P0.03 | sur les 4 connecteurs |
| Ligne commune aux voies n° 2 | P0.28 | sur les 4 connecteurs |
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

Connecteurs des voies J3 à J6 (JST PH 6 points, de gauche à droite vu de dessus) : P0.03, P0.04, P0.12, GND, P0.28, alimentation
(VSYS : USB ou accu, avant le régulateur 3,3 V). Il faut les fichiers de la carte voie pour savoir de quel côté est la broche 1
et à quoi servent P0.03 et P0.28.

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
| Aiguillage RF côté antenne (U15) | P0.09 (NFC1) | 1 = vers le préampli, 0 = vers le direct |
| Aiguillage RF côté module (U13) | P0.15 | 1 = direct, 0 = sortie du préampli |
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

Voies RF (protocole de l'appli : 0 préampli, 1 direct, 2 atténuateur) :

| Voie | P0.09 | P0.15 |
|---|---|---|
| 0, préampli | 1 | 0 |
| 1, direct | 0 | 1 |
| 2, atténuateur | 0 | 0 |

L'atténuateur correspond aux deux aiguillages croisés : le signal ne passe que par la fuite des commutateurs, soit environ 25 dB de moins.

Points à vérifier sur la carte montée (le suivi du cuivre ne les explique pas) :

- la sortie du survolteur SX1308 (5 V : diode D3, pont R14/R15) ne semble reliée qu'à C6 et R14 ;
- une extrémité de R19 (100 Ω, côté P0.09) ne semble reliée à rien. Le préampli SKY65405 est alimenté en permanence par FB1.
