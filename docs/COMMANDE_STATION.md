# Liste de commande — station de rucher complète

Tout ce qu'il faut acheter pour construire la station dessinée dans `CONCEPTION_STATION.md`, les quatre compléments
compris. Les pièces à fabriquer (imprimante, CNC) sont dans `materiel/station/NOMENCLATURE.md`.

Prix TTC. « relevé » : lu sur la fiche d'un marchand les 5 et 6 décembre 2026. « est. » : estimation de ma part, à
plus ou moins 30 %. Ports non comptés. **Rien n'est commandé : c'est une liste.**

## Ce que ça coûte

| Lot | Montant | Le dossier comptait |
|---|---|---|
| Table d'essai (étage 1) : Raspberry Pi 5, kit des 4 caméras, caméra d'appât | 500,32 € | ≈ 550 € |
| Mécanique : profilés, pied, plateau tournant, moteur, nacelles, boîtiers | 498,81 € | ≈ 235 € avec l'électronique |
| Électronique de la tête | 177,60 € | (compris ci-dessus) |
| Énergie et 4G (étage 3) | 589,28 € | ≈ 495 € |
| Les quatre compléments | 239,47 € | ≈ 30 € (la seule caméra de veille) |
| **Total** | **2 005,48 €** | ≈ 1 280 € |

Sur ce total, 1 305,48 € sont des prix relevés ; le reste est estimé.

**Pourquoi c'est plus que dans le dossier.** Le dossier chiffrait la mécanique à grands traits. Dessinée pièce par pièce,
elle demande trois mètres de profilé au prix réel, douze équerres, un axe d'acier et ses roulements, un vrai boîtier, des vitres, de la visserie inox, du
filament, et une électronique de tête complète (superviseur, trois abaisseurs, fusibles, câbles). Les compléments n'étaient
pas au budget. L'atelier fournit sans doute déjà une partie des fournitures (contreplaqué, filament, visserie, fils) :
compter alors 100 à 150 € de moins.

**Par quoi commencer.** La table d'essai d'abord (`COMMANDE_TABLE_ESSAI.md`) : elle dit si le kit des quatre caméras
tient ses promesses, et tout le reste en dépend. Les pièces marquées « à vérifier » dans la conception se mesurent à
la réception, avant d'usiner ou d'imprimer ce qui s'y fixe.

## Mât, barre et portique

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 3 | Profilé aluminium 30 x 30, rainure de 6 mm, longueur 1 m | RS PRO 761-3280 | 27,73 € | 83,19 € | relevé ; mât 904 + potelet 84 ; barre 1000 ; 2 poteaux de 340 + traverse de 300 |
| 12 | Équerre de série 30 pour rainure de 6 mm | même gamme que le profilé | 2,50 € | 30,00 € | est. ; 3 au pied du mât, 1 sous la barre, 3 sous le plateau d'appât, 4 aux poteaux, 1 au potelet |
| 1 | Écrous en T pour rainure de 6 mm : 50 en M5, 15 en M4 | même gamme | 18,00 € | 18,00 € | est. ; le lot ; 47 et 14 utilisés |
| | **Sous-total** | | | **131,19 €** | |

## Pied, axe et roulements

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Contreplaqué bouleau filmé de 18 mm, demi-panneau 1250 x 1250 mm | négoce de bois | 45,00 € | 45,00 € | est. ; les sept plaques y tiennent ; des chutes suffisent |
| 1 | Bride de sol ronde taraudée 1"1/4 (33/42), fonte malléable galvanisée, 4 trous | plomberie | 9,00 € | 9,00 € | est. ; Ø 92 à 106 mm selon les marques : cotes à relever sur la pièce |
| 1 | Tube d'acier galvanisé fileté 1"1/4 (33/42), longueur 200 mm, épaisseur 3,2 | plomberie | 8,00 € | 8,00 € | est. ; à recouper au besoin |
| 2 | Roulement à billes 6810-2RS (61810), 50 x 65 x 7 mm | « adaptable » (50factory) | 4,00 € | 8,00 € | relevé ; une grande marque coûte 37 à 78 € : inutile ici ; inox en option |
| 3 | Pied de nivellement M10 x 100, patin de Ø 50 | quincaillerie | 4,00 € | 12,00 € | est. |
| 3 | Douille à frapper M10 | quincaillerie | 1,00 € | 3,00 € | est. |
| 3 | Ancre de sol à visser, 40 cm | jardinerie | 5,00 € | 15,00 € | est. ; obligatoires : sans elles la station bascule vers 47 km/h |
| | **Sous-total** | | | **100,00 €** | |

