# Écoute à bande étroite

Programme d'écoute des rafales de porteuse émises par la variante d'essai du tag (`firmware/tag`, `rafale.conf`). Le principe et les
calculs : `docs/ETUDE_RADIO_TAG.md` (§ 2.2). L'essai pas à pas : `docs/ESSAI_BANDE_ETROITE.md`.

**État : validé sur des signaux de synthèse, jamais branché sur une radio.**

| Fichier | Rôle |
|---|---|
| `detecteur.py` | détection d'une rafale (transformée de Fourier glissante, seuil sur le bruit) et suivi par cumul |
| `ecoute.py` | écoute en direct ou relecture d'une capture ; une ligne par rafale, une ligne « TAG » par confirmation |
| `pluto.sh` | règle un ADALM-Pluto et lance `ecoute.py` |
| `simuler.py` | signaux de synthèse : sensibilité, fausses alarmes, effet de l'horloge du tag |
| `test_detecteur.py` | 18 vérifications, lancées par GitHub à chaque changement |

```
sudo apt install python3-numpy libiio-utils
python3 test_detecteur.py                 # deux minutes
python3 simuler.py --rapide               # tableau de sensibilité, en court
./pluto.sh 2476 --tag 12                  # écoute du tag 12 (2476 + numéro du tag modulo 3)
./pluto.sh 2476 --tag 12 --enregistrer essai.cs16  # la même, en gardant la capture (10 Mo par seconde)
python3 ecoute.py --fichier essai.cs16 --fe 2.5e6 --centre 2476.5 --canaux 2476 --format cs16 --tag 12 --tolerance-ms 0.6
```

Réglages utiles de `ecoute.py` (`--help` pour la liste) :

| Option | Défaut | Effet |
|---|---|---|
| `--seuil` | 13,5 dB | une rafale seule est affichée au-dessus |
| `--seuil-cumul` | 9 dB | rafales gardées pour le cumul |
| `--il-faut` | 6 | rafales concordantes pour une ligne « TAG » |
| `--tag` | | numéro du tag écouté : il fixe la période de ses rafales, 0,5 s plus 1/1024 s par unité du numéro modulo 16 (la règle du firmware). Sans lui, la période est de 500 ms : seuls les tags 16, 32… sont confirmés |
| `--tolerance-ms` | 0,3 | écart admis entre une rafale et la grille des autres ; à élargir si l'horloge du tag est irrégulière |
| `--derive-ppm` | 800 | écart admis sur la période du tag |
| `--enregistrer` | | copie des échantillons, à rejouer avec `--fichier` |
| `--json` | | une ligne JSON par événement, pour un autre programme |

Baisser les seuils ou élargir la tolérance augmente les fausses alarmes : refaire `simuler.py` avec les mêmes valeurs
(`--seuil`, `--seuil-cumul`, `--il-faut`, `--tolerance-ms`) avant de s'y fier.
