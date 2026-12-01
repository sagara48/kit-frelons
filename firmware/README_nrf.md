# Firmwares nRF52840 (carte E73)

| Dossier | Appareil | Version | Paquet (appli) | Nom Bluetooth |
|---|---|---|---|---|
| `chef/` | toit, carte principale | 1.5.0 | `chef` → toit | TOIT-Frelons |
| `voie/` | toit, 4 voies directives | 2.0.0 | `voie` | VOIE-AV/DR/AR/GA-MAJ (mise à jour) |
| `portatif/` | récepteur portatif | 1.5.0 | `portatif` → portatif | RX-Frelons |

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
| SW2 | action de la page : tour sur place / ajouter le point / retour voiture / échelle de la carte | |
| SW3 | tag suivant (parmi ceux entendus depuis 60 s) | |
| SW4 | son marche / arrêt | extinction (SW4 rallume) |

À vérifier à la première mise sous tension :
- **Boussole** : axes de l'IIS2MDC supposés alignés sur la carte (Y vers l'antenne SMA). Si la direction est fausse de 90° ou 180°, corriger `mag_tick()` dans `portatif/src/capteurs.c`. Étalonner ensuite depuis l'appli (Étalonnages → boussole).
- **Écran** : contrôleur ST7789V 240 × 320 supposé (module 2" à 8 broches). Couleurs inversées ou image décalée : régler `mdac` / `inversion-off` / `x-offset` dans `portatif/app.overlay`.
- **GPS** : pas de commande d'alimentation sur la carte ; il reste alimenté quand le portatif est éteint (couper l'accu pour un long stockage).
- **Voies RF** : `rfcal` depuis l'appli, tag posé à 2-3 m, pour mesurer le gain réel du préampli et de l'atténuateur.