## Entraînement et butée

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Motoréducteur pas à pas 26,85:1 | STEPPERONLINE 17HS19-1684S-PG27 | 64,90 € | 64,90 € | relevé ; prix du dossier (5 déc.) ; 33,72 $ vus chez un revendeur hors d'Europe, port et taxes en plus |
| 1 | Poulie GT2 de 20 dents, alésage 8 mm, pour courroie de 6 mm | pièces d'imprimante 3D | 4,00 € | 4,00 € | est. |
| 2 | Courroie GT2 fermée de 232 mm (116 dents), largeur 6 mm | ServoCity 3423-0006-0232 (eu.robotshop) | 4,50 € | 9,00 € | relevé ; une de rechange ; sur commande ; Gates 232-2MGT-06 convient aussi |
| 1 | Pilote de moteur TMC2209 (module enfichable) | pièces d'imprimante 3D | 7,00 € | 7,00 € | est. |
| 1 | Carte support à borniers pour pilote enfichable, condensateur 100 µF 35 V |  | 5,00 € | 5,00 € | est. |
| 2 | Capteur à effet Hall à collecteur ouvert, boîtier TO-92 | US5881 ou A3144 | 1,50 € | 3,00 € | est. ; un de rechange |
| 1 | Aimants néodyme Ø 6 x 2 mm |  | 4,00 € | 4,00 € | est. ; le lot |
| | **Sous-total** | | | **96,90 €** | |

## Nacelles, boîtiers et fournitures

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 6 | Verre minéral plat de montre, Ø 30 x 1,5 mm | fournitures d'horlogerie | 2,50 € | 15,00 € | est. ; 4 nacelles, 1 caméra d'appât, 1 de rechange |
| 1 | Boîtier ABS étanche 200 x 150 x 77 mm | RS 364-8138 | 42,72 € | 42,72 € | relevé ; le boîtier d'électronique |
| 1 | Boîtier étanche d'environ 160 x 90 x 60 mm |  | 15,00 € | 15,00 € | est. ; le récepteur de tags |
| 1 | Filament ASA clair, 1 kg |  | 30,00 € | 30,00 € | est. ; les pièces en demandent 0,69 kg |
| 1 | Inserts à visser dans le bois : 12 en M6, 6 en M5 | quincaillerie | 9,00 € | 9,00 € | est. ; le lot |
| 1 | Inserts laiton à poser à chaud, M4 |  | 5,00 € | 5,00 € | est. ; le lot ; 16 utilisés |
| 1 | Visserie inox : M3, M4, M5, M6, M8, rondelles, écrous frein | quincaillerie | 30,00 € | 30,00 € | est. ; détail dans CONCEPTION_STATION.md, § 7 |
| 1 | Goulotte adhésive 16 x 10 mm (2 m), gaine fendue, colliers, mastic silicone neutre, mousse adhésive |  | 24,00 € | 24,00 € | est. |
| | **Sous-total** | | | **170,72 €** | |

## Électronique de la tête

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Raspberry Pi Pico 2 | Kubii | 6,00 € | 6,00 € | relevé ; le superviseur |
| 1 | Carte à borniers pour Pico |  | 8,00 € | 8,00 € | est. |
| 1 | Abaisseur de tension 5 V 5,5 A | Pololu D36V50F5 (eu.robotshop) | 29,60 € | 29,60 € | relevé ; 2 en stock le 6 déc. |
| 1 | Abaisseur de tension 5 V 0,5 A | Pololu D24V5F5 ou équivalent | 6,00 € | 6,00 € | est. ; alimente le Pico jour et nuit |
| 1 | Abaisseur de tension 6 V 2,5 A | Pololu D24V22F6 ou équivalent | 12,00 € | 12,00 € | est. ; le servomoteur |
| 1 | 2 transistors 2N7000, 1 diode Schottky 1N5817, résistances 47 kΩ, 10 kΩ, 100 kΩ |  | 3,00 € | 3,00 € | est. |
| 1 | 4 porte-fusibles à lame et fusibles 1, 2, 2 et 5 A |  | 10,00 € | 10,00 € | est. |
| 1 | Module inclinomètre (MPU-6050 ou LSM6DS3) |  | 4,00 € | 4,00 € | est. |
| 1 | Module température et humidité (SHT31 ou BME280) |  | 6,00 € | 6,00 € | est. |
| 4 | Nappe 22 broches au pas de 0,5 mm, 500 mm, contacts sur les faces opposées |  | 5,00 € | 20,00 € | est. ; comme celles du kit, en plus long |
| 1 | Paire d'adaptateurs caméra vers HDMI | Arducam B0091 | 18,00 € | 18,00 € | est. ; pour la caméra d'appât |
| 1 | Câble HDMI fin de 2 m |  | 8,00 € | 8,00 € | est. |
| 1 | Connecteur étanche 2 broches (les deux moitiés), câble silicone 2 x 1,5 mm² (2 m) |  | 12,00 € | 12,00 € | est. |
| 1 | Cordons : USB-C à fils nus, 2 micro-USB courts, USB-A vers USB-C de 1,5 m |  | 15,00 € | 15,00 € | est. |
| 1 | Bornes à levier, fil silicone 0,5 mm², cosses, connecteurs |  | 20,00 € | 20,00 € | est. |
| | **Sous-total** | | | **177,60 €** | |

