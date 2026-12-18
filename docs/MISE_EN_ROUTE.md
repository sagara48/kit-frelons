# Première mise sous tension des cartes

Cette fiche sert à la première programmation de chaque carte. Pour chacune, elle donne quoi vérifier avant, la commande
à lancer, ce qu'on doit voir, et quoi faire si ça ne marche pas.

Les firmwares ont été écrits sans les cartes sous la main. Certains points sont donc des **hypothèses**, marquées ⚠ :
c'est là qu'il faut regarder en premier si quelque chose cloche.

## Liste de contrôle à la réception (à cocher)

Ordre conseillé : platine de programmation → chargeur → tags → voies → chef → dos de l'écran → nacelle → portatif.
Pour l'USB, utiliser un **câble USB-A → USB-C** : avec un câble USB-C → USB-C, le chargeur et la platine ne s'allument pas
et les autres cartes ne se chargent que dans un sens de la fiche (défaut d'empreinte USB-C, `materiel/BROCHAGE.md`).

**Toutes les cartes, avant la première mise sous tension**
- [ ] Photo des deux faces (référence en cas de doute plus tard).
- [ ] Contrôle visuel : ponts de soudure, composants manquants, LED et diodes dans le bon sens (cathode côté masse pour les LED).
- [ ] Boutons : la nacelle arrive **sans son bouton** (pastilles trop courtes pour le TS-1102S, PCBWay ne le soude
      pas) : le souder à la main sur **deux pattes en diagonale seulement**, les deux autres coupées (voir
      `materiel/BROCHAGE.md`, « Boutons TS-1102S »). Portatif, dos de l'écran, toit chef : bouton à pattes repliées
      monté par PCBWay si la référence de remplacement est acceptée ; sinon boutons en vrac, à souder sur quatre pattes.
- [ ] Boutons TS-1102S, **au multimètre, bouton relâché** : pas de continuité entre les deux côtés du bouton. Continuité permanente
      = bouton vu toujours appuyé : relever deux pattes en diagonale (voir `materiel/BROCHAGE.md`, « Boutons TS-1102S »).
      Le portatif V2.1.2, le dos de l'écran V1.1 et le toit chef V1.1 sont câblés pour marcher dans les deux cas.
- [ ] Résistance 3V3 ↔ GND et entrée accu ↔ GND : plus de quelques kΩ.

**Platine de programmation (rev2)**
- [ ] Continuité entre les broches 3, 5, 9 du connecteur J-Link et la masse (sinon goutte de soudure, voir plus bas).
- [ ] Pointes soudées à la main : flux enlevé à l'alcool isopropylique, chaque piston descend et remonte franchement ;
      au multimètre, continuité entre chaque pointe et son point de mesure, aucune entre GND et 3V1, GND et CLK, DIO et CLK
      (0,25 mm seulement entre pastilles voisines).
- [ ] USB branché : LED allumée, 3,0 V entre les pointes VDD et GND (2,95 à 3,05 V).
- [ ] Alignement : feutre sur les quatre sommets, tag posé dans le cadre puis retiré ; les quatre marques doivent tomber
      dans les pastilles de 0,9 mm du tag. Sinon, réchauffer la soudure de la pointe décalée pour la redresser.

**Chargeur (rev2)**
- [ ] Réparation des places 5 et 6 faite (`materiel/BROCHAGE.md`).
- [ ] USB branché : LED « ON » allumée ; 3,3 V sur la broche 3V3 de J2 ; 3,0 V entre les pointes + et GND d'une place vide.
- [ ] Programmation au WCH-LinkE, puis tableau « Chargeur » plus bas.

**Tags V4.2 (un par un)**
- [ ] Programmation à la platine (`programmer.py`), tableau « Tags » plus bas. Numéros différents modulo 16 pour les
      tags d'un même kit (1 à 16 par exemple) : c'est le numéro qui fixe le cycle d'émission.
- [ ] Mesure de consommation (voir « Consommation du tag »).
- [ ] Posé sur le chargeur : « en charge » sur l'écran du chargeur et drapeau « chargeur » dans l'appli.

**Voies (×4) et chef**
- [ ] 3,3 V présent (3,25 à 3,35 V) sur chaque carte.
- [ ] Cavaliers d'identité posés sur J5 selon le tableau des voies (8 cavaliers de 2,54 mm, non fournis avec les cartes).
- [ ] Programmation J-Link de chaque carte, tableaux « Toit » plus bas.
- [ ] Câbles des voies : même ordre aux deux bouts (câble droit).
- [ ] Voies : connecteur SMA J1 regardé de dessus. Sur la première carte montée, il reste 0,8 mm entre sa bride et le
      bord de la carte (photos du 9 décembre, `materiel/BROCHAGE.md`) : sans effet sur la radio, mais visser le câble
      d'antenne à la main, en tenant le corps du connecteur.

**Dos de l'écran, nacelle, portatif**
- [ ] 3,3 V présent ; programmation J-Link ; tableaux correspondants plus bas.
- [ ] Charge de l'accu par l'USB : `charge=1` (ou LED de charge) puis arrêt quand l'accu est plein.
- [ ] Portatif : carte **V2.1.2** (U2 et boutons corrigés) ou **V2.1.1** (U2 seul). Sur une carte V2.1, U2 ne doit pas être monté.

## Matériel et fichiers

- **Sondes :**
  - J-Link (avec les nRF Command Line Tools : `nrfjprog`) pour le toit, le portatif, la nacelle, le dos de l'écran et les tags ;
  - WCH-LinkE (avec `minichlink` ou WCH-LinkUtility) pour le chargeur.
- **Alimentation de labo avec limite de courant**, réglée à 3,7 V et 150 mA pour les cartes à accu, à la place de l'accu.
  Une alimentation USB fait l'affaire si on surveille la chauffe.
- **Multimètre.**
- **Fichiers** : dans GitHub → Actions → dernière exécution « Firmwares nRF » → Artifacts.
  - `*_complet_jlink.hex` : bootloader + programme, pour la première programmation.
  - `*_maj.zip` : mises à jour suivantes, par l'appli.
- **Appli** : celle du téléphone. Ses lignes de mise au point (journal) montrent ce que chaque appareil envoie.

## Avant de brancher quoi que ce soit (toutes les cartes)

1. **Contrôle visuel** : ponts de soudure, composants tournés, sens du module E73 et des connecteurs.
2. **Court-circuit** : au multimètre, résistance entre 3V3 et GND, et entre l'entrée accu et GND. Il faut plus de quelques kΩ.
3. **Première mise sous tension** à l'alimentation limitée :
   - au repos, le courant reste sous 20 mA (sous 1 mA pour un tag) ;
   - plus de 100 mA, c'est un court-circuit : couper tout de suite.

## Première programmation des cartes nRF52840 (toit, voies, portatif, nacelle, dos de l'écran)

```
nrfjprog --recover
nrfjprog --program chef_1.9.0_complet_jlink.hex --verify --reset
```

`--recover` efface tout, y compris l'ancien bootloader signé avec la clé perdue : c'est indispensable une fois. Ensuite,
les mises à jour se font par l'appli : la carte doit accepter un `*_maj.zip` signé avec la nouvelle clé.

Si `nrfjprog` ne voit pas la puce :
- vérifier l'alimentation de la carte (le J-Link ne l'alimente pas) ;
- vérifier le câblage SWDIO / SWDCLK / GND / VTref ;
- baisser la vitesse avec `--clockspeed 1000`.

