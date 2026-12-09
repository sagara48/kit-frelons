"""Refait les couches de cuivre d'une carte en pastilles, pistes et surfaces, sans changer leur image.

Les cartes dessinées par script sortent chaque couche de cuivre en surfaces (G36/G37) : pistes et pastilles y sont
réunies, île par île. Le fabricant ne peut alors ni compenser la gravure des pistes ni ajuster la largeur des pistes à
impédance contrôlée (question de PCBWay du 9 décembre 2026 sur le portatif : « all track layers are solid copper »).

Le programme retrouve dans ces surfaces :
- les pastilles : rectangles de la pâte à braser (le cuivre a la taille de la pâte), ouvertures simples du vernis
  rétrécies de 0,04 mm, cercles des vias autour des perçages, restes rectangulaires ;
- les pistes : un bord droit qui n'est pas celui d'une pastille est le flanc d'une piste. Sa largeur est lue sur
  l'arrondi qui le termine, sinon sur le flanc d'en face. Les deux flancs donnent un trait d'axe, dont le bout est le
  centre de l'arrondi (coude ou bout libre), ou est prolongé jusqu'au droit du centre de la pastille ou jusqu'au
  croisement de la piste voisine ; un trait qui déborderait du cuivre est raccourci ;
- le reste (plans, ponts, bouts carrés laissés par les corrections) : surfaces, élargies de 0,02 mm sous leurs voisins.
Puis il écrit un Gerber ordinaire : surfaces, pastilles (D03), traits à ouverture ronde (D01).
Plans internes : la surface reste une surface, les dégagements ronds deviennent des pastilles en polarité claire.

Contrôle (toujours fait, seul avec --verifier) : les autres fichiers de la carte sont ceux de la version d'origine ;
l'image de chaque couche refaite, relue par gbr.py, est celle d'origine à 1 µm près dans les deux sens (un cercle vrai
dépasse d'une flèche le polygone qui le remplaçait), avec le même nombre d'îles et de trous.

python3 pistes_pastilles.py              ->   refait les couches des cartes de la liste, puis contrôle
python3 pistes_pastilles.py --verifier   ->   contrôle seulement les fichiers du dépôt
Dépendance : shapely. Le résultat écrit dépend de la version de shapely à la dernière décimale ; le contrôle, non.
"""
import collections
import math
import os
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gbr
from shapely.geometry import LineString, MultiPoint, Point, Polygon, box
from shapely.geometry.polygon import orient
from shapely.ops import unary_union
from shapely.prepared import prep
from shapely.strtree import STRtree

M = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))          # dossier materiel/
TAU = 0.0008          # mm : débord admis d'un trait ou d'une pastille hors du cuivre d'origine (cercle vrai contre polygone)
ECART_MAX = 0.001     # mm : écart admis entre l'image d'origine et l'image refaite
WMAX = 1.25           # mm : largeur maximale d'une piste
PAS = 0.0005          # mm : grille de conception supposée ; une valeur n'y est ramenée que si elle en est tout près
VERNIS = 0.04         # mm : débord du vernis autour d'une pastille
SEG = 64              # segments par quart de cercle des formes de calcul

# carte : fichiers d'origine, fichiers refaits, couches externes (cuivre, pâte, vernis), plans internes, perçages métallisés
CARTES = {
    "Portatif V2.1.3": dict(
        source="portatif/gerber_v212/recepteur_v212", sortie="portatif/gerber_v213/recepteur_v213",
        externes=[("F_Cu.gtl", "F_Paste.gtp", "F_Mask.gts"), ("B_Cu.gbl", None, "B_Mask.gbs")],
        plans=["In1_Cu.g2", "In2_Cu.g3"], percages="PTH.drl",
        autres=["B_Mask.gbs", "B_Silkscreen.gbo", "Edge_Cuts.gm1", "F_Mask.gts", "F_Paste.gtp", "F_Silkscreen.gto", "NPTH.drl", "PTH.drl"]),
}


def polys(g):
    if g.is_empty: return []
    if g.geom_type == "Polygon": return [g]
    return [p for q in getattr(g, "geoms", []) for p in polys(q)]


def accroche(v, pas=PAS, tol=1.5e-4):
    """valeur ramenée sur la grille si elle en est à moins de tol, sinon arrondie au nanomètre"""
    g = round(v / pas) * pas
    return round(g, 6) if abs(g - v) < tol else round(v, 6)


# ---------------------------------------------------------------- pastilles
def rectangles_max(p):
    """rectangles maximaux d'un polygone à côtés horizontaux et verticaux ([] s'il ne l'est pas)"""
    c = list(p.exterior.coords)[:-1]
    if p.interiors or any(abs(c[i][0] - c[i - 1][0]) > 1e-9 and abs(c[i][1] - c[i - 1][1]) > 1e-9 for i in range(len(c))): return []
    xs = sorted({round(x, 6) for x, _ in c}); ys = sorted({round(y, 6) for _, y in c})
    if len(xs) > 12 or len(ys) > 12: return []
    dedans = [[p.contains(Point((xs[i] + xs[i + 1]) / 2, (ys[j] + ys[j + 1]) / 2)) for j in range(len(ys) - 1)] for i in range(len(xs) - 1)]
    rects = [(i0, i1, j0, j1) for i0 in range(len(xs) - 1) for i1 in range(i0, len(xs) - 1) for j0 in range(len(ys) - 1) for j1 in range(j0, len(ys) - 1)
             if all(dedans[i][j] for i in range(i0, i1 + 1) for j in range(j0, j1 + 1))]
    maxi = [r for r in rects if not any(s != r and s[0] <= r[0] and s[1] >= r[1] and s[2] <= r[2] and s[3] >= r[3] for s in rects)]
    return [box(xs[a], ys[c0], xs[b + 1], ys[d + 1]) for a, b, c0, d in maxi]