## Complément — antenne directive

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Antenne plate 2,4 GHz, 8,5 dBi, 125 x 97 x 30 mm, sortie N femelle | WiMo PA-2408B (réf. 18627) | 40,90 € | 40,90 € | relevé ; en stock ; fixation orientable fournie |
| 1 | Câble coaxial N mâle vers SMA mâle, 1 m | WiMo 40331 | 15,00 € | 15,00 € | est. |
| 1 | Deuxième carte du récepteur portatif | à refaire fabriquer comme la première | — | — | non chiffrée ici |
| | **Sous-total** | | | **55,90 €** | |

## Complément — cage de capture

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Servomoteur étanche de taille standard, 25 kg·cm | DS3225MG | 27,00 € | 27,00 € | relevé ; 26,95 € pour un équivalent sans marque ; 23 £ au Royaume-Uni |
| 2 | Contact magnétique à lame souple (type alarme) avec son aimant |  | 3,00 € | 6,00 € | est. ; « fermée » et « ouverte » |
| 1 | Bouton-poussoir étanche de Ø 16 |  | 5,00 € | 5,00 € | est. ; le bouton « fait » |
| 1 | 2 tiges inox Ø 5 x 250 mm, 2 tiges filetées M5 x 140 mm | quincaillerie | 9,00 € | 9,00 € | est. |
| 1 | Polycarbonate 3 mm, 200 x 200 mm |  | 6,00 € | 6,00 € | est. ; le plafond de la cage |
| 1 | Coupelle et mèche |  | 5,00 € | 5,00 € | est. |
| | **Sous-total** | | | **58,00 €** | |

## Complément — distributeur d'appât

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Distributeur à 5 compartiments, minuterie, Ø 29 cm | Cat Mate C500 | 59,57 € | 59,57 € | relevé ; en réassort le 6 déc. |
| | **Sous-total** | | | **59,57 €** | |

## Complément — caméra de veille

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Caméra USB grand angle 180°, carte de 38 x 38 mm | type ELP (capteur de 2 à 5 Mpx) | 55,00 € | 55,00 € | est. ; 72,20 $ relevés pour un modèle de 5 Mpx |
| 1 | Dôme acrylique de Ø 50 à collerette |  | 6,00 € | 6,00 € | est. |
| 1 | Câble USB de 2 m |  | 5,00 € | 5,00 € | est. |
| | **Sous-total** | | | **66,00 €** | |

## Énergie et 4G (étage 3 du dossier)

