#!/usr/bin/env python3
"""Essais du détecteur à bande étroite sur des signaux de synthèse :   python3 test_detecteur.py   (environ une minute)"""
import sys
import numpy as np

import os
import re

from detecteur import CYCLE_NUMEROS, Detecteur, Suivi, periode_du_tag
from ecoute import lire
from simuler import Scene, mesurer

echecs = 0
def verif(cond, texte):
    global echecs
    print(('ok    ' if cond else 'ECHEC ') + texte)
    if not cond: echecs += 1

FE = 2e6

# 1. tag fort : toutes les rafales, à la bonne fréquence, rien d'autre
n, ok, faux, pv, pf, delai = mesurer(10, 13.5, 9, 6, fe=FE, dbm=-110, graine=11)
verif(ok == n and faux == 0, f"tag à -110 dBm : {ok}/{n} rafales retrouvées, {faux} fausse")
verif(pv >= n - 6 and pf == 0 and delai < 3.5, f"tag à -110 dBm : suivi confirmé en {delai:.1f} s, {pf} fausse piste")

# 2. fréquence et niveau mesurés
sc = Scene(fe=FE, dbm=-105, ecart_hz=-31e3, graine=5)
d = Detecteur(FE, [0.0])
r = [x for _ in range(30) for x in d.traiter(sc.bloc(int(FE * 0.1)))]
verif(len(r) == len(sc.instants) and all(abs(x.ecart_hz + 31e3) < 600 for x in r), f"écart de fréquence mesuré à 0,6 kHz près ({len(r)} rafales)")
attendu = 20 * np.log10(sc.amp)
verif(all(-2.0 < x.niveau_db - attendu < 1.0 for x in r), f"niveau mesuré entre -2 et +1 dB du vrai (la rafale tombe rarement pile dans une tranche)")
verif(all(abs(x.t - min(sc.instants, key=lambda t: abs(t - x.t))) < 1e-4 for x in r), "instant mesuré à 0,1 ms près")

# 3. bruit seul, brouilleurs larges, raie fixe : rien
n, ok, faux, pv, pf, _ = mesurer(40, 13.5, 9, 6, fe=FE, tag=False, graine=21)
verif(faux == 0 and pf == 0, f"40 s de bruit seul : {faux} fausse rafale, {pf} fausse piste")
n, ok, faux, pv, pf, _ = mesurer(20, 13.5, 9, 6, fe=FE, tag=False, graine=22, brouilleurs_par_s=30, raie_db=10)
verif(faux == 0 and pf == 0, f"20 s de brouilleurs larges et raie fixe : {faux} fausse rafale, {pf} fausse piste")

# 4. tag faible : le cumul le retrouve là où la rafale seule ne suffit plus
n, ok, faux, pv, pf, delai = mesurer(40, 13.5, 9, 6, fe=FE, dbm=-121, graine=31)
verif(ok < 0.4 * n and pv > 0.8 * (n - 5) and pf == 0, f"tag à -121 dBm : {ok}/{n} rafales seules, {pv} confirmations par cumul, {pf} fausse")

# 4 bis. horloge du tag recalée toutes les 4 s (hypothèse pessimiste) : le cumul suit encore, mieux avec une tolérance plus large
n, ok, faux, pv, pf, _ = mesurer(30, 13.5, 9, 6, fe=FE, dbm=-119, graine=33, saut_ppm=170)
n2, _, _, pv2, pf2, _ = mesurer(30, 13.5, 9, 6, 0.0006, fe=FE, dbm=-119, graine=33, saut_ppm=170)
verif(pv > 0.6 * (n - 5) and pv2 >= pv and pv2 > 0.85 * (n2 - 5) and pf == 0 and pf2 == 0,
      f"horloge recalée, tag à -119 dBm : {pv} confirmations sur {n - 5} possibles, {pv2} avec 0,6 ms de tolérance, {pf + pf2} fausse")

# 5. le découpage en blocs ne change rien
def toutes(taille):
    s = Scene(fe=FE, dbm=-112, graine=41); dd = Detecteur(FE, [0.0]); x = s.bloc(int(FE * 6)); out = []
    for i in range(0, len(x), taille): out += dd.traiter(x[i:i + taille])
    return out
