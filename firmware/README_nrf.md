# Firmwares nRF52840 (carte E73)

| Dossier | Appareil | Version | Paquet (appli) | Nom Bluetooth |
|---|---|---|---|---|
| `chef/` | toit, carte principale | 1.9.0 | `chef` → toit | TOIT-Frelons |
| `voie/` | toit, 4 voies directives | 2.3.0 | `voie` | VOIE-AV/DR/AR/GA-MAJ (mise à jour) |
| `rx_v2/` | récepteur portatif (le nom du dossier est celui que l'appli attend dans le paquet) | 1.9.0 | `rx_v2` → portatif | RX-Frelons |
| `nacelle/` | nacelle du drone | 1.3.0 | `nacelle` | NACELLE-MAJ (bouton tenu 5 s à l'allumage) |
| `sol/` | dos de l'écran (station au sol) | 1.3.0 | `sol` | SOL-Frelons, SOL-MAJ (commande `maj`) |
| `tag/` | tag V4.2 (nRF52820) | 6.0.0 | J-Link seulement | aucun (annonce sans nom) |
| `emetteur/` | émetteur d'essai, sur une carte voie | 1.0.0 | J-Link seulement | aucun (trames d'un tag, numéro 250) |
| `chargeur/` | chargeur 6 places (CH32V003) | 1.0.0 | WCH-LinkE seulement | — |

Versions du dépôt au 9 décembre 2026 ; celles qui sont publiées sont dans les versions GitHub (`docs/PUBLICATION.md`).
Toit 1.9.0, voies 2.3.0, portatif 1.9.0, nacelle 1.3.0, dos de l'écran 1.3.0 et tag 6.0.0 sont publiés depuis le
9 décembre. L'émetteur d'essai et le chargeur n'ont pas d'étiquette de publication : leurs fichiers sont joints à
chaque compilation (Actions → « Firmwares nRF » → `tag_chargeur`).

Code commun : `commun/` (trames des tags, ordres, SHA-256/HMAC, liaison Bluetooth sécurisée `lien.c`). Carte : `boards/frelons/frelons_e73`.
Protocoles : `docs/protocoles/radio_et_bus.md` et `appli/src/proto/toit.ts` (référence).

## Ce que changent ces versions

Toit 1.9.0 (chef) et 2.3.0 (voies), portatif 1.9.0, nacelle et dos de l'écran 1.3.0, tag 6.0.0, par rapport aux
versions d'avant (toit 1.8.0, voies 2.2.0, portatif 1.8.0, nacelle et dos de l'écran 1.2.0). Compilées, essayées sur
ordinateur pour leur logique (`firmware/essais`), jamais sur les cartes. Raisons : `docs/ETUDE_RADIO_TAG.md` pour le
tag, `docs/AMELIORATIONS.md`, § 9 à 13, pour le reste.

- **Tag 6.0.0** : radio pilotée directement, un paquet à la fois, plus de PHY codée (section « Tags »).
- **Écoute des tags en 1M seul**, sans interruption, sur le toit, le portatif et la nacelle (`ECOUTE_CODEE` à 0 dans
  `commun/include/ecoute.h`, choix fait à la compilation). Les versions d'avant écoutent deux formats : sans tag
  entendu depuis 10 s, elles n'écoutent plus que la PHY codée pendant 60 s.
- **Ordres aux tags** (toit, portatif) : diffusés aussi sur 4 jeux d'annonce à 20 ms, pour la fenêtre d'écoute courte
  du tag 6.0.0.
- **Toit : canal changé à l'impulsion de synchro.** L'omni et les 4 voies passent au canal suivant au même instant
  (protocole 5 du bus des voies), au lieu de le faire chacune à son tour dans les 200 ms.
  - Le chef et les voies se mettent à jour ensemble. Avec une voie restée en 2.2.0, le toit marche mais cette voie
    écoute encore deux formats ; le chef le dit à l'appli (« voie … à mettre à jour »).
