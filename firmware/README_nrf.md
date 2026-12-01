# Firmwares nRF52840 (carte E73)

| Dossier | Appareil | Version | Paquet (appli) | Nom Bluetooth |
|---|---|---|---|---|
| `chef/` | toit, carte principale | 1.5.0 | `chef` → toit | TOIT-Frelons |
| `voie/` | toit, 4 voies directives | 2.0.0 | `voie` | VOIE-AV/DR/AR/GA-MAJ (mise à jour) |
| `rx_v2/` | récepteur portatif (le nom du dossier est celui que l'appli attend dans le paquet) | 1.5.0 | `rx_v2` → portatif | RX-Frelons |
| `nacelle/` | nacelle du drone | 1.0.0 | `nacelle` | NACELLE-MAJ (bouton tenu 5 s à l'allumage) |
| `sol/` | dos de l'écran (station au sol) | 1.0.0 | `sol` | SOL-Frelons, SOL-MAJ (commande `maj`) |
| `tag/` | tag V4.1 (nRF52820) | 2.0.0 | J-Link seulement | aucun (annonce sans nom) |
| `chargeur/` | chargeur 6 places (CH32V003) | 1.0.0 | WCH-LinkE seulement | — |

Code commun : `commun/` (trames des tags, ordres, SHA-256/HMAC, liaison Bluetooth sécurisée `lien.c`). Carte : `boards/frelons/frelons_e73`.
Protocoles : `docs/protocoles/radio_et_bus.md` et `appli/src/proto/toit.ts` (référence).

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
au J-Link avec `voie_2.0.0_complet_jlink.hex` (l'identité AV/DR/AR/GA vient des ponts de soudure ID0–ID2).

## Portatif : boutons et pages

| Bouton | Appui court | Appui long (3 s) |
|---|---|---|
| SW1 | page suivante (Piste → Tour → Nav → Carte) | mode poche (écran éteint, vibreur) |
| SW2 | action de la page : tour sur place / ajouter le point / retour voiture / échelle de la carte | voiture garée ici (envoyée à l'appli) |
| SW3 | tag suivant (parmi ceux entendus depuis 60 s) | |
| SW4 | son marche / arrêt | extinction (SW4 rallume) |

À vérifier à la première mise sous tension :
- **Boussole** : axes de l'IIS2MDC supposés alignés sur la carte (Y vers l'antenne SMA). Si la direction est fausse de 90° ou 180°, corriger `mag_tick()` dans `rx_v2/src/capteurs.c`. Étalonner ensuite depuis l'appli (Étalonnages → boussole).
- **Écran** : contrôleur ST7789V 240 × 320 supposé (module 2" à 8 broches). Couleurs inversées ou image décalée : régler `mdac` / `inversion-off` / `x-offset` dans `rx_v2/app.overlay`.
- **GPS** : pas de commande d'alimentation sur la carte ; il reste alimenté quand le portatif est éteint (couper l'accu pour un long stockage).
- **Voies RF** : `rfcal` depuis l'appli, tag posé à 2-3 m, pour mesurer le gain réel du préampli et de l'atténuateur.

## Nacelle et dos de l'écran

Liaison LoRa : `docs/protocoles/radio_et_bus.md`, section 5.

- **Nacelle** : SW1 sert d'interrupteur.
  - Un appui l'allume. Un appui long de 3 s l'éteint et coupe le GPS.
  - Un appui court bascule le mode balise, pour une nacelle posée à l'appât. Le voyant s'allume 0,6 s quand le mode passe en marche, 0,1 s quand il s'arrête.
  - Bouton tenu 5 s à l'allumage : mode mise à jour (NACELLE-MAJ) pendant 10 min.
  - Le voyant s'allume pendant chaque émission. S'il clignote vite en continu, le module LoRa ne répond pas.
- **Dos de l'écran** : il alimente l'écran dès l'allumage. Un appui long de 3 s l'éteint ; le bouton ou l'USB le rallume.
  - Le voyant brille brièvement à chaque trame reçue et bat lentement le reste du temps.
  - Les trames du drone sont lisibles sans code du kit, comme l'appli les lit. La commande `maj` (SOL-MAJ, 10 min) suit le code du kit.
- À vérifier à la première mise sous tension : la tension du TCXO de l'E22 (1,8 V supposée, `dio3-tcxo-voltage`). Si le module ne répond pas, essayer 2,2 V ou 3,3 V.

## Tags

On programme chaque tag au J-Link par les pastilles SWDIO / SWDCLK / GND / VDD (platine de programmation) :

```
python3 firmware/tag/programmer.py tag_2.0.0.hex 12      # numéro 12 ; le script demande le code du kit
```

- **Numéro et clé :** le numéro et la clé du kit vont dans l'UICR du tag. La clé se calcule depuis le code tapé au moment de la programmation et n'est écrite nulle part ailleurs.
- **Ordres :** sans clé, le tag accepte les ordres non signés.
- **Pile :** il n'y a pas de convertisseur analogique sur le nRF52820. La tension est lue par seuils de 0,1 V jusqu'à 2,8 V ; au-dessus, elle s'affiche « ≥ 2,9 V ».
- **Au nid :** le bit « dans le noir » passe à 1 après 4 s d'obscurité (l'appli compte elle-même les sorties).
- **Ordre « off » :** le tag s'éteint ; le poser sur le chargeur le rallume.
- **À vérifier au premier tag :** les billes D7 et C7 sont supposées être P0.00 (capteur de lumière) et P0.01 (chargeur). Le tag doit afficher « nid » dans le noir et « sur chargeur » une fois posé.

## Chargeur

Programmation par la sonde WCH-LinkE sur J3 (SWIO = PD1), par exemple `minichlink -w chargeur_1.0.0.bin flash -b`, ou avec WCH-LinkUtility.

- **Compilation :** il faut le module `hal_wch` et le compilateur RISC-V du Zephyr SDK (voir la CI).
- **LED :**
  - éteinte : place vide ;
  - clignotement lent : charge ;
  - allumée : pleine, pendant 30 min ;
  - clignotement rapide : défaut (moins de 1,5 V).
- **Écran OLED :** tension et état de chaque place.
- **Places 5 et 6 :** au démarrage, quand elles sont vides, le chargeur vérifie qu'elles ne sont pas reliées (défaut des cartes rev2). Si elles le sont, l'écran affiche « 5-6 reliees » et les deux places sont ignorées.
- **Limite :** une place vide et une pile pleine donnent la même tension (celle du 3,0 V). Le chargeur ne voit donc pas qu'on retire un tag plein.
- **À vérifier :** les LED sont supposées allumées à l'état haut et l'écran supposé être un SSD1306 128 × 64 à l'adresse 0x3C.
