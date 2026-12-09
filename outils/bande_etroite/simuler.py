#!/usr/bin/env python3
"""Signal de synthèse pour l'écoute à bande étroite, et mesure de ce que le détecteur en retrouve.

    python3 simuler.py                 # tableau : part des rafales retrouvées selon le niveau reçu, fausses alarmes
    python3 simuler.py --rapide        # la même chose en plus court (essais automatiques)
    python3 simuler.py --fichier essai.cs8 --dbm -118   # écrit une capture de synthèse lisible par ecoute.py

Le niveau reçu est donné en dBm pour un récepteur dont le facteur de bruit est --bruit-db (4 dB par défaut) :
bruit = -174 dBm/Hz + facteur de bruit. Tout le reste est sans unité (bruit de puissance 1 par échantillon).
"""
from __future__ import annotations

import argparse
import math
import sys
import time
import numpy as np

from detecteur import Detecteur, Suivi


class Scene:
    """Bruit blanc + rafales de porteuse d'un tag + brouilleurs optionnels, produits bloc par bloc."""

    def __init__(self, fe=2e6, dbm=-118.0, bruit_db=4.0, rafale_s=250e-6, periode_s=0.5, ecart_hz=17e3, glisse_hz=0.0,
                 ppm=300.0, gigue_s=50e-6, graine=1, brouilleurs_par_s=0.0, brouilleur_db=20.0, raie_db=None, bits=None, tag=True,
                 saut_ppm=0.0, saut_s=4.0, derive_ppm_s=0.0):
        self.fe, self.rafale_s, self.periode = fe, rafale_s, periode_s * (1 + ppm * 1e-6)
        self.ecart, self.glisse, self.gigue = ecart_hz, glisse_hz, gigue_s
        n0 = -174.0 + bruit_db                                   # dBm/Hz
        self.amp = math.sqrt(10 ** ((dbm - n0) / 10) / fe) if tag else 0.0   # bruit de puissance 1 par échantillon
        self.g = np.random.default_rng(graine)
        self.t = 0                                               # échantillons déjà produits
        self.prochaine = self.g.uniform(0.05, periode_s)         # instant de la prochaine rafale (s)
        self.instants: list[float] = []                          # milieu de chaque rafale émise
        self.brouilleurs, self.brouilleur_amp = brouilleurs_par_s, 10 ** (brouilleur_db / 20)
        self.raie = None if raie_db is None else 10 ** (raie_db / 20)
        self.bits = bits
        # horloge du tag (oscillateur RC recalé toutes les saut_s secondes) : à chaque recalage sa fréquence repart avec
        # une erreur tirée au hasard (écart type saut_ppm), puis glisse de derive_ppm_s par seconde (température)
        self.saut, self.saut_s, self.derive = saut_ppm * 1e-6, saut_s, derive_ppm_s * 1e-6
        self.cal, self.t_cal = 0.0, 0.0

    def bloc(self, n: int) -> np.ndarray:
        g, fe = self.g, self.fe
        x = (g.standard_normal(n, dtype=np.float32) + 1j * g.standard_normal(n, dtype=np.float32)) * np.float32(math.sqrt(0.5))
        t0, t1 = self.t / fe, (self.t + n) / fe
        while self.amp and self.prochaine < t1:                  # rafales du tag (une rafale à cheval sur deux blocs est coupée : rare)
            d = self.prochaine + g.uniform(-self.gigue, self.gigue)
            i0 = int(round(d * fe)) - self.t
            m = int(round(self.rafale_s * fe))
            a, b = max(0, i0), min(n, i0 + m)
            if b > a:
                k = np.arange(a - i0, b - i0) / fe
                phase = 2 * np.pi * (self.ecart * k + 0.5 * self.glisse / self.rafale_s * k * k) + g.uniform(0, 2 * np.pi)
                x[a:b] += (self.amp * np.exp(1j * phase)).astype(np.complex64)
                self.instants.append(d + self.rafale_s / 2)
            if self.saut and self.prochaine >= self.t_cal + self.saut_s:
                self.t_cal += self.saut_s; self.cal = float(g.normal(0.0, self.saut))
            self.prochaine += self.periode * (1 + self.cal + self.derive * ((self.prochaine - self.t_cal) % self.saut_s))
        for _ in range(g.poisson(self.brouilleurs * n / fe)):   # brouilleurs larges (Wi-Fi, Bluetooth) : bouffées de bruit fort
            i0 = int(g.integers(0, n)); m = int(g.uniform(0.2e-3, 3e-3) * fe)
            b = min(n, i0 + m)
            x[i0:b] += (g.standard_normal(b - i0) + 1j * g.standard_normal(b - i0)).astype(np.complex64) * np.float32(self.brouilleur_amp * math.sqrt(0.5))
        if self.raie is not None:                                # raie fixe du récepteur (porteuse continue à -40 kHz)
            k = (self.t + np.arange(n)) / fe
            x += (self.raie * np.exp(2j * np.pi * -40e3 * k)).astype(np.complex64)
        if self.bits:                                            # convertisseur du récepteur : bruit réglé à 4 pas efficaces
            pas = 1 / 4.0
            lim = 2 ** (self.bits - 1) - 1
            x = (np.clip(np.round(x.real / pas), -lim, lim) + 1j * np.clip(np.round(x.imag / pas), -lim, lim)).astype(np.complex64) * np.float32(pas)
        self.t += n
        return x


