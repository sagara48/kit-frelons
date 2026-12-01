# Firmwares nRF52840 (carte E73)

| Dossier | Appareil | Version | Paquet (appli) | Nom Bluetooth |
|---|---|---|---|---|
| `chef/` | toit, carte principale | 1.5.0 | `chef` → toit | TOIT-Frelons |
| `voie/` | toit, 4 voies directives | 2.0.0 | `voie` | VOIE-AV/DR/AR/GA-MAJ (mise à jour) |

Code commun : `commun/` (trames des tags, ordres, SHA-256/HMAC). Carte : `boards/frelons/frelons_e73`.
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