---

## Toit : chef

**À la mise sous tension**, la LED s'allume brièvement chaque seconde tant que rien n'est connecté. Elle reste allumée
quand l'appli ou l'écran est connecté.

**Dans l'appli**, se connecter au toit (« TOIT-Frelons ») :

| Vérification | Attendu | Sinon |
|---|---|---|
| Ligne `V` (version) | `V,1.9.0,1,...` | la connexion se fait mais rien n'arrive : vérifier le code du kit (protection) |
| Ligne `S` chaque seconde | batterie en %, tension 3,5 à 4,2 V | tension à 0 : pont diviseur AIN6 (P0.30) |
| USB / charge dans `S` | `usb=1` voiture branchée, `charge=1` pendant la charge | `usb` toujours 0 : la détection VBUS n'arrive pas au nRF |
| GPS (dehors, 1 à 2 min) | `sats` > 4, latitude / longitude non nulles | `sats` toujours 0 : liaison série GPS (TX P1.06 → RXD du GPS, RX P0.10) ; GPS ATGM336H à 9600 bauds |
| Boîte noire | commande `bn 0` → `K,BN,FIN,0` | rien : mémoire W25Q32 (CS P0.06, bus SPI) |
| Extinction | contact coupé (USB débranché) : extinction au bout du délai `auto` (10 min par défaut) ; bouton tenu 3 s : extinction | |
| Mise à jour par l'appli (1.9.0) | le toit redémarre sur la nouvelle version, l'appli s'y reconnecte seule ; après cela, couper puis remettre l'alimentation : la ligne `V` montre toujours la nouvelle version | l'ancienne version est revenue : le toit a été éteint avant que l'appli ou l'écran ne se reconnecte. C'est voulu (`docs/AMELIORATIONS.md`, § 13.2) : refaire la mise à jour et attendre la reconnexion |