def pastilles_reunies(p, tailles):
    """pastilles d'une surface de pâte qui n'est pas un rectangle : des pastilles qui se touchent ou se recouvrent sont
    sorties en une seule surface. On prend ses rectangles maximaux aux dimensions d'une pastille connue ailleurs sur la
    carte, puis les plus grands des autres tant qu'il reste de la surface à couvrir (jamais de bande de moins de 0,2 mm)."""
    def taille(r): b = r.bounds; return (round(b[2] - b[0], 4), round(b[3] - b[1], 4))
    tous = sorted(rectangles_max(p), key=lambda r: -r.area)
    choisis = [r for r in tous if taille(r) in tailles]
    for r in tous:
        couvert = unary_union(choisis) if choisis else Polygon()
        if p.difference(couvert).area < 1e-9: break
        if r not in choisis and min(taille(r)) >= 0.2 and r.difference(couvert).area > 0.02: choisis.append(r)
    return choisis


def forme_pastille(p, seg=SEG):
    g, x, y, a, b = p[:5]
    return box(x - a / 2, y - b / 2, x + a / 2, y + b / 2) if g == "R" else Point(x, y).buffer(a / 2, seg)


def pastilles(cuivre, pates, vernis):
    """pastilles contenues dans le cuivre : ('R', x, y, largeur, hauteur, origine) ou ('C', x, y, diamètre, 0, origine)"""
    out = []; vus = set(); cub = prep(cuivre.buffer(TAU))

    def ajoute(genre, x, y, a, b, origine):
        p = (genre, round(x, 6), round(y, 6), round(a, 6), round(b, 6), origine); cle = tuple(round(v, 4) for v in p[1:5])
        if cle not in vus and cub.contains(forme_pastille(p)): vus.add(cle); out.append(p)

    def rect(p): b = p.bounds; return len(p.exterior.coords) == 5 and not p.interiors and abs(p.area - (b[2] - b[0]) * (b[3] - b[1])) < 1e-9
    tailles = {(round(p.bounds[2] - p.bounds[0], 4), round(p.bounds[3] - p.bounds[1], 4)) for p in pates if rect(p)}
    for p in pates:                                            # pastilles CMS : la pâte a la taille du cuivre
        for r in ([p] if rect(p) else pastilles_reunies(p, tailles)):
            b = r.bounds; ajoute("R", (b[0] + b[2]) / 2, (b[1] + b[3]) / 2, b[2] - b[0], b[3] - b[1], "pate")
    centres = {(k[0], k[1]) for k in vus}
    for m in vernis:                                           # pastilles sans pâte : ouverture du vernis rétrécie
        b = m.bounds; w, h = b[2] - b[0], b[3] - b[1]; x, y = (b[0] + b[2]) / 2, (b[1] + b[3]) / 2
        if (round(x, 4), round(y, 4)) in centres: continue
        if abs(w - h) < 1e-4 and abs(m.area - math.pi * (w / 2) ** 2) / m.area < 2e-3:
            ajoute("C", accroche(x), accroche(y), accroche(w - 2 * VERNIS), 0, "vernis")
        else:
            r = box(b[0] + VERNIS, b[1] + VERNIS, b[2] - VERNIS, b[3] - VERNIS)
            if r.area > 0 and r.buffer(VERNIS, 16).symmetric_difference(m).area < 1e-4: ajoute("R", x, y, w - 2 * VERNIS, h - 2 * VERNIS, "vernis")
    return out


def vias(iles, cuivre, pads, percages):
    """vias : cercle autour du perçage, du rayon le plus courant lu sur les arrondis centrés sur les perçages du même outil"""
    arcs = collections.defaultdict(list)
    for P in iles:
        for A in Ile(P, []).anneaux:
            for cx, cy, r, _, _, sens in A.arcs:
                if sens > 0: arcs[(round(cx, 3), round(cy, 3))].append(accroche(r))
    deja = {(round(p[1], 3), round(p[2], 3)) for p in pads}
    par_outil = collections.defaultdict(collections.Counter); libres = []; cub = prep(cuivre.buffer(TAU))
    for x, y, d in percages:
        k = (round(x, 3), round(y, 3))
        if k in deja or not cuivre.contains(Point(x, y)): continue
        libres.append((x, y, d))
        for r in arcs.get(k, []):
            if r > d / 2 + 0.02: par_outil[d][r] += 1
    mode = {d: c.most_common(1)[0][0] for d, c in par_outil.items() if c.most_common(1)[0][1] >= 3}
    return [("C", round(x, 6), round(y, 6), round(2 * mode[d], 6), 0, "percage") for x, y, d in libres
            if d in mode and cub.contains(Point(x, y).buffer(mode[d], SEG))]


