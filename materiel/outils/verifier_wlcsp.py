"""Controle d'une empreinte nRF52820 WLCSP-44 a partir du Gerber (ouvertures du vernis, face dessus).

Usage : python3 verifier_wlcsp.py <F_Mask.gts> <x_centre> <y_centre> [<x> <y> ...]
Pour chaque centre, retrouve les 44 ouvertures au pas de 0,35 mm et compare le motif des 5 billes
absentes (B1, B2, C3, D1, D2) a la vue de dessus Nordic (PS v1.5, figure 150 : A1 en haut a gauche,
colonnes 1..7 vers la droite, rangees A..G vers le bas). Une empreinte correcte est une ROTATION de
cette vue ; une SYMETRIE (miroir) rend la pose impossible (erreur de la V4.1).
Code de sortie 0 si toutes les empreintes sont correctes.
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gbr import regions

PAS = 0.35
ABSENTES = {"B1", "B2", "C3", "D1", "D2"}
ROWS = "ABCDEFG"

def vue_dessus():
    """bille -> (i, j) : colonne vers la droite, ligne vers le HAUT (repere carte), A1 en haut a gauche."""
    return {f"{r}{c}": (c - 4, 4 - (ROWS.index(r) + 1)) for r in ROWS for c in range(1, 8)}

def transformations():
    """8 isometries du carre : (nom, f, miroir)."""
    rots = [("0", lambda i, j: (i, j)), ("90", lambda i, j: (-j, i)), ("180", lambda i, j: (-i, -j)), ("270", lambda i, j: (j, -i))]
    out = [(f"rotation {n} (sens trigo)", f, False) for n, f in rots]
    out += [(f"miroir puis rotation {n}", (lambda f: lambda i, j: f(-i, j))(f), True) for n, f in rots]
    return out

def controler(mask, cx, cy):
    pts = set()
    for g in regions(mask):
        c = g.centroid
        if abs(c.x - cx) < 1.3 and abs(c.y - cy) < 1.3 and g.area < 0.2:
            i, j = round((c.x - cx) / PAS), round((c.y - cy) / PAS)
            if abs(c.x - cx - i * PAS) < 0.03 and abs(c.y - cy - j * PAS) < 0.03:
                pts.add((i, j))
    vd = vue_dessus()
    attendu_absent = {vd[b] for b in ABSENTES}
    trous = {(i, j) for i in range(-3, 4) for j in range(-3, 4)} - pts
    res = []
    for nom, f, miroir in transformations():
        if {f(*q) for q in attendu_absent} == trous and len(pts) == 44:
            res.append((nom, miroir, f))
    return pts, trous, res

if __name__ == "__main__":
    mask = sys.argv[1]
    vals = list(map(float, sys.argv[2:]))
    ok = True
    for cx, cy in zip(vals[::2], vals[1::2]):
        pts, trous, res = controler(mask, cx, cy)
        if not res:
            print(f"({cx}, {cy}) : {len(pts)} ouvertures, motif inconnu, trous {sorted(trous)} -> ECHEC"); ok = False; continue
        nom, miroir, f = res[0]
        vd = vue_dessus(); a1 = f(*vd["A1"])
        print(f"({cx}, {cy}) : 44 ouvertures, {nom}, bille A1 en ({cx + a1[0] * PAS:.2f}, {cy + a1[1] * PAS:.2f})"
              + (" -> ECHEC : empreinte en miroir, puce impossible a poser" if miroir else " -> OK"))
        ok &= not miroir
    sys.exit(0 if ok else 1)
