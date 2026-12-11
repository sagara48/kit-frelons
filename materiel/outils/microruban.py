#!/usr/bin/env python3
"""Impedance d'une piste en microruban sous vernis, pour relire la fiche d'empilage et d'impedance d'un fabricant.

Deux calculs independants :
- `hammerstad` : formules de Hammerstad et Jensen (1980), piste rectangulaire sans vernis ;
- `champ` : calcul quasi statique du champ (volumes finis sur une grille a pas variable, demi-structure), avec la
  piste en trapeze et le vernis ; capacite avec et sans dielectriques -> Z0 = 376,73 / racine(C x C0). Le resultat
  est celui de la plus fine de deux grilles (pas de 1 um pres de la piste), l'ecart entre les deux est affiche.

Dimensions en mm. Usage :
    python3 microruban.py                      # empilage PCBWay du portatif (W1173826AS3FR7) et du toit chef (W1173826AS3FR13)
    python3 microruban.py --verifier           # meme calcul, erreur si le resultat s'ecarte des valeurs attendues
    python3 microruban.py H ER W1 [W2 T C1 C2 CER]
"""
import math, sys
import numpy as np
from scipy.sparse import coo_matrix, csr_matrix
from scipy.sparse.linalg import spsolve

ETA0 = 376.730313668


def hammerstad(w, h, er, t=0.0):
    """(Z0, permittivite effective) d'un microruban sans vernis, piste de largeur w et d'epaisseur t"""
    def z01(u):
        f = 6 + (2 * math.pi - 6) * math.exp(-(30.666 / u) ** 0.7528)
        return ETA0 / (2 * math.pi) * math.log(f / u + math.sqrt(1 + (2 / u) ** 2))
    def ee(u, er):
        a = 1 + math.log((u ** 4 + (u / 52) ** 2) / (u ** 4 + 0.432)) / 49 + math.log(1 + (u / 18.1) ** 3) / 18.7
        b = 0.564 * ((er - 0.9) / (er + 3)) ** 0.053
        return (er + 1) / 2 + (er - 1) / 2 * (1 + 10 / u) ** (-a * b)
    u = w / h
    if t <= 0: return z01(u) / math.sqrt(ee(u, er)), ee(u, er)
    th = t / h
    du1 = th / math.pi * math.log(1 + 4 * math.e / (th * (1 / math.tanh(math.sqrt(6.517 * u))) ** 2))
    dur = 0.5 * (1 + 1 / math.cosh(math.sqrt(er - 1))) * du1
    u1, ur = u + du1, u + dur
    e = ee(ur, er) * (z01(u1) / z01(ur)) ** 2
    return z01(ur) / math.sqrt(ee(ur, er)), e


def _grille(points, pas, croissance=0.10, pas_max=0.12):
    """noeuds entre des points obliges : pas fin pres de chaque point, qui grandit avec la distance"""
    pts = sorted(set(round(p, 9) for p in points)); out = [pts[0]]
    for a, b in zip(pts, pts[1:]):
        g, d = [a], [b]
        while True:
            x = g[-1]; s = min(pas + croissance * (x - a), pas_max)
            y = d[-1]; s2 = min(pas + croissance * (b - y), pas_max)
            if (y - s2) - (x + s) <= 0: break
            g.append(x + s); d.append(y - s2)
        reste = d[-1] - g[-1]                      # dernier intervalle, coupe en deux s'il est trop grand
        milieu = [g[-1] + reste / 2] if reste > 1.5 * min(pas + croissance * (g[-1] - a), pas_max) else []
        out += g[1:] + milieu + d[::-1]
    return np.array(sorted(set(round(v, 9) for v in out)))