## Toit : voies

Programmer chacune des 4 voies avec `voie_2.3.0_complet_jlink.hex`. L'identité vient des cavaliers posés sur J5,
connecteur à 2 × 3 broches des cartes commandées (le script d'origine prévoyait des ponts de soudure JP1 à JP3) :
ID0 (P1.11), ID1 (P1.10) et ID2 (P0.28), chacun en face d'une broche de masse. Un cavalier posé vaut 0, rien à souder.
Carte vue de dessus, connecteur SMA en haut, les trois paires de J5 sont de gauche à droite ID2, ID1, ID0 (relevé dans
le cuivre). On lit l'identité dans `V` comme v0 à v3.

| Voie | Cavaliers posés (ID2 ID1 ID0) | Adresse I2C |
|---|---|---|
| AV | ID0, ID1 et ID2 (000) | 0x30 |
| DR | ID1 et ID2 (001) | 0x31 |
| AR | ID0 et ID2 (010) | 0x32 |
| GA | ID2 seul (011) | 0x33 |

**Une fois les 4 voies branchées au chef :**
- la ligne `V` montre `fw=2` pour chaque voie ;
- `voiesOk` vaut 15 dans `S`.

**Si une voie manque :**
- **Câble** : vérifier le câble, broche par broche : 1 VSYS, 2 RST, 3 GND, 4 SCL, 5 SDA, 6 SYNC.
- **Identité** : vérifier les ponts (deux voies avec la même identité se gênent).
- **Pull-ups** : vérifier les résistances de 2,2 kΩ sur SDA/SCL du chef.

**Essai radio** : poser un tag allumé à 5 m. Des lignes `R` arrivent ; la voie tournée vers le tag a le niveau le plus fort.
Ensuite, faire l'étalonnage depuis l'appli : `calpos` près du tag posé, `cal <tag>`, tours en voiture, puis `calfin`.

**Voie muette, bus bloqué** (toit 1.9.0, voies 2.3.0 ; `docs/AMELIORATIONS.md`, § 11) :

| Essai | Attendu | Sinon |
|---|---|---|
| Débrancher le câble d'une voie, toit en marche | après 10 s, l'appli affiche « Toit : voie … sans reponse : relance des 4 voies » ; les trois autres s'éteignent une seconde et reviennent (`voiesOk`) | pas de message : chef resté en 1.8.0 |
| Laisser la voie débranchée | deux autres relances à 5 min d'écart, puis « toujours sans reponse apres 3 relances » ; plus rien ensuite | relances sans fin : à signaler |
| Rebrancher la voie | elle revient dans `voiesOk` sans autre relance | |
| Plus de 8 tags allumés près du toit | les lignes `R` continuent, `voiesOk` reste à 15 | `voiesOk` tombe à 0 par moments : voies restées en 2.2.0 (tampon de 64 octets) |

**Mise à jour des voies depuis l'appli** : chaque voie redémarre sur sa nouvelle image, puis la garde dès qu'elle a
échangé avec le chef, en moins d'une minute. Laisser le toit sous tension pendant ce temps. Une voie qui retrouve son
ancienne version après une coupure n'avait pas validé : vérifier son fil SYNC et son bus, puis recommencer.

## Portatif

| Étape | Attendu | Sinon |
|---|---|---|
| Mise sous tension | bip, écran « RX-Frelons 1.9.0 », barre d'état en haut | voir « Écran » ci-dessous |
| Boutons | SW1 change de page, SW4 coupe le son (bip), SW4 tenu 3 s éteint, SW4 rallume | |
| Appli (« RX-Frelons ») | ligne `ver` avec `"fw":"1.9.0"` ; ligne `st` chaque seconde | |
| Batterie | `bat` en %, cohérente | `-1` : jauge MAX17048 absente (I2C P0.04/P0.12, adresse 0x36) |
| GPS | `fix=1` dehors | `gps ext` / `gps int` depuis l'appli : choix de l'antenne (P1.09) |
| Mise à jour par l'appli (1.9.0) | au redémarrage, l'écran affiche « Version … à l'essai, connecter l'appli pour la garder », puis « Version … gardée » quand l'appli s'est reconnectée | éteint avant « gardée », le portatif retrouve l'ancienne version : c'est voulu, refaire la mise à jour |
| Éteint (firmware 1.9.0) | P0.09 à 0 V (côté R19) : préampli coupé. Ampèremètre en série avec l'accu : il ne doit rester que le courant du GPS | P0.09 à 3,3 V : le préampli reste alimenté (12 mA d'après sa fiche) ; courant plus fort : écran ou boussole pas en sommeil |