def mesurer(duree_s: float, seuil_db: float, seuil_cumul_db: float, il_faut: int, tol_s: float = 0.0003, periode_suivi: float | None = None, **scene):
    """Renvoie (rafales émises, retrouvées au seuil simple, fausses au seuil simple, pistes vraies, pistes fausses, délai de la 1re piste).
    periode_suivi : période que le cumul cherche (par défaut celle du tag simulé, periode_s, ou 0,5 s)."""
    sc = Scene(**scene)
    fe = sc.fe
    det = Detecteur(fe, [0.0], rafale_s=sc.rafale_s, seuil_db=min(seuil_db, seuil_cumul_db))
    suivi = Suivi(periode_s=periode_suivi or scene.get('periode_s', 0.5), il_faut=il_faut, tol_s=tol_s)
    bloc = int(fe * 0.1)
    simples, pistes = [], []
    for _ in range(int(duree_s / 0.1)):
        for r in det.traiter(sc.bloc(bloc)):
            if r.rsb_db >= seuil_db: simples.append(r)
            p = suivi.ajouter(r)
            if p: pistes.append(p)
    inst = np.array(sc.instants)
    proche = lambda t, f: len(inst) > 0 and np.min(np.abs(inst - t)) < 2 * sc.rafale_s and abs(f - sc.ecart) < 4e3
    vraies = [r for r in simples if proche(r.t, r.ecart_hz)]
    retrouvees = len({int(np.argmin(np.abs(inst - r.t))) for r in vraies})
    pv = [p for p in pistes if proche(p.t, p.ecart_hz)]
    return len(inst), retrouvees, len(simples) - len(vraies), len(pv), len(pistes) - len(pv), (pv[0].t - inst[0] if pv else float('nan'))


