# Recuperation apres la perte des sources (decembre 2026)

Les sources des firmwares n'existaient que dans un espace de travail temporaire, qui a ete efface.
Ce qui sert a les reconstruire :

| Source | Ce qu'on en tire |
| --- | --- |
| `appli/src/proto/toit.ts`, `portatif.ts` | format exact des lignes (S, R, C, K, N, V, E) et des commandes |
| `appli/src/calc/estim.ts`, `releves.ts`, `fusion.ts`, `croiser.ts`, `appat.ts` | portages TypeScript exacts des calculs de l'ecran (estim.c, data.c, fusion.c, croiser.c, aller.c), verifies a l'identique sur 40 cas |
| `appli/src/calc/hmac.ts`, `sources/ble.ts` | securite par code du kit (defi HMAC-SHA-256) |
| `appli/src/calc/vol.ts` | trames de la nacelle relayees par le dos de l'ecran (lignes D / d) |
| `ecran_v2.1_chaines.txt` | textes et formats extraits du binaire de l'ecran v2.1 (fichiers SD, URL IGN, messages) |
| Binaires de l'ecran (v2, v2.1) | gardes par Nicolas ; fonctionnent en attendant |

Ordre de reconstruction : ecran voiture, toit (chef + voies) et portatif, nacelle et dos de l'ecran, tags.