def champ(w1, h, er, w2=None, t=0.0, c1=0.0, c2=0.0, cer=1.0, pas=0.002, loin=30.0, detail=False):
    """(Z0, permittivite effective) : piste en trapeze (w1 en bas, w2 en haut, epaisseur t) sur un dielectrique
    d'epaisseur h et de permittivite er, plan de masse dessous ; vernis de permittivite cer, epais de c1 sur le
    dielectrique et sur les flancs de la piste, de c2 sur la piste."""
    w2 = w1 if w2 is None else w2
    X = w1 / 2 + loin * h; Y = h + t + loin * h
    xs = _grille([0, w2 / 2, w1 / 2, w1 / 2 + c1, X] + ([w2 / 2 - 0.02] if w2 > 0.06 else []), pas)
    ys = _grille([0, h, h + c1, h + t, h + t + c2, Y], pas)
    nx, ny = len(xs), len(ys)
    dx, dy = np.diff(xs), np.diff(ys)
    xc, yc = (xs[:-1] + xs[1:]) / 2, (ys[:-1] + ys[1:]) / 2
    XC, YC = np.meshgrid(xc, yc, indexing="ij")
    demi = lambda y: w1 / 2 + (w2 - w1) / 2 * np.clip((y - h) / t, 0, 1) if t > 0 else w1 / 2 + 0 * y

    def resoudre(avec):
        eps = np.ones((nx - 1, ny - 1))
        if avec:
            eps[YC < h] = er
            if c1 > 0 or c2 > 0:
                sur_sub = (YC > h) & (YC < h + c1)                                     # couche sur le dielectrique
                flanc = (YC > h) & (YC < h + t + c2) & (XC < demi(YC) + c1)            # flancs et dessus de la piste
                eps[sur_sub | flanc] = cer
        # conductances des aretes (demi-cellules de part et d'autre)
        gx = np.zeros((nx - 1, ny))            # arete (i,j)-(i+1,j)
        gx[:, 1:] += eps * (dy / 2)[None, :] / dx[:, None]
        gx[:, :-1] += eps * (dy / 2)[None, :] / dx[:, None]
        gy = np.zeros((nx, ny - 1))            # arete (i,j)-(i,j+1)
        gy[1:, :] += eps * (dx / 2)[:, None] / dy[None, :]
        gy[:-1, :] += eps * (dx / 2)[:, None] / dy[None, :]
        idx = np.arange(nx * ny).reshape(nx, ny)
        XN, YN = np.meshgrid(xs, ys, indexing="ij")
        if t > 0: piste = (YN >= h - 1e-9) & (YN <= h + t + 1e-9) & (XN <= demi(YN) + 1e-9)
        else: piste = (np.abs(YN - h) < 1e-9) & (XN <= w1 / 2 + 1e-9)
        fixe = piste | (YN <= 1e-12) | (XN >= X - 1e-12) | (YN >= Y - 1e-12)
        V = np.where(piste, 1.0, 0.0)
        a = np.concatenate([idx[:-1, :].ravel(), idx[:, :-1].ravel()])
        b = np.concatenate([idx[1:, :].ravel(), idx[:, 1:].ravel()])
        g = np.concatenate([gx.ravel(), gy.ravel()])
        n = nx * ny
        Lm = coo_matrix((np.concatenate([g, g, -g, -g]), (np.concatenate([a, b, a, b]), np.concatenate([a, b, b, a]))), shape=(n, n)).tocsr()
        libre = ~fixe.ravel()
        v = V.ravel().copy()
        A = Lm[libre][:, libre]; rhs = -Lm[libre][:, ~libre] @ v[~libre]
        v[libre] = spsolve(A.tocsc(), rhs)
        return 2 * float(np.sum(g * (v[a] - v[b]) ** 2))          # capacite / eps0, structure entiere
    C, C0 = resoudre(True), resoudre(False)
    z, e = ETA0 / math.sqrt(C * C0), C / C0
    return (z, e, nx * ny) if detail else (z, e)


def champ_fin(*a, pas=0.002, **k):
    """meme calcul sur deux grilles (pas, puis pas / 2), bords deux fois plus loin : (Z0 de la grille fine,
    permittivite effective, ecart entre les deux grilles)"""
    k.setdefault("loin", 60.0)
    z1, e1 = champ(*a, pas=pas, **k); z2, e2 = champ(*a, pas=pas / 2, **k)
    return z2, e2, abs(z2 - z1)