- **Liaison Bluetooth** (toit, portatif, dos de l'écran) : avec deux appareils connectés, un paquet n'est plus renvoyé à
  celui qui l'avait déjà reçu. Avant, des morceaux de lignes pouvaient arriver en double pendant un envoi en rafale.
- **Extinction du portatif** : préampli coupé, diffusions arrêtées, réglages en attente écrits, écran et boussole mis en
  sommeil. L'extinction demandée par l'appli est exécutée par la boucle principale.
- **Extinction du dos de l'écran** : la réception LoRa est arrêtée d'abord, le module reste en sommeil.
- **Chef** : le protocole d'une voie est relu dès qu'elle réapparaît (avant : jusqu'à 10 s sur les trois canaux) ; les
  rapports longue portée des voies ne sont plus lus ; la taille des réglages gardés est vérifiée à la compilation,
  comme sur le portatif.
- **Toit : voie muette, bus bloqué** (`docs/AMELIORATIONS.md`, § 11). Une voie muette depuis 10 s, ou un bus des
  voies bloqué, fait relancer les 4 voies par le chef, 3 fois au plus ; l'appli et l'écran reçoivent un message
  « Toit : … ». Le rapport d'une voie qui n'a pas vu l'impulsion de synchro ne compte plus deux fois.
- **Voies : tampon du bus agrandi.** Avec le tampon par défaut des versions d'avant (64 octets), un rapport de 9 tags
  ou plus bloquait le bus des voies.
- **Voies : image gardée après un échange avec le chef.** Une nouvelle image qui ne sait plus lui parler n'est pas
  validée, et l'ancienne revient. Après une mise à jour des voies, laisser le toit sous tension une minute.
- **Portatif : points de relèvement gardés** (`docs/AMELIORATIONS.md`, § 12). Ils survivent à une extinction, un
  changement d'accu ou un redémarrage, pour le même tag et pendant 12 heures. Le menu a une entrée pour les effacer.
  Les points d'un autre tag ne se mélangent plus à ceux du tag suivi.
- **Portatif : nid en marchant loin du départ.** La grille de calcul suit le marcheur au lieu de rester autour de la
  première mesure : un nid à plus de 600 m du départ est maintenant trouvé.
- **Portatif : trames manquées** (`docs/AMELIORATIONS.md`, § 13.3). Près de la limite de portée, seules les trames les
  plus fortes arrivent et le nid estimé était tiré vers le marcheur. Le portatif compte les trames manquées par leur
  compteur et abaisse le niveau en conséquence.
- **Chef et portatif : image gardée après une connexion autorisée** (§ 13.2). Une nouvelle image démarre à l'essai ;
  elle n'est gardée qu'une fois l'appli (ou l'écran, pour le toit) reconnectée. Avant cela, un redémarrage ou une
  extinction remet l'ancienne. Le portatif l'affiche.
- **Toit : étalonnage** (§ 13.4). La direction vraie du tag est calculée pour l'instant de la mesure ; `calfin`
  calcule sur une copie des réglages, sans toucher à ceux qui servent aux relèvements en cours.
- **Toit : commande `canal 37`** (38, 39, `canal 0`), pour l'essai du canal unique (section « Tags »). Elle tient
  l'omni et les 4 voies sur un canal jusqu'au redémarrage.
- **Tag : un cycle par numéro** (§ 13.5). 500 ms plus 0,98 ms par unité du numéro modulo 16 : deux tags ne restent
  plus ensemble pendant des secondes.
- **Nacelle et dos de l'écran** (§ 13.6) : accusés à 22 dBm comme les trames ; la nacelle compte son temps d'émission
  et ne rejoue une trame que s'il reste sous 10 %.

## Compilation (nRF Connect SDK v3.1.0)

```
export FRELONS_CLE_MCUBOOT=/chemin/hors/depot/frelons_mcuboot_p256.pem
west build -b frelons_e73/nrf52840 -d build_chef firmware/chef --sysbuild -- -DBOARD_ROOT=$PWD/firmware
```

La clé MCUboot n'est jamais versionnée : en CI elle vient du secret `MCUBOOT_KEY_PEM`.

### Plan de mémoire

Chaque dossier à chargeur de démarrage porte son `pm_static.yml` : la place de MCUboot, du programme, de l'image reçue
par Bluetooth et des réglages dans le mégaoctet de la carte.

| Firmwares | MCUboot | Programme en service | Image reçue | Réglages |
|---|---|---|---|---|
| `chef`, `rx_v2`, `sol` | 0x00000, 48 ko | 0x0C000, 484 ko | 0x85000, 484 ko | 0xFE000, 8 ko |
| `voie`, `nacelle` | 0x00000, 48 ko | 0x0C000, 488 ko | 0x86000, 488 ko | aucun |

- **Ne pas le modifier.** MCUboot n'est jamais remplacé par Bluetooth : une image compilée avec d'autres emplacements
  ne s'installerait plus, et la carte devrait être reprogrammée par câble. C'est le plan de toutes les versions
  publiées.
- La compilation échoue si le plan obtenu diffère de celui du dépôt, ou si l'image ne tient plus
  (`firmware/essais/plan_memoire.py`). Elle affiche la place prise : 91 % pour le portatif, 40 à 53 % pour les autres.

## Première programmation (une fois par carte, J-Link)

```
nrfjprog --recover            # efface tout (les anciennes images signées avec l'ancienne clé ne démarreraient plus)
nrfjprog --program chef_x.y.z_complet_jlink.hex --verify --reset
```

Ensuite, les mises à jour passent par l'appli en Bluetooth (`*_maj.zip`). Pour les voies : programmer chaque voie
au J-Link avec `voie_x.y.z_complet_jlink.hex` (l'identité AV/DR/AR/GA vient des cavaliers posés sur J5, bits ID0 à ID2).

## Portatif : boutons et pages

| Bouton | Appui court | Appui long (3 s) |
|---|---|---|
| SW1 | page suivante (Piste → Tour → Nav → Carte) | mode poche (écran éteint, vibreur) |
| SW2 | action de la page : tour sur place / ajouter le point / retour voiture / effacer la mini-carte (2 appuis) | voiture garée ici (envoyée à l'appli) |
| SW3 | tag suivant (parmi ceux entendus depuis 60 s) | menu : ordres au tag suivi (recherche, fin, répond-il ?), retour à la voiture, voiture ici, poche, étalonnages, antenne, effacer la mini-carte, effacer les points de relevé (1.9.0) |
| SW4 | son marche / arrêt | extinction (SW4 rallume) |

À vérifier à la première mise sous tension :
- **Boussole** : axes de l'IIS2MDC supposés alignés sur la carte (Y vers l'antenne SMA). Si la direction est fausse de 90° ou 180°, corriger `mag_tick()` dans `rx_v2/src/capteurs.c`. Étalonner ensuite depuis l'appli (Étalonnages → boussole).
- **Écran** : contrôleur ST7789V 240 × 320 supposé (module 2" à 8 broches). Couleurs inversées ou image décalée : régler `mdac` / `inversion-off` / `x-offset` dans `rx_v2/app.overlay`.
- **GPS** : pas de commande d'alimentation sur la carte ; il reste alimenté quand le portatif est éteint (couper l'accu pour un long stockage).
- **Consommation à l'arrêt (1.9.0)** : le firmware coupe le préampli et endort l'écran et la boussole avant de s'éteindre.
  À mesurer à l'ampèremètre sur l'accu, portatif éteint : il ne doit rester que le GPS.
- **Voies RF** : `rfcal` depuis l'appli, tag posé à 2-3 m, pour mesurer le gain réel du préampli et de l'atténuateur.
- **Ordres aux tags (1.9.0)** : diffusés aussi sur 4 jeux d'annonce à 20 ms, pour les fenêtres d'écoute
  courtes du tag au firmware 6. Le portatif n'écoute plus la PHY codée (`ECOUTE_CODEE` dans
  `firmware/commun/include/ecoute.h`).
- **Antenne (1.9.0)** : menu → « Antenne : directive / parabole », ou commande `ant parabole`. Le tour sur
  place ajuste alors un lobe de 12° au lieu de 60° et dure jusqu'à 150 s. Depuis la 1.9.0, un tag entendu dans une
  partie du tour seulement (limite de portée) donne quand même une direction. Montage : `docs/PARABOLE_PORTATIF.md`.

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
  - Après une coupure de la liaison, les trames perdues sont rejouées tant que le temps d'émission reste sous 10 %
    (1.3.0) : avec beaucoup de tags dans les trames, le rattrapage est plus lent qu'avant.
- **Dos de l'écran** : il alimente l'écran dès l'allumage. Un appui long de 3 s l'éteint ; le bouton ou l'USB le rallume.
  L'extinction attend la fin de la réception LoRa en cours (2,3 s au plus) pour laisser le module en sommeil (1.3.0).
  - Le voyant brille brièvement à chaque trame reçue et bat lentement le reste du temps.
  - Les accusés partent à 22 dBm (1.3.0 ; 14 dBm avant).
  - Les trames du drone sont lisibles sans code du kit, comme l'appli les lit. La commande `maj` (SOL-MAJ, 10 min) suit le code du kit.
- À vérifier à la première mise sous tension : la tension du TCXO de l'E22 (1,8 V supposée, `dio3-tcxo-voltage`). Si le module ne répond pas, essayer 2,2 V ou 3,3 V.

## Tags

**Firmware 6.0.0 (`firmware/tag`, jamais essayé sur carte).** Le firmware 5.0.1 passait par la pile Bluetooth de Zephyr
et demandait à la pile ML414H (600 Ω) plus qu'elle ne peut donner (`docs/ETUDE_RADIO_TAG.md`, § 1). Le 6.0.0 pilote la
radio directement :
- un seul paquet par émission, 83 ms entre deux événements radio ; mêmes trames qu'avant, numéro de firmware 6 ;
- puissance réglée sur le creux de tension mesuré pendant l'émission ; attente de la tension au démarrage ;
- rien ne tire sur la pile à un moment que le firmware n'a pas choisi : mesures et calibrage de l'horloge ont leur
  place dans le cycle, les pilotes de Zephyr qui les feraient de leur côté ne sont pas compilés (`prj.conf`, vérifié à
  la compilation) ;
- après une coupure d'alimentation (ou une mise sous tension), le tag repart au plus bas : 0 dBm, sans écoute ni
  calibrage la première minute, puis +4 et +8 dBm à une minute d'intervalle si la tension tient ; pile vide, il
  s'éteint aussitôt. Après une programmation au J-Link ou un réveil par le chargeur, il démarre normalement ;
- ordres (ping, recherche, fin, extinction) : une fenêtre d'écoute de 0,5 à 1,5 ms toutes les 2 s. Il faut un toit ou
  un portatif en 1.9.0, qui diffusent l'ordre assez serré. « loin » et « pres » n'existent plus ;
- mode recherche : 4 trames par seconde sur chaque canal ; sur le chargeur : une trame toutes les 5 s, à 0 dBm ;
- **cycle propre à chaque tag** : 500 ms plus 0,98 ms par unité du numéro modulo 16 (500 à 514,6 ms). Des tags suivis
  ensemble doivent avoir des numéros différents modulo 16 : le 1 et le 17 ont le même cycle ;
- sous 2,0 V au repos, le tag s'éteint ; le chargeur le rallume ;
- relecture du 8 décembre (`docs/AMELIORATIONS.md`, § 10) : un erratum de la puce qui ajoute par moments 350 µA en
  veille est contourné au démarrage ; l'entrée du capteur de lumière n'est branchée que le temps de sa lecture.

La logique est dans `firmware/tag/src/logique.h`, essayée sur ordinateur avec une pile simulée
(`firmware/essais/essai_tag.c`). **Variantes d'essai** :
- `rafale.conf` ajoute la rafale de porteuse de l'écoute à bande étroite (`docs/ESSAI_BANDE_ETROITE.md`) ;
- `canal.conf` met les trois trames du cycle sur le canal 37, pour l'essai du canal unique : le toit, réglé par la
  commande `canal 37`, les reçoit alors toutes (`docs/AMELIORATIONS.md`, § 13.5). Le portatif et la nacelle reçoivent
  ce tag comme un autre.

Chaque compilation joint `tag_6.0.0.hex`, `essai_tag_6.0.0.hex` et `essai_canal37_tag_6.0.0.hex` (Actions →
« Firmwares nRF » → `tag_chargeur`) ; seule une étiquette `tag-v*` publie le premier.

> ⚠ **Récepteurs à mettre à jour avec ce tag.** Les versions d'avant (toit 1.8.0 et voies 2.2.0, portatif 1.8.0,
> nacelle 1.2.0) écoutent le 1M et la PHY codée, que ce tag n'émet pas. Sans tag entendu depuis 10 s, elles n'écoutent
> plus que la PHY codée pendant 60 s : le tag est alors inaudible. Leurs ordres, diffusés toutes les 100 ms seulement,
> se perdent 7 fois sur 10. Avec le tag 6.0.0, mettre le toit 1.9.0 et les voies 2.3.0, le portatif 1.9.0 et la
> nacelle 1.3.0.