# ---------------------------------------------------------------- contours : arrondis et bords droits
def cercle_moindres_carres(pts):
    n = len(pts); sx = sum(p[0] for p in pts) / n; sy = sum(p[1] for p in pts) / n
    u = [(p[0] - sx, p[1] - sy) for p in pts]
    suu = sum(a * a for a, b in u); svv = sum(b * b for a, b in u); suv = sum(a * b for a, b in u)
    suuu = sum(a ** 3 for a, b in u); svvv = sum(b ** 3 for a, b in u); suvv = sum(a * b * b for a, b in u); svuu = sum(b * a * a for a, b in u)
    det = suu * svv - suv * suv
    if abs(det) < 1e-30: return None
    uc = (0.5 * (suuu + suvv) * svv - 0.5 * (svvv + svuu) * suv) / det
    vc = (0.5 * (svvv + svuu) * suu - 0.5 * (suuu + suvv) * suv) / det
    cx, cy = uc + sx, vc + sy
    return cx, cy, max(math.hypot(p[0] - cx, p[1] - cy) for p in pts)


def sur_cercle(c, r, p):
    """p est sur le cercle, ou rentré de moins d'une flèche (croisement de deux polygones inscrits dans le même cercle)"""
    return -(0.0016 * r + 4e-6) <= math.hypot(p[0] - c[0], p[1] - c[1]) - r <= 4e-6