MIL = 0.0254
PORTATIF = dict(h=7.487 * MIL, er=4.74, t=1.4 * MIL, c1=0.8 * MIL, c2=0.6 * MIL, cer=4.2)    # fiche PCBWay du 10 decembre 2026
# Toit chef (W1173826AS3FR13, fiche du 11 decembre 2026) : piste du dessous (L4) au-dessus de L3, 13,78 mil ramenes a
# 12 mil (11,5 en haut), 49,4 ohms annonces. Les cotes de la fiche sont celles du portatif, sur l'autre face.
TOIT_CHEF = dict(h=7.487 * MIL, er=4.74, t=1.4 * MIL, c1=0.8 * MIL, c2=0.6 * MIL, cer=4.2)

if __name__ == "__main__":
    if len(sys.argv) >= 4 and "--verifier" not in sys.argv:
        v = [float(x) for x in sys.argv[1:]]
        h, er, w1 = v[:3]; w2 = v[3] if len(v) > 3 else w1; t = v[4] if len(v) > 4 else 0.0
        c1 = v[5] if len(v) > 5 else 0.0; c2 = v[6] if len(v) > 6 else 0.0; cer = v[7] if len(v) > 7 else 1.0
        z, e, d = champ_fin(w1, h, er, w2=w2, t=t, c1=c1, c2=c2, cer=cer)
        print(f"champ : {z:.2f} ohm (permittivite effective {e:.2f}, ecart entre les deux grilles {d:.2f} ohm)")
        zh, eh = hammerstad((w1 + w2) / 2, h, er, t)
        print(f"Hammerstad et Jensen, sans vernis : {zh:.1f} ohm ({eh:.2f})")
        sys.exit(0)
    p = PORTATIF; ok = True
    print("Controle du calcul : microruban sans vernis, piste rectangulaire de 0,3048 mm, epaisseur 0,0356 mm")
    z, e, d = champ_fin(0.3048, p["h"], p["er"], t=p["t"])
    zh, eh = hammerstad(0.3048, p["h"], p["er"], p["t"])
    print(f"   champ {z:.2f} ohm ({e:.3f}) ; Hammerstad et Jensen {zh:.2f} ohm ({eh:.3f}) ; ecart {100 * (z - zh) / zh:+.1f} %")
    ok &= abs(z - zh) / zh < 0.005
    print("Empilage PCBWay du portatif : preimpregne 7628 de 0,1902 mm (4,74), cuivre 0,0356 mm, vernis 0,020 / 0,015 mm (4,2)")
    for nom, w1, w2, attendu in (("0,3048 mm (12 mil, largeur ajustee par PCBWay ; 11,5 mil en haut)", 12 * MIL, 11.5 * MIL, 49.4),
                                 ("0,35 mm (largeur dessinee ; 0,337 mm en haut)", 0.35, 0.35 - 0.5 * MIL, 45.9)):
        z, e, d = champ_fin(w1, p["h"], p["er"], w2=w2, t=p["t"], c1=p["c1"], c2=p["c2"], cer=p["cer"])
        zs, es, _ = champ_fin(w1, p["h"], p["er"], w2=w2, t=p["t"])
        print(f"   piste de {nom} : {z:.2f} ohm sous vernis ({e:.2f}), {zs:.2f} ohm sans vernis ; ecart entre les deux grilles {d:.2f} ohm")
        ok &= abs(z - attendu) < 0.3
    zd, ed = hammerstad(0.35, 0.21, p["er"], 0.035)
    print(f"Hypothese du dessin : 0,35 mm sur un preimpregne de 0,21 mm, sans vernis : {zd:.1f} ohm")
    print("Fiche de PCBWay : 49,4 ohm pour 0,3048 mm." + ("" if ok else "  ECART avec les valeurs attendues."))
    if TOIT_CHEF == PORTATIF:
        print("Toit chef (W1173826AS3FR13) : memes cotes sur la fiche, pour la piste du dessous au-dessus de L3 : meme resultat, "
              "49,4 ohm a 0,3048 mm et 45,9 ohm a 0,35 mm.")
    else:
        q = TOIT_CHEF
        z, e, d = champ_fin(12 * MIL, q["h"], q["er"], w2=11.5 * MIL, t=q["t"], c1=q["c1"], c2=q["c2"], cer=q["cer"])
        print(f"Toit chef (W1173826AS3FR13) : piste de 0,3048 mm : {z:.2f} ohm sous vernis")
        ok &= abs(z - 49.4) < 0.3
    if "--verifier" in sys.argv and not ok: sys.exit(1)
