# Kit Frelons

Systeme de localisation des nids de frelons asiatiques : tags radio, toit de voiture (chef + 4 voies),
ecran voiture, portatif, nacelle de drone et dos de l'ecran, appli Android « Frelons ».

| Dossier | Contenu |
| --- | --- |
| `appli/` | Appli Android (Expo / React Native). Compilation APK : `appli/.github` ou depot Appli-frelon. |
| `firmware/` | Firmwares des appareils (reconstruction en cours, voir ci-dessous). |
| `outils/` | Outils PC : apercu de l'interface, rejeu des sorties, tests d'endurance. |
| `docs/` | Protocoles, procedures, decisions. |

## Etat (decembre 2026)

Les sources des firmwares ont ete perdues (elles n'existaient que dans un espace de travail temporaire).
Les appareils fonctionnent avec leur firmware actuel. Reconstruction dans ce depot, dans l'ordre :
ecran voiture, toit (chef + voies) et portatif, nacelle et dos de l'ecran, tags.
L'appli (`appli/`) sert de reference pour les protocoles : les firmwares reconstruits doivent rester compatibles.

## Cles

Aucune cle dans ce depot. Nouvelle cle de signature des firmwares (MCUboot) : gardee par Nicolas et
dans les secrets GitHub Actions uniquement. Chaque carte nRF sera reprogrammee une fois par SWD (J-Link).