**Écran** (⚠ contrôleur ST7789V 240 × 320 supposé, module 2" à 8 broches), dans `firmware/rx_v2/app.overlay` :
- écran noir mais rétroéclairage allumé : vérifier CS P0.13, DC P0.22, RST P0.24 ;
- écran tout noir sans lumière : rétroéclairage P1.00 ;
- couleurs inversées (fond blanc) : ajouter `inversion-off;` dans le nœud `tft` ;
- image décalée ou tronquée : régler `x-offset` / `y-offset` ;
- image en miroir ou tournée : régler `mdac` (0x00 → 0x40, 0x80 ou 0xC0).

**Boussole** (⚠ axes de l'IIS2MDC supposés alignés sur la carte, Y vers l'antenne SMA) :
1. Lancer `cmpcal` depuis l'appli, puis tourner le portatif dans tous les sens pendant 20 s. Le message « Boussole étalonnée » s'affiche.
2. Pointer l'antenne vers le nord, avec un téléphone en boussole. La page Piste doit afficher un cap proche de 0.
   - Si l'écart est d'environ 90°, 180° ou 270°, corriger la formule dans `mag_tick()` (`firmware/rx_v2/src/capteurs.c`). Écart de 180° : `atan2f(sx, -sy)`.
   - Si le cap tourne à l'envers, inverser le signe de X.

**Voies RF** :
- câbles selon la révision B : antenne sur J7, module sur J8 ;
- tag posé à 2-3 m, puis `rfcal` depuis l'appli : le message affiche le gain du préampli (+10 à +18 dB attendu) et de l'atténuateur (-15 à -25 dB) ;
- un préampli à 0 dB ou négatif indique que le préampli n'est pas alimenté (R19 depuis P0.09) ou que les câbles sont inversés.

**Gyroscope du toit (facultatif)** : s'il est branché sur le bus des voies, voiture à l'arrêt après un trajet, la ligne `S` doit avoir 1 en 15ᵉ champ. En tournant sur place, le cap doit suivre. Si le cap tourne à l'envers, la centrale est montée tête en bas : inverser le signe dans `imu.c`.

**Écoute des tags** (firmware 1.9.0) : le portatif n'écoute que le 1M, sans interruption. Pour le vérifier : tag au
firmware 6 à quelques mètres, choisi comme tag suivi, mode brut depuis l'appli, compter les lignes reçues en une
minute. Le calcul en attend environ 120 (`outils/ecoute_recepteurs.py`) ; autour de 60 : l'écoute est restée à deux
formats (firmware plus ancien). Compter les lignes, pas les numéros de trame : un cycle du tag sur sept environ n'est
pas entendu et un autre l'est deux fois, ce tag émettant un canal à la fois.

**Tour sur place** : tag à 30-50 m ; SW2 sur la page Piste lance le tour. Tourner lentement (20 à 30 s par tour), puis
regarder la direction donnée. Après un 2e tour à 30-50 m de là, « ajouter le point » donne le nid.

**Points gardés** (firmware 1.9.0) : après ces deux points, éteindre le portatif (SW4 tenu 3 s) puis le rallumer.
- Attendu : le message « 2 points de relevé repris », et « 2 points » sur la page Tour. Dehors sans horloge réglée, le
  message n'arrive qu'avec la position GPS.
- Menu (SW3 tenu 3 s) → « Effacer les points de relevé » : la page Tour affiche « 0 point », et ils ne reviennent pas
  au rallumage suivant.
- Rien n'est repris après 12 heures, ni si un autre tag est suivi au rallumage : c'est voulu.

**Nid en marchant, loin du départ** (firmware 1.9.0) : suivre un tag en marchant plus de 300 m. La ligne « Nid estimé »
de la page Piste doit rester affichée. Tous les 300 m le calcul est refait pendant une minute au plus : l'estimation ne
bouge pas pendant ce temps, l'écran et les boutons doivent rester vifs. Sinon : le noter, avec la distance parcourue.

**Trames manquées** (firmware 1.9.0 ; `docs/AMELIORATIONS.md`, § 13.3) : près de la limite de portée, le portatif
abaisse le niveau d'après la part de trames reçues, en supposant 6 dB de dispersion entre les trames d'un même
endroit. Cette valeur est à mesurer :
- émetteur d'essai fixe, portatif posé à une distance où toutes les trames arrivent (niveau au-dessus de −80 dBm) ;
- mode brut (`brut 1` dans le journal de l'appli), 5 minutes ; garder le journal : les lignes `f` portent le niveau et
  le compteur de chaque trame ;
- recommencer avec un tag porté à la main, en bougeant.

L'écart type des niveaux dit s'il faut garder 6 dB. Refaire la mesure à la limite de portée donne la part de trames
reçues en fonction du niveau.

## Nacelle

| Étape | Attendu | Sinon |
|---|---|---|
| Mise sous tension (ou fin de programmation) | démarrage seul, sans appui ; la LED s'allume à chaque émission : toutes les 0,5 s, puis toutes les 2 s (éclair plus long) après 6 s sans réponse du dos de l'écran | **clignotement rapide continu : le module LoRa ne répond pas** (voir ⚠ ci-dessous) |
| GPS | dans l'appli « Vols » (dos de l'écran connecté), `D,...` avec `fix=1` après 1 à 2 min dehors | GPS alimenté par P1.13 (bas = allumé) ; liaison série TX P0.00, RX P0.01 |
| Mode balise | appui court : LED allumée 0,6 s (balise en marche) ou 0,1 s (arrêt) | |
| Extinction | SW1 tenu 3 s : la LED s'éteint, relâcher ; un appui court rallume | en 1.3.0, redémarrage par le chien de garde (cause lue par `nrfjprog --memrd 0x40000400` = `00000002`) : bouton tenu plus de 5 s, ou extinction seulement émulée quand le J-Link a été branché depuis la dernière coupure d'alimentation ; corrigé en 1.3.1 |
| Mise à jour | SW1 tenu 5 s à l'allumage : « NACELLE-MAJ » visible 10 min | |

⚠ **Module LoRa E22-900M22S** : l'oscillateur du module (TCXO) est supposé alimenté en 1,8 V par sa broche DIO3. Si la nacelle
et le dos de l'écran ne s'entendent pas, ou si la LED clignote vite en continu :
1. Vérifier le câblage SPI : NSS P0.22, SCK P0.24, MOSI P1.00, MISO P1.02, NRST P1.04, BUSY P1.06, DIO1 P0.10, RXEN P0.13.
2. Changer `dio3-tcxo-voltage` dans `firmware/nacelle/app.overlay` et `firmware/sol/app.overlay` : `SX126X_DIO3_TCXO_3V3`, puis `2V2`.

**Portée** : nacelle et dos de l'écran à 2 m, puis éloigner. Le niveau LoRa (champ `rssi_lora` des lignes `D`) doit rester
au-dessus de -110 dBm. Les coupures sont rattrapées : des lignes `d` arrivent après une coupure.

**Accusés à 22 dBm** (1.3.0 ; `docs/AMELIORATIONS.md`, § 13.6) : en s'éloignant, les lignes `D` doivent continuer
d'arriver deux fois par seconde jusque près de la limite ; avant, elles passaient à une toutes les 2 s (mode longue
portée) bien plus tôt. Vérifier aussi que le dos de l'écran ne redémarre pas quand il émet : sa tension d'accu
(ligne `P`) ne doit pas chuter à chaque trame reçue.