On programme chaque tag au J-Link par les pastilles SWDIO / SWDCLK / GND / VDD (platine de programmation) :

```
python3 firmware/tag/programmer.py tag_6.0.0.hex 12      # numéro 12 ; le script demande le code du kit
```

- **Puce neuve :** elle est livrée avec l'accès de programmation verrouillé. Le script commence donc par un effacement complet (`nrfjprog --recover`), qui l'ouvre.
- **Numéro et clé :** le numéro et la clé du kit vont dans l'UICR du tag. La clé se calcule depuis le code tapé au moment de la programmation et n'est écrite nulle part ailleurs.
- **Ordres :** sans clé, le tag accepte les ordres non signés.
- **Pile :** il n'y a pas de convertisseur analogique sur le nRF52820. La tension est lue par seuils de 0,1 V jusqu'à 2,8 V ; au-dessus, elle s'affiche « ≥ 2,9 V ».
- **Au nid :** le bit « dans le noir » passe à 1 après 4 s d'obscurité (l'appli compte elle-même les sorties).
- **Ordre « off » :** le tag s'éteint ; le poser sur le chargeur le rallume.
- **Économies :**
  - puissance selon la tension pendant l'émission ;
  - pause la nuit (un cycle toutes les 15 s après 1 h dans le noir) ;
  - fin de vie (cycles 3 puis 10 fois plus espacés sous 2,4 V puis 2,1 V, extinction sous 2,0 V) ;
  - ralenti sur le chargeur.