| Qté | Pièce | Référence | Prix | Total | |
|---|---|---|---|---|---|
| 1 | Panneau monocristallin 115 W 12 V, 1015 x 668 x 30 mm, 8 kg | Victron BlueSolar (Kitsolaire-discount) | 98,10 € | 98,10 € | relevé ; prix de promotion ; 130,80 € sinon |
| 1 | Régulateur solaire MPPT 75/10 à sortie utilisation | Victron SmartSolar (Wattuneed) | 76,23 € | 76,23 € | relevé ; 64,25 € relevés ailleurs le 5 déc. |
| 1 | Batterie LiFePO4 12,8 V 30 Ah | Pearl | 179,95 € | 179,95 € | relevé ; coupure de charge au froid non précisée ; PowerBrick+ PB+12/30 : 290,40 € |
| 1 | Sonde de batterie Victron Smart Battery Sense |  | 40,00 € | 40,00 € | est. ; permet au régulateur de couper la charge sous 5 °C si la batterie ne le fait pas |
| 1 | Châssis inclinable du panneau et 4 ancres à visser |  | 40,00 € | 40,00 € | est. |
| 1 | Coffret étanche pour la batterie et le régulateur |  | 25,00 € | 25,00 € | est. |
| 1 | Câble 2 x 2,5 mm² (10 m) et gaine, câbles solaires MC4, porte-fusibles 15 A et 7,5 A |  | 40,00 € | 40,00 € | est. |
| 1 | Modem 4G et GPS au format Pi Zero | Waveshare SIM7600G-H 4G HAT (B) | 78,00 € | 78,00 € | relevé ; 75,99 $ |
| 1 | Carte SIM |  | 12,00 € | 12,00 € | relevé ; voir le dossier, § 5.4 |
| | **Sous-total** | | | **589,28 €** | |

## Table d'essai (étage 1)

Détail, boutiques et liens dans `COMMANDE_TABLE_ESSAI.md` : 490,32 € relevés le 5 décembre, plus deux porte-objectifs
à choisir pièces en main (≈ 10 €, est.). Les quatre nappes de 500 mm sont comptées ici avec l'électronique de la tête.

## Remarques avant de commander

1. **Profilés** : toute série 30 x 30 à rainure de 6 mm convient, à condition de prendre équerres et écrous en T dans la
   même gamme. Regarder le diamètre du trou central : 6,8 mm se taraude en M8 (vis en bout du mât et des poteaux), 5 mm en M6.
2. **Bride de sol** : son diamètre, son perçage et la hauteur de son bossage changent d'une marque à l'autre. Ils se relèvent
   sur la pièce ; les trous correspondants sont sur des calques « A_VERIFIER » des DXF.
3. **Nappes de 500 mm** : avec l'écartement de 0,90 m des longues focales, il reste 0 à 25 mm de mou selon la place de la
   carte Camarray dans le boîtier. Si c'est trop juste : écartement de 0,86 m (les nacelles coulissent), ou nappes de 600 mm
   si elles passent les essais d'hiver.
4. **Batterie** : en prendre une dont la fiche écrit la coupure de charge sous 0 °C, ou ajouter la sonde Victron.
5. **Cage et distributeur** ne se montent pas en même temps : on peut n'acheter que l'un des deux pour commencer.
6. **Récepteur de tags** : c'est une deuxième carte du portatif ; elle n'est pas chiffrée ici.

## Liens des fiches consultées le 6 décembre 2026

- Antenne WiMo PA-2408B : https://www.wimo.com/fr/pa-2408b
- Distributeur Cat Mate C500 : https://eu.robotshop.com/products/cat-mate-c500-5-meal-automatic-pet-feeder-w-digital-timer-eu-d
- Panneau Victron BlueSolar 115 W : https://kitsolaire-discount.com/gb/solar-panel/1531-panneau-solaire-115w-12v-mono-bluesolar-victron-energy-8719076057796.html
- Batterie PowerBrick+ PB+12/30 : https://www.wattuneed.com/fr/batteries-lithium/20750-batterie-lithium-powerbrick-pb1230-30-ah-128-v-lifepo4-0768563817007.html
- Motoréducteur 17HS19-1684S-PG27 (caractéristiques) : https://www.oyostepper.com/goods-301-Nema-17-Stepper-Motor-Bipolar-L%3D48mm-w-Gear-Ratio-27-1-Planetary-Gearbox.html
- Courroie GT2 fermée de 232 mm : https://eu.robotshop.com/products/servocity-2mm-pitch-gt2-timing-belt-6mm-width-232mm-pitch-length-116-tooth
- Roulement 61810-2RS : https://www.50factory.com/pieces-neuves/130348-roulement-61810-2rs.html
- Servomoteur DS3225MG : https://proto-pic.co.uk/product/25kg-waterproof-digital-servo-motor-with-metal-gears
- Distributeur, dimensions et masse : https://www.bricomarche.com/p/c500-distrib-auto-minuterie-numerique-pet-mate/0035368003653

Les autres prix « relevé » (profilés et boîtier RS, Pololu, Pico, régulateur, batterie Pearl, modem) ont été lus le même
jour sur les fiches des marchands cités ; je n'ai pas gardé leurs adresses.
