#!/bin/sh
# Essais sur ordinateur de la logique des firmwares (sans materiel) : ./lancer.sh depuis firmware/essais.
set -e
cd "$(dirname "$0")"
CC="${CC:-gcc} -O2 -Wall -Wno-unused-function -Wno-format -Wno-misleading-indentation -Istub -I../commun/include"
mkdir -p construit
$CC essai_commun.c ../commun/src/sha256.c ../commun/src/tag.c ../commun/src/air_suivi.c -lm -o construit/essai_commun
$CC -I../chef/src essai_toit.c ../chef/src/releve.c ../chef/src/calib.c -lm -o construit/essai_toit
$CC -I../rx_v2/src essai_portatif.c ../rx_v2/src/tour.c ../rx_v2/src/est.c ../rx_v2/src/carte.c -lm -o construit/essai_portatif
$CC essai_tag_essai.c ../commun/src/sha256.c ../commun/src/tag.c -lm -o construit/essai_tag_essai
echec=0
for e in commun toit portatif tag_essai; do ./construit/essai_$e || echec=1; done
exit $echec
