"""Controle des brochages a partir des Gerber envoyes au fabricant (pas d'outil de CAO).

Pour chaque composant a plusieurs broches : on prend les ouvertures de vernis autour de sa position (fichier de
placement), on y applique les 8 orientations possibles (4 rotations, 4 miroirs) du brochage officiel (vue de dessus
de la fiche technique), et on garde celles qui respectent le cablage attendu (masse, 3,3 V, liaisons avec les autres
composants). Une empreinte juste n'est compatible qu'avec des rotations ; une empreinte en miroir (erreur du tag
V4.1) ne l'est qu'avec des miroirs.

Les composants poses sur la face arriere sont vus par dessous : leur vue de dessus est retournee avant le test.
"""
import sys, os, csv, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import nets, gbr
from shapely.geometry import Point, box

# ---------------- modeles (vue de dessus, mm, x vers la droite, y vers le haut) ----------------
def dual(n, pas, demi, ep=None):
    """boitier a 2 rangees, broche 1 en bas a gauche, numerotation dans le sens trigo (1..n/2 en bas G->D)."""
    m = n // 2; P = {}
    for k in range(m):
        x = (k - (m - 1) / 2) * pas
        P[k + 1] = (x, -demi); P[n - k] = (x, demi)
    if ep: P["EP"] = (0.0, 0.0)
    return P

def quad(par_cote, pas, demi):
    """boitier a 4 cotes (LGA/QFN sans plot central), broche 1 en haut du cote gauche, sens trigo."""
    P = {}; n = 0
    off = [(k - (par_cote - 1) / 2) * pas for k in range(par_cote)]
    for o in reversed(off): n += 1; P[n] = (-demi, o)          # gauche, haut -> bas
    for o in off: n += 1; P[n] = (o, -demi)                    # bas, gauche -> droite
    for o in off: n += 1; P[n] = (demi, o)                     # droite, bas -> haut
    for o in reversed(off): n += 1; P[n] = (o, demi)           # haut, droite -> gauche
    return P

SOT23 = {1: (-0.95, -1.05), 2: (0.95, -1.05), 3: (0.0, 1.05)}
SOT235 = {1: (-0.95, -1.3), 2: (0.0, -1.3), 3: (0.95, -1.3), 4: (0.95, 1.3), 5: (-0.95, 1.3)}
SOT236 = dual(6, 0.95, 1.3)
SC706 = dual(6, 0.65, 1.0)
SOIC8 = dual(8, 1.27, 2.7)
TSSOP8 = dual(8, 0.65, 2.85)
DFN8_2x2 = dual(8, 0.5, 0.95, ep=True)

def dfn6_15():
    # SKY65405-21 : 1-3 a gauche de haut en bas, 4-6 a droite de bas en haut (sens trigo), plot central
    P = {1: (-0.7, 0.5), 2: (-0.7, 0.0), 3: (-0.7, -0.5), 4: (0.7, -0.5), 5: (0.7, 0.0), 6: (0.7, 0.5), "EP": (0.0, 0.0)}
    return P

def e73():
    """E73-2G4M08S1C : manuel Ebyte, vue de dessus (dessin 'Top pad'), extremite antenne/IPEX en bas.
    Droite : 1 (bas) .. 10 (haut) ; haut : 11 (droite) .. 25 (gauche) ; gauche : 26 (haut) .. 43 (bas) ;
    pastilles interieures (dessous) : 12..24 sous la rangee du haut, 28..42 le long du cote gauche."""
    E = {}
    for k in range(8):  E[11 + 2 * k] = (13 - (2.06 + 1.27 * k), 17.6)
    for k in range(7):  E[12 + 2 * k] = (13 - (2.69 + 1.27 * k), 15.9)
    for k in range(10): E[[26, 27, 29, 31, 33, 35, 37, 39, 41, 43][k]] = (0.4, 18 - (2.60 + 1.27 * k))
    for k in range(8):  E[28 + 2 * k] = (2.1, 18 - (4.505 + 1.27 * k))
    for k in range(10): E[10 - k] = (12.6, 18 - (2.60 + 1.27 * k))
    return {n: (x - 6.5, y - 9.0) for n, (x, y) in E.items()}