## Dos de l'écran (SOL)

| Étape | Attendu | Sinon |
|---|---|---|
| Mise sous tension | l'écran de la voiture s'allume (5 V sur l'USB-C J2) ; LED : battement lent | pas de 5 V : survolteur SX1308, commande P0.09 |
| Appli « Vols » ou écran | connexion à « SOL-Frelons » ; ligne `P` toutes les 5 s (accus %, USB, tension) | |
| Nacelle allumée | LED du dos qui clignote à chaque trame ; lignes `D` dans l'appli | voir ⚠ LoRa de la nacelle |
| Extinction | bouton tenu 3 s : écran et dos s'éteignent ; le bouton ou l'USB rallume. Firmware 1.3.0 : l'extinction finit 2,3 s au plus après le relâchement, le temps d'arrêter la réception LoRa | |

## Émetteur d'essai (cinquième carte voie)

La cinquième carte voie devient un émetteur qui envoie les trames d'un tag au firmware 6, à une puissance connue, sur
une alimentation ordinaire (`firmware/emetteur`, **jamais essayé sur carte**). Il sert à essayer le toit, le portatif
et l'appli sans dépendre des tags, à mesurer la portée, et à essayer les ordres de bout en bout.

> ⚠ **Antenne.** Sur une carte voie, le module est relié au préampli par un petit câble. Le préampli ne marche que dans
> le sens de la réception. **Retirer ce câble de la prise du module et y brancher l'antenne directement** (antenne à
> prise IPEX, ou rallonge IPEX → SMA) avant de mettre l'émetteur sous tension.

1. **Alimentation** : 5 V (chargeur USB, batterie externe) sur le connecteur J3, broche 1 (VSYS) et broche 3 (GND). Un
   câble JST PH 6 points à faire, deux fils. Les autres broches restent libres.
