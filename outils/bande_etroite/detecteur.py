"""Écoute à bande étroite : détection des rafales de porteuse pure des tags (docs/ESSAI_BANDE_ETROITE.md).

Le tag émet, entre deux trames Bluetooth, une rafale de porteuse non modulée d'un quart de milliseconde. Un récepteur
Bluetooth ne la voit pas ; une radio logicielle la retrouve en découpant le signal en tranches de la durée de la rafale
et en cherchant, tranche par tranche, une case de fréquence qui dépasse nettement le bruit des cases voisines.

Ce module ne dépend que de numpy : il tourne tel quel sur un Raspberry Pi (python3-numpy).

    d = Detecteur(fe=2.5e6, canaux_hz=[0.0])          # canaux : écart à la fréquence centrale de la capture
    for bloc in blocs_iq: rafales = d.traiter(bloc)    # bloc : tableau numpy complexe
    s = Suivi(periode_s=periode_du_tag(12)); for r in rafales: piste = s.ajouter(r)   # tag 12
"""
from __future__ import annotations

from dataclasses import dataclass, asdict
import math
import numpy as np

LN2 = math.log(2.0)

CYCLE_NUMEROS = 16


def periode_du_tag(numero: int) -> float:
    """Durée du cycle d'un tag, donc écart entre deux de ses rafales (s) : une demi-seconde, plus 1/1024 s par unité
    de son numéro modulo 16. C'est la règle du firmware (firmware/tag/src/logique.h, cycle_tics) : deux tags de
    numéros différents modulo 16 n'ont pas la même période, et le cumul ne confond pas leurs rafales."""
    return 0.5 + (numero % CYCLE_NUMEROS) / 1024


@dataclass
class Rafale:
    t: float          # instant du milieu de la rafale (s depuis le début de la capture)
    canal: int        # indice dans canaux_hz
    ecart_hz: float   # écart à la fréquence nominale du canal (quartz du tag + quartz du récepteur)
    rsb_db: float     # dépassement au-dessus du bruit moyen de la case (dB)
    niveau_db: float  # puissance de la porteuse (dB par rapport à la pleine échelle du récepteur)
    duree_ms: float   # durée apparente
    def dico(self) -> dict: return {k: (round(v, 6) if k == 't' else round(v, 2) if isinstance(v, float) else v) for k, v in asdict(self).items()}


