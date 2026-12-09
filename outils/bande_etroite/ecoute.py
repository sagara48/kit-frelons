#!/usr/bin/env python3
"""Écoute à bande étroite des tags : lit les échantillons d'une radio logicielle et affiche les rafales de porteuse.

Le tag d'essai émet sa rafale sur 2476, 2477 ou 2478 MHz (2476 + numéro du tag modulo 3). La radio est réglée
0,5 MHz au-dessus : la raie que tout récepteur de ce genre montre à sa fréquence centrale tombe hors de la bande cherchée.
Chaque tag a sa période, de 500 à 515 ms selon son numéro : la donner par --tag, sans quoi le cumul ne confirme rien.

  ADALM-Pluto (2,5 Méch/s, entiers 16 bits) : le script pluto.sh fait les réglages et lance l'écoute.
    ./pluto.sh 2476 --tag 12

  HackRF (2 Méch/s, entiers 8 bits) :
    hackrf_transfer -r - -f 2476500000 -s 2000000 -a 1 -l 32 -g 40 | python3 ecoute.py --fe 2e6 --centre 2476.5 --canaux 2476 --format cs8

  Capture de synthèse (sans matériel) :
    python3 simuler.py --fichier essai.cs8 --dbm -118 && python3 ecoute.py --fichier essai.cs8 --fe 2e6 --centre 2477

  Garder la capture pour la rejouer plus tard avec d'autres réglages (10 Mo par seconde avec le Pluto) :
    ./pluto.sh 2476 --enregistrer essai1.cs16
    python3 ecoute.py --fichier essai1.cs16 --fe 2.5e6 --centre 2476.5 --canaux 2476 --format cs16 --seuil-cumul 8

Une ligne par rafale retenue, une ligne « TAG » quand plusieurs rafales faibles se confirment, un bilan par seconde.
"""
from __future__ import annotations

import argparse
import json
import sys
import time
import numpy as np

from detecteur import Detecteur, Suivi, periode_du_tag

FORMATS = {'cs8': (np.int8, 128.0, 0.0), 'cu8': (np.uint8, 128.0, 127.5), 'cs16': (np.int16, 2048.0, 0.0), 'cf32': (np.float32, 1.0, 0.0)}