2. **Programmation** au J-Link, comme un tag, avec le même script :

   ```
   python3 firmware/tag/programmer.py emetteur_1.0.0.hex 250      # le code du kit est demandé au clavier
   ```

   Le fichier `emetteur_1.0.0.hex` est joint à chaque compilation (GitHub → Actions → « Firmwares nRF » →
   `tag_chargeur`). Avec le code du kit, l'émetteur n'accepte que les ordres signés, comme un tag du kit ; avec
   `--sans-code`, il les accepte tous. Le numéro 250 est celui de l'émetteur par convention : ne pas le donner à un tag.
3. **Cavaliers de J5**, relus toutes les 2 s (on peut les changer sous tension) :

| Cavaliers posés | Effet |
|---|---|
| aucun | +8 dBm, comme un tag à pile pleine |
| ID0 | 0 dBm : niveaux affichés 8 dB plus bas |
| ID1 | −8 dBm : 16 dB plus bas |
| ID0 et ID1 | −20 dBm : 28 dB plus bas |
| ID2, en plus | scénario « nid » : 3 min dehors, 1 min au nid, en boucle |

   La trame annonce toujours +8 dBm : baisser la puissance revient à éloigner l'émetteur. Avec 28 dB de moins, la
   limite de réception se trouve environ 13 fois plus près qu'à pleine puissance (25 fois en terrain dégagé) : on peut
   la chercher à pied.

| Vérification | Attendu | Sinon |
|---|---|---|
| LED | un éclat deux fois par seconde | clignote très vite : le quartz de la radio ne démarre pas ; éteinte : alimentation, programmation |
| Annonce | le toit ou le portatif voit le tag 250, firmware 6, pile 2,95 V, +8 dBm ; l'appli nRF Connect montre un appareil sans nom, données de fabricant `FFFF 46 52 02 FA…` | rien : antenne branchée sur le module ? |
| Rythme | portatif en mode brut, tag 250 suivi : environ 118 lignes par minute (§ « Portatif », écoute des tags ; le cycle du numéro 250 dure 510 ms) | autour de 60 : portatif d'avant le 1.9.0 |
| Atténuation | cavalier ID0 posé : le niveau affiché baisse d'environ 8 dB dans les 2 s | inchangé : cavalier, ou broche ID0 |
| Ordres | `ordre 250 ping` depuis l'appli, toit ou portatif en 1.9.0 : `ok` en 5 à 30 s ; « Recherche » : la LED passe à quatre éclats par seconde pendant 10 min | `echec` : code du kit différent, ou récepteur d'avant le 1.9.0 |
| Scénario « nid » | cavalier ID2 : « au nid » au bout de 3 min, pendant 1 min ; l'appli compte les sorties et affiche les durées | |

L'ordre « Désactiver » éteint l'émetteur comme un tag : couper puis remettre son alimentation pour le rallumer.
Variante `emetteur_rafale_1.0.0.hex` : le même, avec la rafale de l'essai à bande étroite (`docs/ESSAI_BANDE_ETROITE.md`).

**Essai du canal unique** (`docs/AMELIORATIONS.md`, § 13.5). La variante `emetteur_canal37_1.0.0.hex` émet ses trois
trames par cycle sur le canal 37 au lieu d'une par canal. À comparer avec l'émetteur normal, au même endroit et à la
même puissance :

| Étape | Attendu |
|---|---|
| Toit en mode brut (`brut 1`), émetteur normal | environ 2 lignes `R` par seconde pour le tag 250 |
| Émetteur à canal unique, puis `canal 37` dans le journal de l'appli | message « Toit : ecoute sur le canal 37 seul » ; environ 5 lignes `R` par seconde |
| `canal 0`, ou redémarrage du toit | message « Toit : ecoute sur les trois canaux » ; les lignes `R` n'arrivent plus qu'une seconde sur trois, quand le toit passe sur le canal 37 |
| Portatif, émetteur à canal unique | comme avec l'émetteur normal : environ 118 lignes par minute en mode brut |

À noter pendant l'essai : la qualité des relèvements (champ qualité des lignes `R`), la portée, et si les ordres
passent toujours (`ordre 250 ping`).

## Tags

> ⚠ **Programmer le firmware 6.0.0, pas le 5.0.1.** D'après le calcul (`docs/ETUDE_RADIO_TAG.md`, § 1), le 5.0.1 demande
> à la pile ML414H (600 Ω) plus qu'elle ne peut donner : il redémarrerait en boucle une fois sur pile, et ne se
> chargerait pas sur le chargeur. Le firmware 6.0.0 émet un paquet à la fois et règle sa puissance et son écoute sur
> la tension. **Il n'a jamais tourné sur une carte** : faire les vérifications ci-dessous sur 2 ou 3 tags avant de
> programmer la série, et l'« essai avec la pile reproduite » en premier.