class Anneau:
    """contour d'une île, cuivre à gauche : longueur et direction de chaque arête, virage à chaque sommet, arrondis"""

    def __init__(self, coords):
        p = [(float(x), float(y)) for x, y in coords]
        if p[0] == p[-1]: p = p[:-1]
        self.p = p; n = self.n = len(p)
        self.L = [math.dist(p[i], p[(i + 1) % n]) for i in range(n)]
        a = [math.atan2(p[(i + 1) % n][1] - p[i][1], p[(i + 1) % n][0] - p[i][0]) for i in range(n)]
        self.t = [(a[i] - a[i - 1] + math.pi) % (2 * math.pi) - math.pi for i in range(n)]   # virage au sommet i, > 0 : coin saillant
        self.arc = [None] * n                                   # pour chaque arête : numéro de l'arrondi dont elle est une corde
        self.arcs = []                                          # (cx, cy, rayon, première arête, nombre d'arêtes, sens)
        self._chercher_arcs()

    def _chercher_arcs(self):
        """arrondis : suites de sommets à faible virage, sur un même cercle"""
        n = self.n; L = self.L; t = self.t; LC = 0.17
        lisse = [L[j - 1] < LC and L[j] < LC and math.radians(0.02) < abs(t[j]) < math.radians(12.5) for j in range(n)]
        if n >= 12 and all(lisse): self._arc(0, n, ferme=True); return
        if not any(lisse): return
        j0 = next(j for j in range(n) if not lisse[j])
        j = j0 + 1; fin = j0 + n
        while j < fin:
            if not lisse[j % n]: j += 1; continue
            k = j
            while k < fin and lisse[k % n]: k += 1
            if k - j >= 2: self._arc(j - 1, k - j + 1)         # sommets lisses j..k-1 : arêtes (j-1)..(k-1)
            j = k

    def _arc(self, i, k, ferme=False):
        n = self.n
        idx = [(i + q) % n for q in range(k if ferme else k + 1)]
        pts = [self.p[q] for q in idx]; m = len(pts)
        if ferme: lo, hi = 0, m
        else:
            if m < 5: return
            lo, hi = max(1, m // 5), min(m - 1, m - m // 5)     # le milieu de la suite : ses bouts peuvent être des arêtes droites
            if hi - lo < 3: return
        # les sommets du cercle vrai sont ceux de l'enveloppe convexe (les croisements de cordes sont à l'intérieur)
        env = MultiPoint(pts[lo:hi]).convex_hull
        coque = list(env.exterior.coords)[:-1] if env.geom_type == "Polygon" else pts[lo:hi]
        f = cercle_moindres_carres(coque if len(coque) >= 4 else pts[lo:hi])
        if f is None: return
        cx, cy, r = f
        if not (0.04 < r < 3.2) or not all(sur_cercle((cx, cy), r, p) for p in pts[lo:hi]): return
        if not ferme:
            while lo > 0 and sur_cercle((cx, cy), r, pts[lo - 1]): lo -= 1
            while hi < m and sur_cercle((cx, cy), r, pts[hi]): hi += 1
        virage = sum(self.t) if ferme else sum(self.t[idx[q]] for q in range(lo + 1, hi - 1))
        if not ferme and abs(virage) < math.radians(9): return
        num = len(self.arcs)
        self.arcs.append((cx, cy, r, idx[lo], hi - lo - (0 if ferme else 1), 1 if virage > 0 else -1))
        for q in range(lo, hi if ferme else hi - 1): self.arc[idx[q]] = num

    def marquer_rond(self, x, y, r):
        """bords posés sur le cercle d'une pastille ronde ou d'un via (y compris le bout d'une piste de même rayon)"""
        n = self.n; sur = [sur_cercle((x, y), r, p) for p in self.p]
        if not any(sur): return
        if all(sur):
            self.arcs.append((x, y, r, 0, n, 1)); self.arc = [len(self.arcs) - 1] * n; return
        i = next(j for j in range(n) if not sur[j]); fin = i + n
        while i < fin:
            if not sur[i % n]: i += 1; continue
            k = i
            while k < fin and sur[k % n]: k += 1
            if k - i >= 2:                                      # sommets i..k-1 sur le cercle : arêtes i..k-2
                self.arcs.append((x, y, r, i % n, k - i - 1, 1))
                for q in range(i, k - 1): self.arc[q % n] = len(self.arcs) - 1
            i = k


# ---------------------------------------------------------------- pistes d'une île
class Ile:
    def __init__(self, poly, pads):
        self.P = orient(poly, 1.0); self.pads = pads
        self.anneaux = [Anneau(list(self.P.exterior.coords))] + [Anneau(list(r.coords)) for r in self.P.interiors]
        self.segs = []; self.ref = []
        for ia, A in enumerate(self.anneaux):
            for i in range(A.n):
                self.segs.append(LineString([A.p[i], A.p[(i + 1) % A.n]])); self.ref.append((ia, i))
        self.arbre = STRtree(self.segs)
        self.bords_pads = [forme_pastille(p).boundary for p in pads]
        self.arbre_pads = STRtree(self.bords_pads) if pads else None
        self.ronds = [(p[1], p[2], p[3] / 2) for p in pads if p[0] == "C"]
        for A in self.anneaux:
            for x, y, r in self.ronds: A.marquer_rond(x, y, r)
        self._erosion = {}; self.Pbp = prep(self.P.buffer(TAU)); self.arcs_pris = set()

    def trait_tient(self, a, b, w):
        """le trait de largeur w de a à b reste-t-il dans le cuivre, à TAU près ? (son axe reste dans le cuivre érodé)"""
        k = round(w, 6)
        if k not in self._erosion: self._erosion[k] = prep(self.P.buffer(-(w / 2 - TAU), SEG))
        return self._erosion[k].covers(LineString([a, b]) if a != b else Point(a))

    def sur_pastille(self, a, b):
        """l'arête a-b est-elle tout entière sur le contour d'une pastille ?"""
        if not self.arbre_pads: return False
        m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        return any(all(self.bords_pads[k].distance(Point(q)) < 1.5e-6 for q in (a, m, b)) for k in self.arbre_pads.query(LineString([a, b]).buffer(1e-5)))

    def sonde(self, q, n, ia, i):
        """premier bord rencontré en entrant dans le cuivre depuis q selon n : (distance, anneau, arête) ou None"""
        rayon = LineString([(q[0] + n[0] * 2e-5, q[1] + n[1] * 2e-5), (q[0] + n[0] * WMAX, q[1] + n[1] * WMAX)]); mieux = None
        for k in self.arbre.query(rayon):
            if self.ref[k] == (ia, i): continue
            x = rayon.intersection(self.segs[k])
            if x.is_empty: continue
            cs = list(x.coords) if x.geom_type in ("Point", "LineString") else [g.coords[0] for g in x.geoms]
            d = min(math.dist(q, c) for c in cs)
            if mieux is None or d < mieux[0]: mieux = (d, *self.ref[k])
        return mieux

    def candidats(self):
        """pour chaque bord droit qui est le flanc d'une piste : (largeur, C0, C1, bout en C0, bout en C1), C0-C1 sur l'axe ;
        un bout est ('arc', noeud) quand le flanc finit sur l'arrondi de la piste, sinon ('creux', None) ou ('coin', None)"""
        out = []
        for ia, A in enumerate(self.anneaux):
            n = A.n
            for i in range(n):
                if A.arc[i] is not None or A.L[i] < 0.003: continue
                a, b = A.p[i], A.p[(i + 1) % n]
                if self.sur_pastille(a, b): continue
                u = ((b[0] - a[0]) / A.L[i], (b[1] - a[1]) / A.L[i]); nrm = (-u[1], u[0])
                larg = []                                       # distance au flanc d'en face, s'il est parallèle
                for s in (0.5, 0.2, 0.8, 0.04, 0.96):
                    h = self.sonde((a[0] + s * (b[0] - a[0]), a[1] + s * (b[1] - a[1])), nrm, ia, i)
                    if h is None: continue
                    _, ja, j = h; B = self.anneaux[ja]
                    if B.arc[j] is not None or B.L[j] < 0.003: continue
                    c, e = B.p[j], B.p[(j + 1) % B.n]; v = ((e[0] - c[0]) / B.L[j], (e[1] - c[1]) / B.L[j])
                    if abs(u[0] * v[1] - u[1] * v[0]) > 1e-5 + 4e-6 / min(A.L[i], B.L[j]) or u[0] * v[0] + u[1] * v[1] > 0: continue
                    larg.append(((c[0] + e[0]) / 2 - a[0]) * nrm[0] + ((c[1] + e[1]) / 2 - a[1]) * nrm[1])

                def voisin(sommet, arete):                      # arrondi saillant tangent au bout de l'arête : (rayon, numéro)
                    k = A.arc[arete]
                    return (A.arcs[k][2], k) if k is not None and A.arcs[k][5] > 0 and 0 < A.t[sommet] < math.radians(6.5) else None
                v0, v1 = voisin(i, (i - 1) % n), voisin((i + 1) % n, (i + 1) % n)
                if v0 or v1:                                    # l'arrondi donne la demi-largeur ; le flanc d'en face la précise
                    wa = 2 * min(v[0] for v in (v0, v1) if v)
                    proches = [l for l in larg if abs(l - wa) < 3e-3]
                    w = accroche(min(proches)) if proches else accroche(wa, 0.005, 2.5e-3)
                elif larg: w = accroche(min(larg))
                else: continue
                if not (0.05 <= w <= WMAX): continue
                c0 = (a[0] + nrm[0] * w / 2, a[1] + nrm[1] * w / 2); c1 = (b[0] + nrm[0] * w / 2, b[1] + nrm[1] * w / 2)

                def bout(v, sommet, c):
                    if v and abs(v[0] - w / 2) < 2e-3: self.arcs_pris.add((ia, v[1])); return ("arc", c)
                    return ("creux" if A.t[sommet] < -1e-4 else "coin", None)
                out.append((w, c0, c1, bout(v0, i, c0), bout(v1, (i + 1) % n, c1)))
        return out

    def pistes(self):
        """traits [largeur, a, b, bout en a, bout en b] : les flancs alignés de même largeur sont réunis sur leur axe"""
        lignes = []                                             # [largeur, origine, direction, [(t0, t1, bout0, bout1)]]
        for w, c0, c1, b0, b1 in sorted(self.candidats(), key=lambda c: -math.dist(c[1], c[2])):
            for lg in lignes:
                if abs(lg[0] - w) > 2e-6: continue
                o, u = lg[1], lg[2]
                if abs((c0[0] - o[0]) * -u[1] + (c0[1] - o[1]) * u[0]) < 6e-4 and abs((c1[0] - o[0]) * -u[1] + (c1[1] - o[1]) * u[0]) < 6e-4:
                    t0 = (c0[0] - o[0]) * u[0] + (c0[1] - o[1]) * u[1]; t1 = (c1[0] - o[0]) * u[0] + (c1[1] - o[1]) * u[1]
                    lg[3].append((t0, t1, b0, b1) if t0 <= t1 else (t1, t0, b1, b0)); break
            else:
                L = math.dist(c0, c1); lignes.append([w, c0, ((c1[0] - c0[0]) / L, (c1[1] - c0[1]) / L), [(0.0, L, b0, b1)]])
        traits = []
        for w, o, u, ivs in lignes:
            groupes = []
            for t0, t1, b0, b1 in sorted(ivs, key=lambda v: v[0]):
                if groupes and t0 <= groupes[-1][1] + 1e-3:
                    g = groupes[-1]
                    if t1 > g[1] + 1e-6: g[1] = t1; g[3] = b1
                    elif abs(t1 - g[1]) <= 1e-6 and b1[0] == "arc": g[3] = b1
                    if abs(t0 - g[0]) <= 1e-6 and b0[0] == "arc": g[2] = b0
                else: groupes.append([t0, t1, b0, b1])
            for t0, t1, b0, b1 in groupes:
                traits.append([w, b0[1] if b0[0] == "arc" else (o[0] + u[0] * t0, o[1] + u[1] * t0),
                               b1[1] if b1[0] == "arc" else (o[0] + u[0] * t1, o[1] + u[1] * t1), b0[0], b1[0]])
        return traits

    def traits(self):
        """traits définitifs (largeur, a, b) : bouts prolongés jusqu'au noeud naturel, le tout tenu dans le cuivre"""
        bruts = self.pistes(); finals = []
        centres = [(p[1], p[2], max(p[3], p[4]) / 2 if p[0] == "R" else p[3] / 2, forme_pastille(p, 16)) for p in self.pads]
        for ia, A in enumerate(self.anneaux):                   # arrondi sans flanc droit : bout d'une piste cachée sous une pastille
            for k, (cx, cy, r, i0, nk, sens) in enumerate(A.arcs):
                if sens < 0 or (ia, k) in self.arcs_pris: continue
                if any(math.hypot(cx - x, cy - y) < 2e-3 and abs(r - rr) < 2e-3 for x, y, rr in self.ronds): continue
                w = accroche(2 * r, 0.005, 2.5e-3); c = (accroche(cx, PAS, 1.2e-3), accroche(cy, PAS, 1.2e-3))
                m = A.p[(i0 + nk // 2) % A.n]; d = math.dist(m, c)
                if not (0.05 <= w <= WMAX) or d < 1e-9: continue
                for lon in (w / 2, w / 4, 0.02, 0.0):           # court trait qui rentre sous la pastille, à l'opposé de l'arrondi
                    q = (round(c[0] + (c[0] - m[0]) / d * lon, 6), round(c[1] + (c[1] - m[1]) / d * lon, 6))
                    if self.trait_tient(c, q, w): bruts.append([w, c, q, "arc", "arc"]); break

        def propre(p, q, w):
            """coordonnées rondes pour le bout p quand le trait tient encore : grille, sinon micron"""
            g = (accroche(p[0]), accroche(p[1]))
            if g != (round(p[0], 6), round(p[1], 6)) and self.trait_tient(g, q, w): return g
            m = (round(p[0], 3), round(p[1], 3))
            return m if self.trait_tient(m, q, w) else (round(p[0], 6), round(p[1], 6))

        def prolonge(p, q, w, autres):
            """nouveau bout à la place de p (l'autre bout est q) : au droit du centre d'une pastille, ou au croisement d'une autre piste"""
            L = math.dist(p, q)
            if L < 1e-9: return p
            u = ((p[0] - q[0]) / L, (p[1] - q[1]) / L); cands = []
            for cx, cy, portee, forme in centres:
                t = (cx - p[0]) * u[0] + (cy - p[1]) * u[1]; d = abs((cx - p[0]) * -u[1] + (cy - p[1]) * u[0])
                if 1e-6 < t <= portee * 1.5 + w and d <= portee and forme.buffer(w / 2 + 1e-3).contains(Point(p)):
                    cands.append((0 if d < 1e-3 else 1, t, (p[0] + u[0] * t, p[1] + u[1] * t)))
            for w2, a2, b2 in autres:
                L2 = math.dist(a2, b2)
                if L2 < 1e-9: continue
                v = ((b2[0] - a2[0]) / L2, (b2[1] - a2[1]) / L2); den = u[0] * v[1] - u[1] * v[0]
                if abs(den) < 0.05: continue
                t = ((a2[0] - p[0]) * v[1] - (a2[1] - p[1]) * v[0]) / den; s = ((a2[0] - p[0]) * u[1] - (a2[1] - p[1]) * u[0]) / den
                if 1e-6 < t <= (w2 / 2 + w / 2) / abs(den) + 0.01 and -w / 2 - 0.01 <= s <= L2 + w / 2 + 0.01:
                    cands.append((2, t, (p[0] + u[0] * t, p[1] + u[1] * t)))
            for _, t, c in sorted(cands):
                for c2 in ((accroche(c[0]), accroche(c[1])), (round(c[0], 3), round(c[1], 3))):
                    if self.trait_tient(c2, q, w): return c2
            return p

        simples = [(t[0], t[1], t[2]) for t in bruts]
        for k, (w, a, b, ta, tb) in enumerate(bruts):
            autres = simples[:k] + simples[k + 1:]
            a = (accroche(a[0]), accroche(a[1])); b = (accroche(b[0]), accroche(b[1]))
            if abs(a[0] - b[0]) < 4e-4 and a[0] != b[0]:        # trait vertical ou horizontal à une fraction de micron près : redressé
                x = accroche((a[0] + b[0]) / 2, PAS, 4e-4); a = (x, a[1]); b = (x, b[1])
            if abs(a[1] - b[1]) < 4e-4 and a[1] != b[1]:
                y = accroche((a[1] + b[1]) / 2, PAS, 4e-4); a = (a[0], y); b = (b[0], y)
            if not self.trait_tient(a, b, w):                   # un bout déborde (bout carré) : on garde ce qui tient, arrondi rentré
                x = LineString([a, b]).intersection(self.P.buffer(-(w / 2 - TAU), SEG))
                for g in getattr(x, "geoms", [x]):
                    if g.geom_type != "LineString" or g.length < 0.004: continue
                    c = list(g.coords); p0, p1 = c[0], c[-1]; L = math.dist(p0, p1); v = ((p1[0] - p0[0]) / L, (p1[1] - p0[1]) / L)
                    if min(math.dist(p0, a), math.dist(p0, b)) > 1e-6: p0 = (p0[0] + v[0] * TAU, p0[1] + v[1] * TAU)
                    if min(math.dist(p1, a), math.dist(p1, b)) > 1e-6: p1 = (p1[0] - v[0] * TAU, p1[1] - v[1] * TAU)
                    p0 = propre(p0, p1, w); p1 = propre(p1, p0, w)
                    if self.trait_tient(p0, p1, w): finals.append((w, p0, p1))
                continue
            if ta != "arc": a = propre(prolonge(a, b, w, autres), b, w)
            if tb != "arc": b = propre(prolonge(b, a, w, autres), a, w)
            finals.append((w, a, b))
        return [(w, (round(a[0], 6), round(a[1], 6)), (round(b[0], 6), round(b[1], 6))) for w, a, b in finals]


def forme_trait(w, a, b, seg=SEG):
    return (LineString([a, b]) if a != b else Point(a)).buffer(w / 2, seg)


def convertir(iles, pads):
    """pour une couche externe : (pastilles complétées, traits, restes de cuivre qui ne sont ni l'un ni l'autre)"""
    pads = list(pads); arbre = STRtree([Point(p[1], p[2]) for p in pads]) if pads else None
    traits = []; restes = []
    for P in iles:
        Pb = P.buffer(1e-4)
        mes = [pads[k] for k in arbre.query(Pb) if Pb.contains(Point(pads[k][1], pads[k][2]))] if arbre else []
        I = Ile(P, mes); tr = I.traits()
        if mes:                                                 # un trait caché sous des pastilles n'apporte rien
            sous = unary_union([forme_pastille(p) for p in mes]).buffer(TAU); tr = [t for t in tr if not sous.contains(forme_trait(*t))]
        couvert = unary_union([forme_pastille(p) for p in mes] + [forme_trait(*t) for t in tr]) if (mes or tr) else Polygon()
        r = I.P if couvert.is_empty else I.P.difference(couvert.buffer(TAU + 2e-4))
        for g in polys(r.buffer(-0.0006).buffer(0.0006)):       # un liseré de moins de 1,2 µm n'est pas du cuivre à redessiner
            if g.area <= 1e-7: continue
            b = [accroche(v, PAS, 1.2e-3) for v in g.bounds]; env = box(*b)
            if min(b[2] - b[0], b[3] - b[1]) >= 0.2 and env.area - g.area < 2e-4 * env.area + 1e-5 and I.Pbp.covers(env):
                pads.append(("R", round((b[0] + b[2]) / 2, 6), round((b[1] + b[3]) / 2, 6), round(b[2] - b[0], 6), round(b[3] - b[1], 6), "reste"))
            else: restes.append(g)
        traits += tr
    return pads, traits, restes


# ---------------------------------------------------------------- écriture
def co(v): return str(int(round(v * 1e6)))


def contour(coords):
    c = list(coords)
    if c[0] != c[-1]: c.append(c[0])
    return [f"X{co(c[0][0])}Y{co(c[0][1])}D02*"] + [f"X{co(x)}Y{co(y)}D01*" for x, y in c[1:]]


def entete(path):
    L = []
    for l in open(path):
        l = l.strip()
        if l.startswith("%LP") or l.startswith("G"): break
        L.append(l)
    return L


def ecrire(path, tete, commentaire, surfaces, pads, traits, negatifs=()):
    """surfaces : polygones (un trou est écrit en clair juste après sa surface) ; pads : (genre, x, y, a, b, ...) ;
    traits : (largeur, a, b) ; negatifs : formes claires écrites à la fin (plans) : ('C', x, y, diamètre) ou ('S', polygone).
    Ouvertures des traits à partir de D10, des pastilles à partir de D30 : un même diamètre n'a pas le même numéro."""
    L = list(tete) + [f"G04 {commentaire}*", "%LPD*%", "G01*"]; code = {}; n = 10
    for w in sorted({round(t[0], 6) for t in traits}): code[("T", w)] = n; L.append(f"%ADD{n}C,{w:.6f}*%"); n += 1
    n = max(n, 30)
    for g, a, b in sorted({(p[0], round(p[3], 6), round(p[4], 6)) for p in pads} | {("C", round(q[3], 6), 0.0) for q in negatifs if q[0] == "C"}):
        code[(g, a, b)] = n; L.append(f"%ADD{n}C,{a:.6f}*%" if g == "C" else f"%ADD{n}R,{a:.6f}X{b:.6f}*%"); n += 1
    for s in surfaces:
        s = orient(s, 1.0); L += ["G36*"] + contour(s.exterior.coords) + ["G37*"]
        if s.interiors:
            L.append("%LPC*%")
            for i in s.interiors: L += ["G36*"] + contour(i.coords) + ["G37*"]
            L.append("%LPD*%")
    dernier = None

    def choisir(c):
        nonlocal dernier
        if c != dernier: L.append(f"D{c}*"); dernier = c
    for p in sorted(pads, key=lambda p: (p[0], p[3], p[4], p[1], p[2])):
        choisir(code[(p[0], round(p[3], 6), round(p[4], 6))]); L.append(f"X{co(p[1])}Y{co(p[2])}D03*")
    for w, a, b in sorted(traits):
        choisir(code[("T", round(w, 6))]); L += [f"X{co(a[0])}Y{co(a[1])}D02*", f"X{co(b[0])}Y{co(b[1])}D01*"]
    if negatifs:
        L.append("%LPC*%")
        for q in negatifs:
            if q[0] == "C": choisir(code[("C", round(q[3], 6), 0.0)]); L.append(f"X{co(q[1])}Y{co(q[2])}D03*")
            else: L += ["G36*"] + contour(q[1].exterior.coords) + ["G37*"]
        L.append("%LPD*%")
    open(path, "w").write("\n".join(L + ["M02*"]) + "\n")


def couche_externe(ancien, nouveau, pate, vernis, percages):
    iles = gbr.couche(ancien); cuivre = unary_union(iles)
    pads = pastilles(cuivre, gbr.regions(pate) if pate else [], gbr.regions(vernis))
    pads += vias(iles, cuivre, pads, gbr.percages(percages))
    pads, traits, restes = convertir(iles, pads)
    surfaces = []
    for r in restes:                                            # élargies de 0,02 mm sous leurs voisins, sans sortir du cuivre
        for g in polys(r.buffer(0.02, join_style=2).intersection(cuivre)):
            surfaces.append(Polygon(g.exterior, [h for h in g.interiors if not cuivre.covers(Polygon(h))]))
    ecrire(nouveau, entete(ancien), "Same copper image as the previous file: tracks are draws, pads are flashes, other copper is regions", surfaces, pads, traits)


def plan_interne(ancien, nouveau):
    """plan : la surface reste une surface ; un dégagement rond devient une pastille claire si sa flèche tient dans la tolérance"""
    ops = gbr.lire_gerber(ancien)
    assert [p for p, _ in ops] == sorted((p for p, _ in ops), reverse=True), "formes claires avant des formes sombres"
    negatifs = []
    for p, g in ops:
        if p != "C": continue
        c = list(g.exterior.coords)[:-1]; b = g.bounds; cx, cy = (b[0] + b[2]) / 2, (b[1] + b[3]) / 2
        rs = [math.hypot(x - cx, y - cy) for x, y in c]
        if len(c) >= 32 and max(rs) - min(rs) < 3e-6 and not g.interiors and accroche(max(rs)) * (1 - math.cos(math.pi / len(c))) <= 0.0007:
            negatifs.append(("C", accroche(cx), accroche(cy), round(2 * accroche(max(rs)), 6)))
        else: negatifs.append(("S", g))
    ecrire(nouveau, entete(ancien), "Same copper image as the previous file: round clearances are flashes in clear polarity", [g for p, g in ops if p == "D"], [], [], negatifs)


# ---------------------------------------------------------------- contrôle
def ecart(A, B):
    """plus petit t (mm) de la liste tel que A tient dans B grossi de t et B dans A grossi de t ; None au-delà"""
    for t in (0.0001, 0.0002, 0.0003, 0.0005, 0.0007, 0.001, 0.002, 0.005, 0.02, 0.1):
        if B.buffer(t, 32).covers(A) and A.buffer(t, 32).covers(B): return t
    return None


def contenu(path):
    """nombre de surfaces, de pastilles et de traits écrits dans un fichier Gerber"""
    n = collections.Counter(); dans = False
    for l in open(path):
        l = l.strip()
        if l == "G36*": dans = True; n["surfaces"] += 1
        elif l == "G37*": dans = False
        elif not dans and l.endswith("D03*"): n["pastilles"] += 1
        elif not dans and l.endswith("D01*"): n["traits"] += 1
    return n


def faire(nom):
    c = CARTES[nom]; src = os.path.join(M, c["source"]); dst = os.path.join(M, c["sortie"])
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    for f in c["autres"]: shutil.copyfile(f"{src}-{f}", f"{dst}-{f}")
    for cu, pate, vernis in c["externes"]:
        couche_externe(f"{src}-{cu}", f"{dst}-{cu}", f"{src}-{pate}" if pate else None, f"{src}-{vernis}", f"{src}-{c['percages']}")
    for cu in c["plans"]: plan_interne(f"{src}-{cu}", f"{dst}-{cu}")


def verifier(nom):
    c = CARTES[nom]; src = os.path.join(M, c["source"]); dst = os.path.join(M, c["sortie"]); lignes = []
    attendus = sorted(os.path.basename(dst) + "-" + f for f in c["autres"] + [e[0] for e in c["externes"]] + c["plans"])
    assert sorted(os.listdir(os.path.dirname(dst))) == attendus, (nom, sorted(os.listdir(os.path.dirname(dst))))
    for f in c["autres"]:
        assert open(f"{src}-{f}", "rb").read() == open(f"{dst}-{f}", "rb").read(), f"{nom} : {f} diffère du fichier d'origine"
    for cu in [e[0] for e in c["externes"]] + c["plans"]:
        A = unary_union(gbr.couche(f"{src}-{cu}")); B = unary_union(gbr.couche(f"{dst}-{cu}"))
        t = ecart(A, B); n = contenu(f"{dst}-{cu}"); externe = cu not in c["plans"]
        iles = (len(polys(A)), len(polys(B))); trous = (sum(len(p.interiors) for p in polys(A)), sum(len(p.interiors) for p in polys(B)))
        assert t is not None and t <= ECART_MAX, f"{nom} {cu} : image différente de l'origine (écart {t} mm)"
        assert iles[0] == iles[1] and trous[0] == trous[1], f"{nom} {cu} : îles ou trous en nombre différent {iles} {trous}"
        assert not contenu(f"{src}-{cu}")["pastilles"] and n["pastilles"] and (n["traits"] or not externe), f"{nom} {cu} : contenu inattendu {dict(n)}"
        ops = gbr.lire_gerber(f"{dst}-{cu}")[:n["surfaces"]]      # les surfaces sont écrites en premier, chacune suivie de ses trous
        surf = (unary_union([g for p, g in ops if p == "D"]).area - sum(g.area for p, g in ops if p == "C")) if ops else 0.0
        lignes.append(f"  {cu:10s} {n['surfaces']:3d} surfaces, {n['pastilles']:3d} pastilles, {n['traits']:3d} traits ; image d'origine à {t * 1000:.1f} µm près ; "
                      f"{iles[1]} îles, {trous[1]} trous" + (f" ; {100 * surf / B.area:.0f} % du cuivre en surfaces" if externe else ""))
    print(f"{nom} : {len(c['autres'])} autres fichiers identiques à l'origine ; cuivre refait :")
    print("\n".join(lignes))


if __name__ == "__main__":
    for nom in CARTES:
        if "--verifier" not in sys.argv[1:]: faire(nom)
        verifier(nom)
