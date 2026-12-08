# Liste de commande — table d'essai de la station (étage 1)

Ce qu'il faut pour les essais d'hiver du dossier (`DOSSIER_STATION_RUCHER.md`, § 11) : le kit de quatre caméras sur
Raspberry Pi 5, la caméra d'appât, la consommation, l'arrêt et le réveil.

Prix TTC et stocks relevés le 5 décembre 2026 sur les fiches des boutiques. **Le prix du Raspberry Pi bouge vite cette
année : à revérifier au moment de payer.** Les boutiques allemandes affichent 19 % de TVA ; le total peut bouger de
1 % pour une livraison en France.

## À commander maintenant

### Commande 1 — Welectron (Allemagne) : ce qui a cinq semaines de délai

| Qté | Pièce | Référence | Prix | Total | Stock |
|---|---|---|---|---|---|
| 1 | Kit Arducam : 4 caméras OV9281 synchronisées et carte Camarray | B0267 (art. AC2-202670) | 279,00 € | 279,00 € | commandable, ≈ 5 semaines ; port gratuit vers la France d'après la fiche |
| 2 | Objectif M12 de 12 mm, F2.0 (les deux longues focales) | Arducam LN065, M2512ZH03 (art. AC3-700650) | 14,90 € | 29,80 € | bientôt en stock, ≈ 5 semaines |
| 1 | Pile d'horloge du Raspberry Pi 5 | RTC Battery | 5,90 € | 5,90 € | non précisé |
| | **Sous-total** | | | **314,70 €** | |

- Kit : https://www.welectron.com/Arducam-B0267-1MP4-Quadrascopic-Monochrome-Camera-Bundle-Kit-for-Raspberry-Pi_1
- Objectif : https://welectron.com/Arducam-LN065-12mm-M12-lens-M2512ZH03-for-USB-Camera1-27-1-28-1-29_1

### Commande 2 — BerryBase (Allemagne) : le Raspberry, en stock

| Qté | Pièce | Référence | Prix | Total | Stock |
|---|---|---|---|---|---|
| 1 | Raspberry Pi 5, 4 Go | RPI5-4GB | 123,90 € | 123,90 € | en stock (100+), 1 à 3 jours |
| 1 | Refroidisseur actif | RPI5-ACOOL | 5,90 € | 5,90 € | en stock |
| 1 | Alimentation USB-C 27 W | RPI5NT5AW | 12,40 € | 12,40 € | en stock |
| (1) | Carte microSD SanDisk Extreme 64 Go A2 — seulement si vous n'en avez pas (32 Go suffisent) | | 26,50 € | (26,50 €) | en stock |
| | **Sous-total** (hors port, non relevé) | | | **142,20 €** (168,70 € avec la carte) | |

- https://www.berrybase.de/raspberry-pi-5-2gb-ram (la fiche liste toutes les mémoires et les accessoires)

### Commande 3 — Kubii (France) : la caméra d'appât

| Qté | Pièce | Référence | Prix | Total | Stock |
|---|---|---|---|---|---|
| 1 | Raspberry Pi Camera Module 3, objectif standard 75° | Camera Module 3 | 32,10 € | 32,10 € | 152 en stock |
| 1 | Nappe caméra pour Raspberry Pi 5, 200 mm (option proposée sur la fiche) | | 1,32 € | 1,32 € | |
| | **Sous-total** (hors port) | | | **33,42 €** | |

- https://www.kubii.com/en/cameras-sensors/3878-camera-module-v3-raspberry-pi-3272496313699.html

### Total

**490,32 €**, ou 516,82 € avec la carte microSD, hors ports de BerryBase et de Kubii.

## À commander après avoir le kit en main

Quelques euros chacun ; la référence exacte se choisit en regardant les pièces.

| Pièce | Ce qu'il faut regarder |
|---|---|
| 2 porte-objectifs M12 plus hauts (12 à 13 mm) pour les objectifs de 12 mm | l'entraxe des deux vis sur la carte caméra : 18 mm → Arducam LH003 (plastique, 12 mm) ; 20 mm → Arducam U0756M13 (métal, 13 mm). Inutile si le porte-objectif d'origine permet la mise au point |
| Nappes longues entre les caméras et la carte Camarray : 2 de 300 mm, 2 de 500 mm | 22 broches, pas de 0,5 mm, contacts sur les faces opposées, comme les quatre nappes de 150 mm du kit |
| Wattmètre USB-C (≈ 15 €, est.) | seulement si vous n'avez rien pour mesurer la consommation sous 5 V |