Programmation avec la platine (pointes VDD, GND, SWDIO, SWDCLK) :

```
python3 programmer.py tag_6.0.0.hex 12        # numéro 12 ; le code du kit est demandé au clavier
```

Le script commence par un effacement complet (`nrfjprog --recover`) : une puce neuve est livrée avec l'accès de
programmation verrouillé, et c'est ce qui l'ouvre.

Le fichier `tag_6.0.0.hex` est publié (GitHub → Releases → `tag-v6.0.0`) et joint à chaque compilation (Actions →
« Firmwares nRF » → `tag_chargeur`), avec deux variantes d'essai : `essai_tag_6.0.0.hex`, le même firmware plus la
rafale de l'essai à bande étroite (`docs/ESSAI_BANDE_ETROITE.md`), et `essai_canal37_tag_6.0.0.hex`, toutes les trames
sur le canal 37 (essai du canal unique, § « Émetteur d'essai »).

**Numéros.** Le cycle d'un tag dépend de son numéro modulo 16 (500 à 515 ms) : des tags suivis ensemble doivent avoir
des numéros différents modulo 16, sans quoi leurs trames peuvent se brouiller pendant des dizaines de secondes. Avec
6 tags, les numéros 1 à 6 conviennent ; ne pas donner 1 et 17 à deux tags du même kit.

Brochage V4.2 vérifié sur la table Nordic : capteur de lumière sur P0.00 (bille C7), contact du chargeur sur P0.01 (bille D7).

| Vérification | Attendu | Sinon |
|---|---|---|
| Annonce | le portatif ou le toit voit le tag 12 dans les 2 s, firmware 6 ; sans eux : l'appli nRF Connect montre un appareil sans nom, données de fabricant `FFFF 46 52 02…` | rien : vérifier que la programmation a abouti ; quartz 32 MHz ; pile sous 2,3 V (le tag attend alors 2 s avant de démarrer) |
| Pile | 2,5 à 3,0 V (au-dessus de 2,8 V, la valeur affichée est 2,95 V). Sur une alimentation réglable, de 2,0 à 2,8 V : la valeur affichée suit le voltmètre à 0,1 V près | 0 : le comparateur de tension (POFCON) ne répond pas comme prévu ; valeur trop haute : le firmware lit le comparateur trop tôt (30 µs, `vdd_sous`) |
| Nid | tag caché dans la main : « au nid » au bout de 4 s, « en chasse » 4 s après l'avoir découvert (c'est aussi le test de la Recette des cartes) | toujours « nid » ou jamais : capteur LS1 mal soudé ou à l'envers (collecteur = pastille du haut, côté VDD) |
| Chargeur | tag posé : drapeau « chargeur » (ligne `chg` du portatif) dans les 10 s ; le tag passe au ralenti (une trame toutes les 5 s, 0 dBm) | contact du tag ou pointe P3 du chargeur |
| Ordres | `ordre 12 ping` depuis l'appli, avec un toit ou un portatif en 1.9.0 : réponse `ok` en 5 à 30 s | `echec` : le code du kit diffère entre l'appli et le tag (reprogrammer le tag) ; récepteur d'avant le 1.9.0 ; ou tension trop basse pour l'écoute (voir « Essai avec la pile reproduite ») |
| Puissance | pile pleine : le tag annonce +8 dBm | +4 ou 0 dBm sur une pile pleine : la tension chute trop pendant l'émission, condensateurs plus petits que prévu |

**Départ prudent.** Quand l'alimentation vient d'être branchée (ou après une coupure), le tag repart au plus bas : 0 dBm
et pas d'écoute des ordres la première minute, +4 dBm ensuite, +8 dBm au bout de deux minutes, et l'écoute retrouve sa
pleine fenêtre en cinq minutes environ. C'est voulu : après une coupure de tension, il ne recommence pas ce qui l'a
causée. Si la pile est vide (sous 2,0 V au repos), il s'éteint aussitôt : le poser sur le chargeur le rallume. Après
une programmation au J-Link ou un réveil par le chargeur, il démarre normalement. Pour les vérifications ci-dessus,
attendre donc trois minutes si l'alimentation vient d'être branchée.

**En quittant la platine.** Un tag à pile qu'on retire de la platine juste après sa programmation peut redémarrer à ce
moment : la puce est parfois restée en « mode débogage » (2 à 3 mA), que la pile ne peut pas fournir. Il repart alors
en départ prudent, et le mode débogage est quitté. C'est normal ; attendre trois minutes là aussi.

### Consommation du tag