class Detecteur:
    """Découpe en tranches recouvrantes, transformée de Fourier, seuil au-dessus du bruit.

    fe            fréquence d'échantillonnage (Hz)
    canaux_hz     fréquences des tags à écouter, en écart à la fréquence centrale de la capture
    rafale_s      durée de la rafale émise par le tag (la tranche d'analyse a la même durée)
    bande_hz      largeur cherchée autour de chaque canal (quartz du tag ± 24 kHz, récepteur ± 60 kHz)
    seuil_db      dépassement au-dessus du bruit moyen pour retenir une rafale
    """

    def __init__(self, fe: float, canaux_hz: list[float], rafale_s: float = 250e-6, bande_hz: float = 200e3,
                 seuil_db: float = 13.0, recouvrement: float = 0.75, remplissage: int = 2, lissage: int = 64):
        self.fe = float(fe)
        self.canaux_hz = [float(c) for c in canaux_hz]
        self.n = max(8, int(round(rafale_s * fe)))                    # échantillons par tranche
        self.pas = max(1, int(round(self.n * (1.0 - recouvrement))))  # décalage entre deux tranches
        self.nfft = remplissage * self.n                               # cases plus fines que 1 / durée : moins de perte entre deux cases
        self.seuil = 10.0 ** (seuil_db / 10.0)
        self.rafale_s = rafale_s
        self.lissage = lissage
        f = np.fft.fftfreq(self.nfft, 1.0 / self.fe)
        self.cases, self.freqs = [], []
        for c in self.canaux_hz:
            if abs(c) + bande_hz / 2 > self.fe / 2: raise ValueError(f"canal {c:.0f} Hz hors de la bande captée (fe = {fe:.0f} Hz)")
            i = np.where(np.abs(f - c) <= bande_hz / 2)[0]
            i = i[np.argsort(f[i])]
            self.cases.append(i); self.freqs.append(f[i])
        self.garde = int(math.ceil(2.0 * self.n / self.pas))          # tranches de marge aux bords d'un bloc
        self.reste = np.zeros(0, dtype=np.complex64)
        self.debut = 0                 # numéro d'échantillon du premier échantillon de self.reste
        self.premier = True
        self.forme = [np.ones(len(i)) for i in self.cases]            # cases durablement plus fortes que leurs voisines (raies du récepteur)
        self.bruit_db = [float('nan')] * len(self.cases)              # bruit moyen d'une case (dB pleine échelle), pour information
        self._med = [np.zeros(0) for _ in self.cases]

    def traiter(self, iq: np.ndarray) -> list[Rafale]:
        x = np.concatenate([self.reste, np.asarray(iq, dtype=np.complex64)])
        nb = (len(x) - self.n) // self.pas + 1
        if nb < 4 * self.garde + 2:
            self.reste = x
            return []
        tranches = np.lib.stride_tricks.sliding_window_view(x, self.n)[:: self.pas][:nb]
        spectre = np.fft.fft(tranches, self.nfft, axis=1)
        sortie: list[Rafale] = []
        bas = 0 if self.premier else self.garde
        haut = nb - 1 - self.garde
        for ic, idx in enumerate(self.cases):
            p = spectre[:, idx]
            p = p.real.astype(np.float64) ** 2 + p.imag.astype(np.float64) ** 2
            med = np.median(p, axis=1)                                # bruit de la tranche : insensible à une case isolée, suit un brouilleur large
            suite = np.concatenate([self._med[ic], med])
            k = self.lissage
            if len(suite) >= k:                                       # médiane glissante des tranches passées : estimation plus fine au calme
                glisse = np.median(np.lib.stride_tricks.sliding_window_view(suite, k), axis=1)[-nb:]
                if len(glisse) < nb: glisse = np.concatenate([np.full(nb - len(glisse), glisse[0]), glisse])
            else:
                glisse = np.full(nb, np.median(suite))
            self._med[ic] = suite[-(k - 1):] if k > 1 else np.zeros(0)
            bruit = np.maximum(med, glisse)
            rel = p / bruit[:, None]
            forme = np.maximum(1.0, np.median(rel, axis=0))           # une raie fixe du récepteur relève le seuil de sa case
            self.forme[ic] = np.maximum(forme, 0.9 * self.forme[ic] + 0.1 * forme) if not self.premier else forme
            rsb = rel * LN2 / self.forme[ic][None, :]                 # médiane d'une loi exponentielle = ln 2 × moyenne
            self.bruit_db[ic] = 10 * math.log10(float(np.median(bruit)) / LN2 / self.n ** 2 + 1e-30)
            it, ik = np.where(rsb >= self.seuil)
            if len(it) == 0: continue
            # Une rafale donne plusieurs dépassements : tranches voisines (recouvrement), cases voisines, et pour une rafale
            # forte les lobes de la tranche rectangulaire dans tout le canal. On garde les sommets, du plus fort au plus
            # faible, en écartant ce qui est proche en temps d'un sommet déjà gardé et proche en fréquence, ou 6 dB moins fort.
            dt_max = int(math.ceil(self.n / self.pas)) + 1
            dk_max = 2 * (self.nfft // self.n)
            val = rsb[it, ik]
            gardes: dict[int, list[tuple[int, int, float]]] = {}
            for j in np.argsort(-val, kind='stable'):
                t0, k0, v = int(it[j]), int(ik[j]), float(val[j])
                c = t0 // dt_max
                if any(abs(t0 - t1) <= dt_max and (abs(k0 - k1) <= dk_max or v1 >= 4 * v) for q in (c - 1, c, c + 1) for (t1, k1, v1) in gardes.get(q, ())): continue
                gardes.setdefault(c, []).append((t0, k0, v))
                if t0 < bas or t0 > haut: continue                    # trop près d'un bord : vue en entier dans le bloc voisin
                d, sommet = 0.0, 10 * math.log10(p[t0, k0] / self.n ** 2 + 1e-30)
                if 0 < k0 < len(idx) - 1:                             # fréquence et niveau : sommet d'une parabole sur trois cases (en dB)
                    a, b, c3 = (10 * math.log10(p[t0, k0 + q] + 1e-30) for q in (-1, 0, 1))
                    den = a - 2 * b + c3
                    if den < 0:
                        d = max(-0.5, min(0.5, 0.5 * (a - c3) / den))
                        sommet += -0.25 * (a - c3) * d
                f0 = self.freqs[ic][k0] + d * self.fe / self.nfft
                duree = 0.0
                if v >= 25:                                           # durée : largeur à -6 dB, mesurable seulement bien au-dessus du bruit
                    a = b = t0
                    while a > 0 and rsb[a - 1, k0] >= v / 4: a -= 1
                    while b < nb - 1 and rsb[b + 1, k0] >= v / 4: b += 1
                    duree = (b - a + 1) * self.pas / self.fe
                    if duree > 4 * self.rafale_s: continue            # porteuse continue ou longue : pas une rafale de tag
                sortie.append(Rafale(t=(self.debut + t0 * self.pas + self.n / 2) / self.fe, canal=ic, ecart_hz=float(f0 - self.canaux_hz[ic]),
                                     rsb_db=10 * math.log10(v), niveau_db=sommet, duree_ms=1000 * duree))
        avance = (nb - 2 * self.garde) * self.pas
        self.reste = x[avance:].copy()
        self.debut += avance
        self.premier = False
        sortie.sort(key=lambda r: r.t)
        return sortie


@dataclass
class Piste:
    t: float; canal: int; ecart_hz: float; rsb_db: float; niveau_db: float; rafales: int
    def dico(self) -> dict: return {k: (round(v, 3) if isinstance(v, float) else v) for k, v in asdict(self).items()}


class Suivi:
    """Cumul : plusieurs rafales faibles, à la même fréquence et espacées d'un nombre entier de périodes, valent une
    détection sûre. On peut alors baisser le seuil de chaque rafale : quelques décibels de portée en plus.

    L'horloge du tag n'est connue qu'à quelques centaines de millionièmes près : on cherche donc la période réelle
    (une rafale passée et la nouvelle en donnent une), puis on compte les rafales passées qui tombent, à tol_s près,
    sur cette grille. Il en faut il_faut en comptant la nouvelle."""

    def __init__(self, periode_s: float = 0.5, il_faut: int = 6, fenetre_s: float = 6.0, tol_hz: float = 1500.0,
                 tol_s: float = 0.0003, derive_ppm: float = 800.0):
        self.periode, self.il_faut, self.fenetre = periode_s, il_faut, fenetre_s
        self.tol_hz, self.tol_s, self.derive = tol_hz, tol_s, derive_ppm * 1e-6
        self.vues: list[Rafale] = []
        self.dernier: dict[tuple[int, int], float] = {}

    def ajouter(self, r: Rafale) -> Piste | None:
        if self.vues and r.t - self.vues[0].t > self.fenetre:
            self.vues = [v for v in self.vues if r.t - v.t <= self.fenetre]
        proches = [v for v in self.vues if v.canal == r.canal and abs(v.ecart_hz - r.ecart_hz) <= self.tol_hz and r.t - v.t > self.periode / 2]
        self.vues.append(r)
        if len(proches) + 1 < self.il_faut: return None
        dt = np.array([r.t - v.t for v in proches])
        meilleur: np.ndarray | None = None
        for d in dt:                                                 # chaque rafale passée propose une période réelle
            k = round(d / self.periode)
            if k < 1: continue
            per = d / k
            if abs(per / self.periode - 1) > self.derive: continue
            rang = np.round(dt / per)
            bon = (rang >= 1) & (np.abs(dt - rang * per) <= self.tol_s)
            if int(bon.sum()) + 1 < self.il_faut: continue
            _, premier = np.unique(rang[bon], return_index=True)     # une seule rafale par période
            choisis = np.where(bon)[0][premier]
            if meilleur is None or len(choisis) > len(meilleur): meilleur = choisis
        if meilleur is None or len(meilleur) + 1 < self.il_faut: return None
        # La nouvelle rafale doit tomber sur la grille des autres (droite ajustée sur leurs instants), sinon c'est un
        # bruit voisin d'un vrai tag : les vraies rafales l'auraient confirmé à tort.
        rang = np.round(dt[meilleur] / self.periode)
        pente, origine = np.polyfit(rang, dt[meilleur], 1)
        if abs(origine) > self.tol_s or abs(pente / self.periode - 1) > self.derive: return None
        cle = (r.canal, int(round(r.ecart_hz / (2 * self.tol_hz))))
        if r.t - self.dernier.get(cle, -1e9) < self.periode * 0.5: return None
        self.dernier[cle] = r.t
        memes = [r] + [proches[i] for i in meilleur]
        lin = [10 ** (m.niveau_db / 10) for m in memes]
        return Piste(t=r.t, canal=r.canal, ecart_hz=float(np.median([m.ecart_hz for m in memes])),
                     rsb_db=float(np.mean([m.rsb_db for m in memes])), niveau_db=10 * math.log10(sum(lin) / len(lin)), rafales=len(memes))
