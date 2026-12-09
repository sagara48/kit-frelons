#!/bin/sh
# Écoute d'un tag d'essai avec un ADALM-Pluto (docs/ESSAI_BANDE_ETROITE.md). NON ESSAYÉ SUR MATÉRIEL.
#   ./pluto.sh 2476 --tag 12         fréquence de la rafale du tag, en MHz : 2476 + (numéro du tag modulo 3) ;
#                                    --tag : son numéro, qui fixe la période de ses rafales
#   ./pluto.sh 2476 --tag 12 --enregistrer essai1.cs16      (les options qui suivent la fréquence vont à ecoute.py)
#   GAIN=71 ./pluto.sh 2476          gain du récepteur en dB (60 par défaut, 71 au plus à cette fréquence)
#   PLUTO=usb: ./pluto.sh 2476       autre adresse que ip:192.168.2.1
# Il faut les outils libiio (sudo apt install libiio-utils) et python3-numpy.
set -e
MHZ="${1:?fréquence du tag en MHz : 2476, 2477 ou 2478}"; shift
URI="${PLUTO:-ip:192.168.2.1}"; GAIN="${GAIN:-60}"; FE=2500000
ICI="$(dirname "$0")"
# la radio est réglée 0,5 MHz au-dessus du tag : sa raie centrale reste hors de la bande cherchée
OL=$(( MHZ * 1000000 + 500000 ))
regler() { echo "  $*"; iio_attr -u "$URI" "$@" > /dev/null; }
echo "Réglage du Pluto ($URI) : $OL Hz, $FE échantillons par seconde, gain $GAIN dB"
regler -c ad9361-phy altvoltage0 frequency "$OL"
regler -i -c ad9361-phy voltage0 sampling_frequency "$FE"
regler -i -c ad9361-phy voltage0 rf_bandwidth 2000000
regler -i -c ad9361-phy voltage0 gain_control_mode manual
regler -i -c ad9361-phy voltage0 hardwaregain "$GAIN"
iio_readdev -u "$URI" -b 131072 cf-ad9361-lpc | python3 "$ICI/ecoute.py" --fe "$FE" --centre "$MHZ.5" --canaux "$MHZ" --format cs16 "$@"