def tableau(rapide: bool, bruit_db: float, seuil_db: float, seuil_cumul_db: float, il_faut: int, tol_s: float = 0.0003):
    fe = 2e6
    duree = 20 if rapide else 120
    print(f"Récepteur : facteur de bruit {bruit_db:g} dB, {fe / 1e6:g} Méch/s. Rafales de 0,25 ms toutes les 0,5 s, {duree} s par ligne.")
    print(f"Seuil d'une rafale seule : {seuil_db:g} dB. Cumul : {il_faut} rafales à {seuil_cumul_db:g} dB, même fréquence, espacées de périodes entières à {tol_s * 1000:g} ms près.\n")
    print(f"{'niveau reçu':>12} {'rafale seule':>14} {'cumul : tag suivi':>19} {'1re piste':>10}")
    for dbm in ([-116, -120, -124] if rapide else [-112, -114, -116, -118, -120, -122, -124, -126]):
        n, ok, _, pv, _, delai = mesurer(duree, seuil_db, seuil_cumul_db, il_faut, tol_s, fe=fe, dbm=dbm, bruit_db=bruit_db, graine=100 - dbm)
        suivi = min(1.0, pv / max(1, n - il_faut + 1))
        print(f"{dbm:>8} dBm {100 * ok / n:>12.0f} % {100 * suivi:>17.0f} % {delai:>8.1f} s")
    d = 60 if rapide else 600
    t = time.time()
    _, _, f1, _, f2, _ = mesurer(d, seuil_db, seuil_cumul_db, il_faut, tol_s, fe=fe, tag=False, graine=7)
    print(f"\nSans tag, {d} s de bruit seul : {f1} fausse(s) rafale(s), {f2} fausse(s) piste(s)   ({time.time() - t:.0f} s de calcul)")
    _, _, f1, _, f2, _ = mesurer(d / 2, seuil_db, seuil_cumul_db, il_faut, tol_s, fe=fe, tag=False, graine=8, brouilleurs_par_s=30, raie_db=10)
    print(f"Sans tag, {d / 2:g} s avec 30 bouffées larges par seconde (+20 dB) et une raie fixe : {f1} fausse(s) rafale(s), {f2} fausse(s) piste(s)")
    if not rapide:
        # ce qui peut gêner : porteuse, convertisseur, brouilleurs, et l'horloge du tag (oscillateur RC que le firmware
        # recale toutes les 4 s, firmware/tag/src/logique.h)
        for nom, dbm, kw in [("porteuse qui glisse de 3 kHz pendant la rafale", -118, dict(glisse_hz=3e3)), ("convertisseur 8 bits", -118, dict(bits=8)),
                             ("brouilleurs larges, 30 par seconde", -118, dict(brouilleurs_par_s=30)),
                             ("horloge régulière", -120, dict()),
                             ("horloge recalée toutes les 4 s (170 ppm d'écart type)", -120, dict(saut_ppm=170)),
                             ("horloge qui glisse de 300 ppm par seconde", -120, dict(saut_ppm=1e-3, derive_ppm_s=300))]:
            n, ok, _, pv, _, _ = mesurer(60, seuil_db, seuil_cumul_db, il_faut, tol_s, fe=fe, dbm=dbm, bruit_db=bruit_db, graine=3 if dbm == -118 else 11, **kw)
            print(f"À {dbm} dBm, {nom} : {100 * ok / n:.0f} % des rafales, suivi {100 * min(1.0, pv / max(1, n - il_faut + 1)):.0f} %")


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--rapide', action='store_true')
    a.add_argument('--bruit-db', type=float, default=4.0, help="facteur de bruit du récepteur (dB)")
    a.add_argument('--seuil', type=float, default=13.5)
    a.add_argument('--seuil-cumul', type=float, default=9.0)
    a.add_argument('--il-faut', type=int, default=6)
    a.add_argument('--tolerance-ms', type=float, default=0.3, help="écart admis entre une rafale et la grille des autres (cumul)")
    a.add_argument('--fichier', help="écrire une capture de synthèse (format d'après l'extension : .cs8 ou .cs16)")
    a.add_argument('--dbm', type=float, default=-118.0)
    a.add_argument('--duree', type=float, default=10.0)
    a.add_argument('--fe', type=float, default=2e6)
    o = a.parse_args()
    if o.fichier:
        sc = Scene(fe=o.fe, dbm=o.dbm, bruit_db=o.bruit_db)
        huit = o.fichier.endswith('.cs8')
        with open(o.fichier, 'wb') as f:
            for _ in range(int(o.duree / 0.1)):
                x = sc.bloc(int(o.fe * 0.1)) * (8.0 if huit else 64.0)      # bruit à 8 pas efficaces (8 bits) ou 64 (16 bits)
                v = np.empty(2 * len(x), dtype=np.int8 if huit else np.int16)
                lim = 127 if huit else 32767
                v[0::2] = np.clip(np.round(x.real), -lim, lim); v[1::2] = np.clip(np.round(x.imag), -lim, lim)
                f.write(v.tobytes())
        print(f"{o.fichier} : {o.duree:g} s à {o.fe / 1e6:g} Méch/s, tag à {o.dbm:g} dBm, {len(sc.instants)} rafales", file=sys.stderr)
        return
    tableau(o.rapide, o.bruit_db, o.seuil, o.seuil_cumul, o.il_faut, o.tolerance_ms / 1000)


if __name__ == '__main__':
    main()
