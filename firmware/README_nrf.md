# Firmwares nRF52840 (carte E73)

| Dossier | Appareil | Version | Paquet (appli) | Nom Bluetooth |
|---|---|---|---|---|
| `chef/` | toit, carte principale | 1.9.0 (non publiée ; 1.8.0 publiée) | `chef` → toit | TOIT-Frelons |
| `voie/` | toit, 4 voies directives | 2.3.0 (non publiée ; 2.2.0 publiée) | `voie` | VOIE-AV/DR/AR/GA-MAJ (mise à jour) |
| `rx_v2/` | récepteur portatif (le nom du dossier est celui que l'appli attend dans le paquet) | 1.9.0 (non publiée ; 1.8.0 publiée) | `rx_v2` → portatif | RX-Frelons |
| `nacelle/` | nacelle du drone | 1.3.0 (non publiée ; 1.2.0 publiée) | `nacelle` | NACELLE-MAJ (bouton tenu 5 s à l'allumage) |
| `sol/` | dos de l'écran (station au sol) | 1.3.0 (non publiée ; 1.2.0 publiée) | `sol` | SOL-Frelons, SOL-MAJ (commande `maj`) |
| `tag/` | tag V4.2 (nRF52820) | 5.0.1 (à corriger avant la série, voir « Tags ») | J-Link seulement | aucun (annonce sans nom) |
| `chargeur/` | chargeur 6 places (CH32V003) | 1.0.0 | WCH-LinkE seulement | — |

Code commun : `commun/` (trames des tags, ordres, SHA-256/HMAC, liaison Bluetooth sécurisée `lien.c`). Carte : `boards/frelons/frelons_e73`.
Protocoles : `docs/protocoles/radio_et_bus.md` et `appli/src/proto/toit.ts` (référence).

## Versions non publiées : ce qu'elles changent

Toit 1.9.0 (chef) et 2.3.0 (voies), portatif 1.9.0, nacelle et dos de l'écran 1.3.0. Compilées, essayées sur ordinateur
pour leur logique (`firmware/essais`), jamais sur les cartes. Détail et raisons : `docs/AMELIORATIONS.md`, § 9.

- **Écoute des tags en 1M seul**, sans interruption, sur le toit, le portatif et la nacelle. Les versions publiées
  écoutaient deux formats (1M et PHY codée) : elles perdaient un tag sans PHY codée, comme le tag d'essai, jusqu'à 60 s
  de suite. Le canal d'annonce est imposé et change chaque seconde ; sur le toit, l'omni et les 4 voies en changent à
  la même impulsion de synchro.
  - Réglage : commande `ecoute 1m` (par défaut) ou `ecoute auto` (écoute à deux formats d'avant, pour des tags à PHY
    codée) sur le toit et le portatif ; sur le portatif, aussi par le menu. L'appli n'a pas encore de bouton pour lui.
  - Le chef et les voies se mettent à jour ensemble. Avec une voie restée en 2.2.0, le toit marche mais cette voie
    écoute encore deux formats ; le chef le dit à l'appli (« voie … à mettre à jour »).
- **Liaison Bluetooth** (toit, portatif, dos de l'écran) : avec deux appareils connectés, un paquet n'est plus renvoyé à
  celui qui l'avait déjà reçu. Avant, des morceaux de lignes pouvaient arriver en double pendant un envoi en rafale.
- **Extinction du portatif** : préampli coupé, réglages en attente écrits, écran et boussole mis en sommeil. L'extinction
  demandée par l'appli est exécutée par la boucle principale.
- **Extinction du dos de l'écran** : la réception LoRa est arrêtée d'abord, le module reste en sommeil.
- **Chef** : le protocole d'une voie est relu dès qu'elle réapparaît (avant : jusqu'à 10 s sur les trois canaux) ; la
  taille des réglages gardés est vérifiée à la compilation, comme sur le portatif.

## Compilation (nRF Connect SDK v3.1.0)

```
export FRELONS_CLE_MCUBOOT=/chemin/hors/depot/frelons_mcuboot_p256.pem
west build -b frelons_e73/nrf52840 -d build_chef firmware/chef --sysbuild -- -DBOARD_ROOT=$PWD/firmware
```

La clé MCUboot n'est jamais versionnée : en CI elle vient du secret `MCUBOOT_KEY_PEM`.

## Première programmation (une fois par carte, J-Link)

```
nrfjprog --recover            # efface tout (les anciennes images signées avec l'ancienne clé ne démarreraient plus)
nrfjprog --program chef_1.5.0_complet_jlink.hex --verify --reset
```

Ensuite, les mises à jour passent par l'appli en Bluetooth (`*_maj.zip`). Pour les voies : programmer chaque voie
au J-Link avec `voie_2.0.0_complet_jlink.hex` (l'identité AV/DR/AR/GA vient des cavaliers posés sur J5, bits ID0 à ID2).

## Portatif : boutons et pages

| Bouton | Appui court | Appui long (3 s) |
|---|---|---|
| SW1 | page suivante (Piste → Tour → Nav → Carte) | mode poche (écran éteint, vibreur) |
| SW2 | action de la page : tour sur place / ajouter le point / retour voiture / effacer la mini-carte (2 appuis) | voiture garée ici (envoyée à l'appli) |
| SW3 | tag suivant (parmi ceux entendus depuis 60 s) | menu : ordres au tag suivi (recherche, fin, répond-il ?), retour à la voiture, voiture ici, poche, étalonnages, antenne, écoute |
| SW4 | son marche / arrêt | extinction (SW4 rallume) |

À vérifier à la première mise sous tension :
- **Boussole** : axes de l'IIS2MDC supposés alignés sur la carte (Y vers l'antenne SMA). Si la direction est fausse de 90° ou 180°, corriger `mag_tick()` dans `rx_v2/src/capteurs.c`. Étalonner ensuite depuis l'appli (Étalonnages → boussole).
- **Écran** : contrôleur ST7789V 240 × 320 supposé (module 2" à 8 broches). Couleurs inversées ou image décalée : régler `mdac` / `inversion-off` / `x-offset` dans `rx_v2/app.overlay`.
- **GPS** : pas de commande d'alimentation sur la carte ; il reste alimenté quand le portatif est éteint (couper l'accu pour un long stockage).
- **Consommation à l'arrêt (1.9.0)** : le firmware coupe le préampli et endort l'écran et la boussole avant de s'éteindre.
  À mesurer à l'ampèremètre sur l'accu, portatif éteint : il ne doit rester que le GPS.
- **Voies RF** : `rfcal` depuis l'appli, tag posé à 2-3 m, pour mesurer le gain réel du préampli et de l'atténuateur.
- **Antenne (1.9.0, non publié)** : menu → « Antenne : directive / parabole », ou commande `ant parabole`. Le tour sur
  place ajuste alors un lobe de 12° au lieu de 60° et dure jusqu'à 150 s. Depuis la 1.9.0, un tag entendu dans une
  partie du tour seulement (limite de portée) donne quand même une direction. Montage : `docs/PARABOLE_PORTATIF.md`.
- **Écoute (1.9.0, non publié)** : menu → « Ecoute : 1M seul / auto », ou commande `ecoute 1m` / `ecoute auto`. Laisser
  « 1M seul » avec les tags d'essai. Pour comparer les deux écoutes : mode brut depuis l'appli, tag à rythme connu, et
  compter les numéros de trame reçus dans chaque réglage.

Le portatif fait aussi les choses suivantes :
- **Mesure du niveau :** il garde la meilleure des 3 réceptions de chaque trame, puis filtre le niveau (Kalman) en écartant les valeurs aberrantes (± 15 dB).
- **Nid en marchant :** le calcul tient compte de la direction de l'antenne donnée par la boussole. Les mesures prises boussole perturbée sont écartées.
- **Voiture notée toute seule :** quand le toit est entendu tout près (au-dessus de −55 dBm pendant 5 s), portatif à l'arrêt.
- **Mini-carte :** les 160 derniers points, un tous les 4 m, avec une échelle automatique.

## Nacelle et dos de l'écran

Liaison LoRa : `docs/protocoles/radio_et_bus.md`, section 5.

- **Nacelle** : SW1 sert d'interrupteur.
  - Un appui l'allume. Un appui long de 3 s l'éteint et coupe le GPS.
  - Un appui court bascule le mode balise, pour une nacelle posée à l'appât. Le voyant s'allume 0,6 s quand le mode passe en marche, 0,1 s quand il s'arrête.
  - Bouton tenu 5 s à l'allumage : mode mise à jour (NACELLE-MAJ) pendant 10 min.
  - Le voyant s'allume pendant chaque émission. S'il clignote vite en continu, le module LoRa ne répond pas.
- **Dos de l'écran** : il alimente l'écran dès l'allumage. Un appui long de 3 s l'éteint ; le bouton ou l'USB le rallume.
  L'extinction attend la fin de la réception LoRa en cours (2,3 s au plus) pour laisser le module en sommeil (1.3.0).
  - Le voyant brille brièvement à chaque trame reçue et bat lentement le reste du temps.
  - Les trames du drone sont lisibles sans code du kit, comme l'appli les lit. La commande `maj` (SOL-MAJ, 10 min) suit le code du kit.
- À vérifier à la première mise sous tension : la tension du TCXO de l'E22 (1,8 V supposée, `dio3-tcxo-voltage`). Si le module ne répond pas, essayer 2,2 V ou 3,3 V.

## Tags

> ⚠ **Firmware 5.0.1 : ne pas programmer la série avant correction.** L'étude `docs/ETUDE_RADIO_TAG.md` (§ 1) montre par le
> calcul que les fenêtres d'écoute des ordres (30 et 60 ms) et la trame en PHY codée dépassent ce que la pile ML414H
> (600 Ω) et ses condensateurs peuvent fournir : le tag redémarrerait en boucle une fois sur pile.

**Tag d'essai (`firmware/tag_essai`, 0.1.0, jamais essayé sur carte).** Pour les premiers essais sur pile et pour
l'écoute à bande étroite (`docs/ESSAI_BANDE_ETROITE.md`). La radio est pilotée directement, sans pile Bluetooth :
- un seul paquet par émission, 83 ms entre deux émissions ; mêmes trames que le firmware 5, numéro de firmware 6 ;
- une rafale de porteuse pure de 0,25 ms par cycle, sur 2476 MHz + (numéro du tag modulo 3) ;
- puissance réglée sur le creux de tension mesuré pendant l'émission ; attente de la tension au démarrage ;
- aucune écoute : ni ordres, ni extinction par radio. Sous 2,0 V le tag s'éteint, le chargeur le rallume.

> ⚠ **Récepteurs et tag d'essai.** Les versions publiées (toit 1.8.0, portatif 1.8.0, nacelle 1.2.0) écoutent le 1M et
> la PHY codée, que ce tag n'émet pas. Sans tag entendu depuis 10 s, elles n'écoutent plus que la PHY codée pendant
> 60 s : le tag d'essai est alors inaudible. Avec ce tag, mettre les versions non publiées (toit 1.9.0 et voies 2.3.0,
> portatif 1.9.0, nacelle 1.3.0), qui écoutent le 1M seul : `docs/AMELIORATIONS.md`, § 9.2.

Le fichier `essai_tag_0.1.0.hex` est joint à chaque compilation (Actions → « Firmwares nRF » → `tag_chargeur`). Il n'est
jamais publié avec une étiquette `tag-v*`. Programmation : `python3 programmer.py essai_tag_0.1.0.hex 12 --sans-code`.

On programme chaque tag au J-Link par les pastilles SWDIO / SWDCLK / GND / VDD (platine de programmation) :

```
python3 firmware/tag/programmer.py tag_5.0.1.hex 12      # numéro 12 ; le script demande le code du kit
```

- **Numéro et clé :** le numéro et la clé du kit vont dans l'UICR du tag. La clé se calcule depuis le code tapé au moment de la programmation et n'est écrite nulle part ailleurs.
- **Ordres :** sans clé, le tag accepte les ordres non signés.
- **Pile :** il n'y a pas de convertisseur analogique sur le nRF52820. La tension est lue par seuils de 0,1 V jusqu'à 2,8 V ; au-dessus, elle s'affiche « ≥ 2,9 V ».
- **Au nid :** le bit « dans le noir » passe à 1 après 4 s d'obscurité (l'appli compte elle-même les sorties).
- **Ordre « off » :** le tag s'éteint ; le poser sur le chargeur le rallume.
- **Économies (firmware 3) :**
  - puissance selon la pile ;
  - pause la nuit (une annonce toutes les 15 s après 1 h dans le noir) ;
  - fin de vie (annonces 3 puis 10 fois plus espacées sous 2,4 V puis 2,1 V) ;
  - trame longue portée une fois sur dix.
- **À vérifier au premier tag :** les billes D7 et C7 sont supposées être P0.00 (capteur de lumière) et P0.01 (chargeur). Le tag doit afficher « nid » dans le noir et « sur chargeur » une fois posé.

## Chargeur

Programmation par la sonde WCH-LinkE sur J3 (SWIO = PD1), par exemple `minichlink -w chargeur_1.0.0.bin flash -b`, ou avec WCH-LinkUtility.

- **Compilation :** il faut le module `hal_wch` et le compilateur RISC-V du Zephyr SDK (voir la CI).
- **LED :**
  - éteinte : place vide ;
  - clignotement lent : charge ;
  - allumée : pleine, pendant 30 min ;
  - clignotement rapide : défaut (moins de 1,5 V), ou pile usée (« U usee ? » : pleine en moins de 10 min en partant de moins de 2,5 V, ou pas pleine après 4 h) ;
  - double éclat : pile encore en charge après 8 h (« ! retirer », RETIRER PILE n en bas de l'écran).
- **Écran OLED :** tension et état de chaque place.
- **Places 5 et 6 :** au démarrage, quand elles sont vides, le chargeur vérifie qu'elles ne sont pas reliées (défaut des cartes rev2). Si elles le sont, l'écran affiche « 5-6 reliees » et les deux places sont ignorées.
- **Limite :** une place vide et une pile pleine donnent la même tension (celle du 3,0 V). Le chargeur ne voit donc pas qu'on retire un tag plein.
- **À vérifier :** les LED sont supposées allumées à l'état haut et l'écran supposé être un SSD1306 128 × 64 à l'adresse 0x3C.

## Toit : fonctions ajoutées

- **Position au bon instant :**
  - chaque relevé reçoit la position de la voiture à l'instant de la mesure ;
  - cette position est interpolée entre deux points GPS (2 par seconde, retard NMEA de 150 ms compté) ;
  - au-delà du dernier point, elle est prolongée avec la vitesse et la route.
- **Diagramme réel des antennes :**
  - pendant l'étalonnage, le chef mesure le niveau de chaque voie par secteur de 10° ;
  - il garde ce diagramme seulement s'il fait mieux que le modèle sur 1 trame sur 5, qui n'a pas servi à le construire ;
  - la ligne `K` porte en 10ᵉ champ l'erreur avec le diagramme (−1 = modèle gardé) ; la commande `pat 0` revient au modèle.
- **Reflets :** si l'écart entre la meilleure voie et l'omni s'effondre de plus de 6 dB par rapport à l'habitude, la qualité du relèvement est divisée par 2.
- **Cap à l'arrêt (facultatif) :**
  - gyroscope MPU-6050/6500 (0x68/0x69) ou LSM6DS3/DSO (0x6A/0x6B) sur le bus des voies, posé à plat, axe Z vers le haut ;
  - le cap repart de la dernière route GPS, puis suit la rotation mesurée ; le biais est appris à l'arrêt ;
  - la marche arrière est détectée ;
  - le 15ᵉ champ de `S` vaut 0 pour le cap GPS, 1 pour le gyroscope, 2 pour la marche arrière ;
  - sans centrale, rien ne change.