def lire(brut: bytes, fmt: str, pleine_echelle: float | None = None) -> np.ndarray:
    """Octets entrelacés I, Q → complexes ramenés à une pleine échelle de 1."""
    typ, echelle, zero = FORMATS[fmt]
    v = np.frombuffer(brut, dtype=typ).astype(np.float32)
    v = (v - zero) / (pleine_echelle or echelle)
    return (v[0::2] + 1j * v[1::2]).astype(np.complex64)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--fe', type=float, required=True, help="échantillons par seconde")
    a.add_argument('--centre', type=float, required=True, help="fréquence centrale de la capture (MHz)")
    a.add_argument('--canaux', default='', help="fréquences des tags (MHz), séparées par des virgules ; par défaut la fréquence centrale")
    a.add_argument('--format', default='cs8', choices=sorted(FORMATS))
    a.add_argument('--pleine-echelle', type=float, help="valeur de la pleine échelle (cs16 : 2048 pour le Pluto, 32768 sinon)")
    a.add_argument('--fichier', help="capture enregistrée (sinon : entrée standard)")
    a.add_argument('--rafale-ms', type=float, default=0.25)
    a.add_argument('--tag', type=int, help="numéro du tag écouté : fixe la période de ses rafales (0,5 s + 1/1024 s par unité du numéro modulo 16)")
    a.add_argument('--periode', type=float, help="écart entre deux rafales du tag (s), s'il n'est pas donné par --tag ; 0,5 par défaut")
    a.add_argument('--seuil', type=float, default=13.5, help="dépassement du bruit pour une rafale seule (dB)")
    a.add_argument('--seuil-cumul', type=float, default=9.0, help="seuil des rafales à confirmer par le cumul (dB)")
    a.add_argument('--il-faut', type=int, default=6, help="rafales concordantes pour confirmer un tag")
    a.add_argument('--tolerance-ms', type=float, default=0.3, help="écart admis entre une rafale et la grille des autres (horloge du tag)")
    a.add_argument('--derive-ppm', type=float, default=800.0, help="écart admis sur la période du tag (millionièmes)")
    a.add_argument('--enregistrer', help="copier les échantillons reçus dans ce fichier, pour les rejouer avec --fichier")
    a.add_argument('--etalon', type=float, default=0.0, help="dB à ajouter au niveau affiché pour l'avoir en dBm (après étalonnage)")
    a.add_argument('--json', action='store_true', help="une ligne JSON par événement, pour un autre programme")
    a.add_argument('--bilan', type=float, default=1.0, help="secondes entre deux bilans (0 : aucun)")
    o = a.parse_args()

    canaux = [float(c) for c in o.canaux.split(',') if c] or [o.centre]
    det = Detecteur(o.fe, [(c - o.centre) * 1e6 for c in canaux], rafale_s=o.rafale_ms / 1000, seuil_db=min(o.seuil, o.seuil_cumul))
    periode = o.periode if o.periode else periode_du_tag(o.tag) if o.tag is not None else 0.5
    suivi = Suivi(periode_s=periode, il_faut=o.il_faut, tol_s=o.tolerance_ms / 1000, derive_ppm=o.derive_ppm)
    copie = open(o.enregistrer, 'wb') if o.enregistrer else None
    octets = np.dtype(FORMATS[o.format][0]).itemsize * 2
    bloc = int(o.fe * 0.1) * octets
    src = open(o.fichier, 'rb') if o.fichier else sys.stdin.buffer
    depart = time.time() if not o.fichier else 0.0
    vues = [[] for _ in canaux]; prochain = o.bilan; alerte = 10.0
    def heure(t): return time.strftime('%H:%M:%S', time.localtime(depart + t)) + f"{t % 1:.3f}"[1:] if not o.fichier else f"{t:9.3f} s"
    def sortir(genre, d):
        if o.json: print(json.dumps({'type': genre, **d}, ensure_ascii=False), flush=True)
    while True:
        brut = src.read(bloc)
        if len(brut) < octets * det.n: break
        brut = brut[: len(brut) - len(brut) % octets]
        if copie: copie.write(brut)
        for r in det.traiter(lire(brut, o.format, o.pleine_echelle)):
            p = suivi.ajouter(r)
            if r.rsb_db >= o.seuil:
                vues[r.canal].append(r)
                sortir('rafale', {**r.dico(), 'mhz': canaux[r.canal], 'niveau_db': round(r.niveau_db + o.etalon, 1)})
                if not o.json: print(f"{heure(r.t)}  {canaux[r.canal]:8.3f} MHz  écart {r.ecart_hz / 1000:+6.1f} kHz  {r.rsb_db:5.1f} dB sur le bruit  niveau {r.niveau_db + o.etalon:6.1f} dB", flush=True)
            if p:
                sortir('tag', {**p.dico(), 'mhz': canaux[p.canal], 'niveau_db': round(p.niveau_db + o.etalon, 1)})
                if not o.json: print(f"{heure(p.t)}  {canaux[p.canal]:8.3f} MHz  TAG confirmé par {p.rafales} rafales  écart {p.ecart_hz / 1000:+6.1f} kHz  niveau {p.niveau_db + o.etalon:6.1f} dB", flush=True)
        t = det.debut / o.fe
        # en direct : si les échantillons arrivent moins vite que l'heure n'avance, il s'en perd (ordinateur ou liaison trop lents)
        if not o.fichier and t >= alerte:
            retard = time.time() - depart - t
            if retard > 2.0:
                print(f"attention : {retard:.0f} s de retard sur {t:.0f} s, des échantillons se perdent (le suivi par cumul en souffre)", file=sys.stderr, flush=True)
            alerte = t + 10.0
        if o.bilan and t >= prochain:
            prochain += o.bilan
            for i, c in enumerate(canaux):
                n = len(vues[i]); fort = max((r.niveau_db for r in vues[i]), default=None)
                d = {'mhz': c, 'rafales': n, 'bruit_db': round(det.bruit_db[i] + o.etalon, 1), 'niveau_db': None if fort is None else round(fort + o.etalon, 1)}
                sortir('bilan', {'t': round(t, 1), **d})
                if not o.json and n:
                    barre = '#' * max(1, min(40, int(round(max(r.rsb_db for r in vues[i]) - o.seuil)) + 1))
                    print(f"{heure(t)}  {c:8.3f} MHz  {n} rafale(s)  bruit {d['bruit_db']:6.1f} dB  {barre}", flush=True)
                vues[i] = []
    if copie: copie.close()
    if not o.json: print(f"fin : {det.debut / o.fe:.1f} s écoutées", file=sys.stderr)


if __name__ == '__main__':
    main()