Les quatre nappes de 150 mm du kit suffisent pour les premiers essais (pilote, 45 images par seconde, images du même
instant). Si les nappes de 500 mm dégradent le signal, Arducam prévoit des rallonges par câble HDMI (réf. B0091,
jusqu'à 3 m environ).

## Rien à acheter

- Une planche ou un profilé bien droit d'un mètre, pour poser les caméras.
- Une bille noire de 25 mm (essai de netteté à 20 m) ; des feutres peinture (essai de lecture des marques).
- Pas d'écran ni de clavier : le Raspberry se pilote par le réseau.

## À savoir avant de payer

1. **Le Raspberry Pi 5 à 2 Go est introuvable** (rupture chez BerryBase, Welectron, Kubii, LDLC et RS). Le 4 Go est
   en stock chez BerryBase ; Welectron l'affiche à 118 € mais en rupture, LDLC à 174,95 €. Le dossier comptait 90 €.
2. **Le kit sur Raspberry Pi 5 reste le premier risque.** Arducam le donne compatible, avec son pilote « Pivariety » à
   installer, et annonce 45 images par seconde. Une ancienne fiche de revendeur parlait de 30 images par seconde sur
   Raspberry, et le forum d'Arducam montre des installations laborieuses de cartes Camarray sur Pi 5. Repli prévu :
   deux caméras Global Shutter (`ETUDE_STEREO.md`).
3. **Système** : Raspberry Pi OS Bookworm 64 bits. Le guide d'Arducam ne cite que Bookworm pour le Pi 5.
4. **Nappe entre la carte Camarray et le Pi 5** : 22 broches des deux côtés. La fiche d'Arducam en liste une de
   300 mm dans la boîte, celle de Welectron non. À vérifier à l'ouverture ; sinon c'est la même nappe que ci-dessus.
5. **Gotronic a retiré le kit de sa gamme** ; Welectron est la seule boutique européenne où j'ai trouvé un prix.

## Effet sur le budget

L'étage 1 passe de ≈ 500 € à ≈ 550 € une fois ajoutés les porte-objectifs, les nappes longues et les ports ; la
station complète de ≈ 1 230 € à ≈ 1 280 €. Le dossier est corrigé.

## Suivi

| Commande | Passée le | Reçue le | Remarques |
|---|---|---|---|
| 1 — Welectron | | | |
| 2 — BerryBase | | | |
| 3 — Kubii | | | |

## Sources

- Kit B0267 : https://www.welectron.com/Arducam-B0267-1MP4-Quadrascopic-Monochrome-Camera-Bundle-Kit-for-Raspberry-Pi_1 ;
  fiche du fabricant : https://www.arducam.com/product/arducam-1mp4-quadrascopic-camera-bundle-kit-for-raspberry-pi-nvidia-jetson-nano-xavier-nx-four-ov9281-global-shutter-monochrome-camera-modules-and-camarray-camera-hat/ ;
  kit retiré chez Gotronic : https://www.gotronic.fr/art-kit-4-cameras-camarrey-b0267-33236.htm
- Guide de mise en route de la carte Camarray (connecteurs, pilote, Pi 5) :
  https://arducam-doc.pages.dev/Raspberry-Pi-Camera/Multi-Camera-CamArray/quick-start ;
  forum : https://forum.arducam.com/t/camarray-hat-wont-connect-to-raspberry-pi-5/8281
- Objectif LN065 : https://welectron.com/Arducam-LN065-12mm-M12-lens-M2512ZH03-for-USB-Camera1-27-1-28-1-29_1 ;
  porte-objectifs : https://welectron.com/Arducam-LN003-1-25-M12-Mount-6mm-Focal-Length-Camera-Lens-M2506ZH04
- Raspberry Pi 5 : https://www.berrybase.de/raspberry-pi-5-2gb-ram ; https://www.welectron.com/Raspberry-Pi-5-4-GB-RAM_1 ;
  https://welectron.com/Raspberry-Pi-5-2-GB_1 ; https://kubii.com/en/4106-raspberry-pi-5.html ;
  https://www.ldlc.com/fiche/PB00718329.html ; https://fr.rs-online.com/web/p/raspberry-pi/0219252
- Camera Module 3 : https://www.kubii.com/en/cameras-sensors/3878-camera-module-v3-raspberry-pi-3272496313699.html