À faire sur 2 ou 3 tags, avant d'en programmer des dizaines :
1. Tag **sans pile** (ou avant la soudure de la pile), alimenté par l'alimentation de labo à 3,0 V sur les pastilles VDD et GND,
   multimètre en série sur le calibre µA (ou mA).
2. Lire la valeur moyenne pendant 30 s dans chaque cas :

| Situation | Ordre de grandeur attendu (calcul de `appli/scripts/calc_tag_radio.ts`, à confirmer) | Remarque |
|---|---|---|
| Jour, firmware 6.0.0 | 85 µA à +8 dBm, 68 µA à +4 dBm, 54 µA à 0 dBm | dont 9 µA pour l'écoute des ordres et 3 µA pour le calibrage de l'horloge ; 109 µA avec la rafale de la variante d'essai |
| Nuit (tag dans le noir depuis 1 h) | environ 9 µA | une trame toutes les 15 s, une écoute toutes les 4 s |
| Pénombre (capteur à moitié couvert), même rythme que de jour | comme de jour | nettement plus : l'entrée du capteur de lumière consomme entre ses deux seuils (`docs/AMELIORATIONS.md`, § 10.1) |
| Mode recherche | environ 150 µA | 10 minutes au plus |
| Contact du chargeur relié au 3,0 V (ralenti) | environ 15 µA | sur le chargeur, la pile se stabilise alors vers 2,97 V |
| Pour mémoire, firmware 5.0.1 | 330 µA de jour, 230 µA de nuit | les « 10 à 30 µA » écrits ici auparavant étaient faux |

3. Noter les valeurs ici : `_____ µA jour`, `_____ µA nuit`. Avec une ML414H (1 mAh sur la fiche, pour 5 µA), 85 µA de
   moyenne donnent au mieux 12 h.
4. **Essai avec la pile reproduite** : même montage, avec une **résistance de 560 à 620 Ω en série** dans le fil du
   3,0 V (c'est la résistance interne de la pile). À regarder pendant dix minutes :
   - le compteur de trames, sur le portatif ou l'appli : il ne doit jamais repartir du début (un retour = la puce a
     redémarré) ;
   - la puissance annoncée : +8 dBm attendu, deux minutes après le branchement (départ prudent). Si elle n'y monte
     pas, ou redescend, les condensateurs sont plus petits que prévu ;
   - un ordre « ping » : s'il ne passe jamais alors que les trames arrivent, la tension ne tient pas la fenêtre
     d'écoute (`docs/ETUDE_RADIO_TAG.md`, § 1.4, tableau des capacités) ;
   - à l'oscilloscope, VDD pendant une trame : 2,7 à 2,8 V attendus avec des condensateurs à leur valeur, 2,5 V s'ils
     en ont perdu la moitié. Le creux donne la capacité réelle (creux = charge / capacité, 12 µC par trame à +8 dBm) ;
   - à l'oscilloscope encore, toutes les 4 s, 83 ms après une trame : un creux plus long, d'une quinzaine de
     millisecondes. C'est le calibrage de l'horloge. Attendu : 0,16 V avec des condensateurs à leur valeur. Ni sa durée
     ni son courant ne sont dans la fiche de la puce (17 ms et 0,6 mA supposés) : les noter.

   Un multimètre sur le calibre µA ajoute déjà 100 Ω à 1 kΩ : avec lui, le tag peut baisser sa puissance dès l'essai 1.

## Chargeur

Carte rev2 : faire d'abord la réparation des places 5-6 (`materiel/BROCHAGE.md`).

```
minichlink -w chargeur_1.0.0.bin flash -b
```

| Étape | Attendu | Sinon |
|---|---|---|
| Mise sous tension | les 6 LED s'allument 0,5 s, puis l'écran affiche « Chargeur Frelons » et 6 lignes « vide » | ⚠ LED éteintes au démarrage et allumées ensuite : LED actives à l'état bas, inverser `GPIO_ACTIVE_HIGH` dans `frelons_chargeur.dts` |
| Écran | 8 lignes de texte | ⚠ écran noir : adresse 0x3D au lieu de 0x3C, ou contrôleur SH1106 (décalage de 2 colonnes) |
| Tag posé | « en charge » et sa tension, LED qui clignote lentement | « défaut » : tag à l'envers ou pile à plat |
| Places 5 et 6 | indépendantes | « 5-6 reliees » : la réparation de la rev2 n'est pas faite ou pas bonne |

## Platine de programmation

USB : câble USB-A → USB-C uniquement. Avant le premier usage (rev2), vérifier au multimètre la continuité entre les broches 3, 5 et 9 du connecteur Cortex et la
masse. Si elle manque, mettre une goutte de soudure entre chaque pastille et sa via (`materiel/BROCHAGE.md`).