a, b = toutes(int(FE * 0.1)), toutes(77777)
verif(len(a) == len(b) >= 10 and all(abs(p.t - q.t) < 1e-4 and abs(p.ecart_hz - q.ecart_hz) < 300 and abs(p.niveau_db - q.niveau_db) < 0.5 for p, q in zip(a, b)),
      f"mêmes rafales quel que soit le découpage en blocs ({len(a)} et {len(b)})")

# 6. plusieurs canaux, et un canal hors bande refusé
sc = Scene(fe=4e6, dbm=-108, ecart_hz=1e6 + 12e3, graine=51)
d = Detecteur(4e6, [-1e6, 0.0, 1e6])
r = [x for _ in range(20) for x in d.traiter(sc.bloc(int(4e6 * 0.1)))]
verif(len(r) >= 3 and all(x.canal == 2 and abs(x.ecart_hz - 12e3) < 800 for x in r), f"tag vu sur le bon canal parmi trois ({len(r)} rafales)")
try: Detecteur(2e6, [1.2e6]); verif(False, "canal hors bande accepté")
except ValueError: verif(True, "canal hors de la bande captée refusé")

# 7. formats d'entrée
v = np.array([127, -128, 0, 64], dtype=np.int8).tobytes()
x = lire(v, 'cs8'); verif(abs(x[0] - (127 / 128 - 1j)) < 1e-6 and abs(x[1] - 0.5j) < 1e-6, "lecture des entiers 8 bits signés")
x = lire(np.array([255, 0], dtype=np.uint8).tobytes(), 'cu8'); verif(abs(x[0] - (127.5 / 128 - 127.5j / 128)) < 1e-6, "lecture des entiers 8 bits non signés")
x = lire(np.array([2047, -2048], dtype=np.int16).tobytes(), 'cs16'); verif(abs(x[0] - (2047 / 2048 - 1j)) < 1e-6, "lecture des entiers 16 bits (pleine échelle du Pluto)")

# 8. chaque tag a sa période (firmware/tag/src/logique.h) : même règle ici, et un tag n'est suivi qu'avec la sienne
verif(periode_du_tag(0) == 0.5 and periode_du_tag(16) == 0.5 and periode_du_tag(7) == 0.5 + 7 / 1024 and periode_du_tag(250) == periode_du_tag(10),
      f"période du tag 7 : {periode_du_tag(7) * 1000:.2f} ms")
logique = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'firmware', 'tag', 'src', 'logique.h')
if os.path.exists(logique):
    c = open(logique, encoding='utf-8').read()
    m1 = re.search(r'#define CYCLE_NUMEROS (\d+)', c)
    m2 = re.search(r'tics_par_seconde / 2 \+ \(uint32_t\)\(id % CYCLE_NUMEROS\) \* \(tics_par_seconde / (\d+)\)', c)
    verif(bool(m1 and m2) and int(m1.group(1)) == CYCLE_NUMEROS and int(m2.group(1)) == 1024, "même règle que le firmware du tag (logique.h, cycle_tics)")
else:
    print("      (firmware du tag absent : règle du cycle non comparée)")
n, ok, faux, pv, pf, _ = mesurer(30, 13.5, 9, 6, fe=FE, dbm=-119, graine=61, periode_s=periode_du_tag(7))
n0, _, _, pv0, pf0, _ = mesurer(30, 13.5, 9, 6, periode_suivi=0.5, fe=FE, dbm=-119, graine=61, periode_s=periode_du_tag(7))
verif(pv > 0.8 * (n - 5) and pf == 0 and pv0 == 0 and pf0 == 0,
      f"tag 7 à -119 dBm (rafales toutes les {periode_du_tag(7) * 1000:.1f} ms) : {pv} confirmations sur {n - 5} avec sa période, {pv0} avec celle du tag 0")

print(f"\n{'ECHEC' if echecs else 'OK'} : {echecs} échec(s)")
sys.exit(1 if echecs else 0)