- **À vérifier au premier tag :** les billes C7 et D7 sont supposées être P0.00 (capteur de lumière) et P0.01 (chargeur). Le tag doit afficher « nid » dans le noir et « sur chargeur » une fois posé.

## Émetteur d'essai

`firmware/emetteur` (1.0.0, jamais essayé sur carte) fait de la cinquième carte voie un tag de référence : les trames
du firmware 6, construites par le même code que le tag (`tag/src/logique.h`), au même rythme, avec la même écoute des
ordres. Radio pilotée directement, pas de Bluetooth ni de chargeur de démarrage : programmation au J-Link par
`tag/programmer.py`.

- **Puissance** par les cavaliers de J5 : +8, 0, −8 ou −20 dBm. La trame annonce toujours +8 dBm, donc baisser la
  puissance revient à éloigner l'émetteur de 8, 16 ou 28 dB.
- **Scénario « nid »** (cavalier ID2) : 3 min dehors, 1 min au nid, en boucle, avec le chrono du tag.
- **Ordres** : ping, recherche, fin, extinction, signés par le code du kit si la carte l'a reçu.
- **Antenne** : sur la prise du module, câble du préampli retiré. Mode d'emploi : `docs/MISE_EN_ROUTE.md`,
  « Émetteur d'essai ».
- **Cycle** : celui du tag de son numéro (250 sans numéro : 509,8 ms).
- Chaque compilation joint `emetteur_1.0.0.hex`, `emetteur_rafale_1.0.0.hex` et `emetteur_canal37_1.0.0.hex`
  (Actions → « Firmwares nRF » → `tag_chargeur`). Aucun n'est publié avec une étiquette.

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