def e22():
    """E22-900M22S : manuel Ebyte v1.3, vue de dessus. Droite 1 (bas) .. 11 (haut), gauche 12 (haut) .. 22 (bas), IPEX en bas a gauche."""
    Y = {1: -9.0, 2: -7.73, 3: -6.46, 4: -0.89, 5: 0.38, 6: 1.65, 7: 2.92, 8: 4.19, 9: 5.46, 10: 6.73, 11: 8.0}
    P = {n: (7.0, y) for n, y in Y.items()}
    P.update({23 - n: (-7.0, y) for n, y in Y.items()})
    return P

def lcc18():
    """ATGM336H (LCC-18, 9,7 x 10,1) : 1..9 d'un cote, 10..18 de l'autre, sens trigo, pas 1,1."""
    P = {}
    for k in range(9):
        y = (4 - k) * 1.1
        P[k + 1] = (-4.85, y); P[18 - k] = (4.85, y)
    return P

MODELES = {"SOT23": SOT23, "SOT235": SOT235, "SOT236": SOT236, "SC706": SC706, "SOIC8": SOIC8, "TSSOP8": TSSOP8,
           "ESOP8": dual(8, 1.27, 2.7, ep=True), "SOIC8W": dual(8, 1.27, 3.05), "TSSOP20": dual(20, 0.65, 2.9),
           # connecteur Cortex 2 x 5 au pas de 1,27 (vue de dessus) : 1 3 5 7 9 en haut, 2 4 6 8 10 en dessous
           "CORTEX10": {k: ((((k - 1) // 2) - 2) * 1.27, 1.6 if k % 2 else -1.6) for k in range(1, 11)}, "DFN8": DFN8_2x2, "DFN6": dfn6_15(), "LGA12": {1: (-0.76, 0.75), 2: (-0.76, 0.25), 3: (-0.76, -0.25), 4: (-0.76, -0.75), 5: (-0.25, -0.76), 6: (0.25, -0.76),
                     7: (0.76, -0.75), 8: (0.76, -0.25), 9: (0.76, 0.25), 10: (0.76, 0.75), 11: (0.25, 0.76), 12: (-0.25, 0.76)},
           "E73": e73(), "E22": e22(), "LCC18": lcc18()}

ISOS = [("rotation 0", lambda x, y: (x, y), False), ("rotation 90", lambda x, y: (-y, x), False),
        ("rotation 180", lambda x, y: (-x, -y), False), ("rotation 270", lambda x, y: (y, -x), False),
        ("miroir", lambda x, y: (-x, y), True), ("miroir + rotation 90", lambda x, y: (-y, -x), True),
        ("miroir + rotation 180", lambda x, y: (x, -y), True), ("miroir + rotation 270", lambda x, y: (y, x), True)]

class Carte:
    def __init__(self, base, cpl):
        self.base = base
        self.L, self.ile, self.uf, self.holes = nets.analyser(base)
        self.cpl = {}
        for r in csv.DictReader(open(cpl)):
            self.cpl[r["Designator"]] = (float(r["Mid X"].replace("mm", "")), float(r["Mid Y"].replace("mm", "")),
                                         r["Layer"].lower().startswith("b"), float(r["Rotation"]))
        self.pads = {False: [], True: []}
        for bas, f, cu in ((False, "F_Mask.gts", "F"), (True, "B_Mask.gbs", "B")):
            for g in gbr.regions(f"{base}-{f}"):
                c = g.representative_point()
                i = self.ile(cu, c.x, c.y)
                self.pads[bas].append((g.centroid.x, g.centroid.y, g, self.uf.f(i) if i else ("seul", round(c.x, 2), round(c.y, 2))))
        if "I1" in self.L:
            self.GND = self.uf.f(("I1", max(range(len(self.L["I1"])), key=lambda i: self.L["I1"][i].area)))
            self.V33 = self.uf.f(("I2", max(range(len(self.L["I2"])), key=lambda i: self.L["I2"][i].area))) if "I2" in self.L else None
        else:
            self.GND = self.uf.f(("F", max(range(len(self.L["F"])), key=lambda i: self.L["F"][i].area))); self.V33 = None
        self.resolu = {}                                   # (ref, broche) -> groupe
        self.rapport = []

    def groupe(self, ref, pin): return self.resolu.get((ref, pin))

    def masse_par(self, ref):
        """cartes sans plan de masse : la masse est le signal de la pastille du composant ref (une seule pastille)"""
        x0, y0, bas, _ = self.cpl[ref]
        q = min(self.pads[bas], key=lambda q: (q[0] - x0) ** 2 + (q[1] - y0) ** 2)
        self.GND = q[3]

    def proprio(self, bas, q):
        """composant dont le point de placement est le plus proche de la pastille (approximation)"""
        return min((r for r, v in self.cpl.items() if v[2] == bas), key=lambda r: math.hypot(self.cpl[r][0] - q[0], self.cpl[r][1] - q[1]), default="(trou)")

    def controler(self, ref, modele, contraintes, tol=0.3, nom=""):
        x0, y0, bas, rot_cpl = self.cpl[ref]
        M = MODELES[modele] if isinstance(modele, str) else modele
        M = {k: v for k, v in M.items() if k not in contraintes.get("absent", [])}
        if bas: M = {k: (-x, y) for k, (x, y) in M.items()}        # vu par dessous
        ext = max(max(abs(x), abs(y)) for x, y in M.values()) + 1.5
        cand = [q for q in self.pads[bas] if abs(q[0] - x0) < ext and abs(q[1] - y0) < ext]
        bons = []
        for nom_iso, f, miroir in ISOS:
            P = {k: f(*v) for k, v in M.items()}
            # recalage : centre du modele sur le centre des pastilles retenues (le point du fichier de placement
            # peut etre decale) ; on essaie le point de placement puis le centre de l'ensemble apparie
            for essai in range(2):
                if essai == 0: cx, cy = x0, y0
                else:
                    if not sel: break
                    cx = x0 + sum(q[0] - (x0 + P[k][0]) for k, q in sel.items()) / len(sel)
                    cy = y0 + sum(q[1] - (y0 + P[k][1]) for k, q in sel.items()) / len(sel)
                sel = {}
                for k, (px, py) in P.items():
                    pt = Point(cx + px, cy + py)
                    dedans = [q for q in cand if q[2].contains(pt)]
                    best = min(dedans or cand, key=lambda q: (q[0] - cx - px) ** 2 + (q[1] - cy - py) ** 2, default=None)
                    if best and (dedans or math.hypot(best[0] - cx - px, best[1] - cy - py) < tol):
                        sel[k] = best
            if len(sel) != len(P) or len({id(q) for q in sel.values()}) != len(P): continue
            G = {k: q[3] for k, q in sel.items()}
            ok, why = self._evaluer(G, contraintes)
            if ok: bons.append((nom_iso, miroir, G))
        rots = [b for b in bons if not b[1]]; mirs = [b for b in bons if b[1]]
        if rots and not mirs: etat = "OK"
        elif mirs and not rots: etat = "MIROIR"
        elif rots and mirs: etat = "AMBIGU"
        else: etat = "INCOMPATIBLE"
        if rots and (len({tuple(sorted(map(str, b[2].items()))) for b in rots}) == 1):
            for k, g in rots[0][2].items(): self.resolu[(ref, k)] = g
        self.rapport.append((ref, nom or (modele if isinstance(modele, str) else "?"), etat, [b[0] for b in bons], rot_cpl, bas))
        return etat

    def _evaluer(self, G, C):
        def g(spec):
            if isinstance(spec, tuple): return self.groupe(*spec)
            if spec == "GND": return self.GND
            if spec == "3V3": return self.V33 if self.V33 is not None else self.groupe("U1", 19)
            return G.get(spec)
        for a, b in C.get("egal", []):
            ga, gb = g(a), g(b)
            if ga is None or gb is None or ga != gb: return False, (a, b)
        for a, b in C.get("diff", []):
            ga, gb = g(a), g(b)
            if ga is None or gb is None or ga == gb: return False, ("diff", a, b)
        for a, ref in C.get("touche", []):                 # la broche rejoint une broche du composant ref
            if G.get(a) not in {gr for (r, k), gr in self.resolu.items() if r == ref}: return False, ("touche", a, ref)
        for a, ref in C.get("vers", []):                   # la broche rejoint une pastille du composant ref
            if not any(self.proprio(b, q) == ref for b in (False, True) for q in self.pads[b] if q[3] == G.get(a)): return False, ("vers", a, ref)
        for a in C.get("seul", []):                        # broche non reliee (NC)
            if not (isinstance(G[a], tuple) and G[a][0] == "seul") and sum(1 for qs in self.pads.values() for q in qs if q[3] == G[a]) > 1:
                return False, ("seul", a)
        return True, None

    def afficher(self):
        w = 0
        for ref, nom, etat, isos, rot, bas in self.rapport:
            print(f"  {ref:5s} {nom:16s} {'dessous' if bas else 'dessus ':7s} {etat:12s} {', '.join(isos)}")
            w += etat != "OK"
        return w
