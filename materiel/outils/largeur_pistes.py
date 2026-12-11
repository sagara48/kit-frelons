#!/usr/bin/env python3
"""Pistes a impedance controlee dont le fabricant change la largeur (ajustement a 50 ohms, meme axe) : inventaire,
plan de reference dessous, et verification que rien ne se detache.

- Portatif V2.1.3, cuivre ecrit en traits. Question de PCBWay du 10 decembre 2026 (W1173826AS3FR7) : pistes de
  0,35 mm du dessus ramenees a 0,3048 mm.
- Toit chef V1.1, cuivre ecrit en surfaces. Questions de PCBWay du 11 decembre 2026 (W1173826AS3FR13) : la piste
  choisie sur le dessous est-elle la bonne, et accord sur son passage de 0,35 a 0,3048 mm au-dessus de L3.

    python3 largeur_pistes.py               # les deux cartes
    python3 largeur_pistes.py --verifier    # meme calcul, erreur si une piste se detache ou si l'inventaire a change
"""
import sys, os, re, math
H = os.path.dirname(os.path.abspath(__file__)); M = os.path.join(H, "..")
sys.path.insert(0, H)
import gbr
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union

JETONS = r'%[^%]*%|[^*%]+\*'


def lire(path, largeur):
    """(axes des traits de cette largeur, reste du cuivre compose dans l'ordre du fichier)"""
    ouv = {}; cur = None; inreg = False; x = y = 0.0; pol = 'D'
    axes = []; ops = []; pts = []; curp = []
    for tok in re.findall(JETONS, open(path).read()):
        tok = tok.strip()
        if tok.startswith('%LPD'): pol = 'D'; continue
        if tok.startswith('%LPC'): pol = 'C'; continue
        m = re.match(r'%ADD(\d+)([A-Za-z_]\w*),?([\d.X]*)\*%', tok)
        if m: ouv[int(m.group(1))] = (m.group(2), [float(v) for v in m.group(3).split('X') if v]); continue
        if tok.startswith('%'): continue
        m = re.match(r'(?:G54)?D(\d\d+)\*$', tok)
        if m: cur = ouv.get(int(m.group(1))); continue
        if tok.startswith('G36'): inreg = True; pts = []; curp = []; continue
        if tok.startswith('G37'):
            if len(curp) >= 3: pts.append(curp)
            ops += [(pol, Polygon(p).buffer(0)) for p in pts]; inreg = False; continue
        m = re.match(r'(?:G0?1)?(?:X(-?\d+))?(?:Y(-?\d+))?D0?([123])\*', tok)
        if not m: continue
        x0, y0 = x, y
        if m.group(1) is not None: x = int(m.group(1)) / 1e6
        if m.group(2) is not None: y = int(m.group(2)) / 1e6
        d = m.group(3)
        if inreg:
            if d == '2':
                if len(curp) >= 3: pts.append(curp)
                curp = [(x, y)]
            else: curp.append((x, y))
        elif d == '3' and cur: ops.append((pol, gbr.forme_ouverture(cur, x, y)))
        elif d == '1' and cur and cur[0] == 'C':
            if abs(cur[1][0] - largeur) < 1e-9: axes.append((x0, y0, x, y))
            else: ops.append((pol, (LineString([(x0, y0), (x, y)]) if (x0, y0) != (x, y) else Point(x, y)).buffer(cur[1][0] / 2, gbr.SEG)))
    geo = None; lot = []; pl = 'D'
    def vider(geo):
        if not lot: return geo
        u = unary_union(lot)
        if pl == 'D': return u if geo is None else geo.union(u)
        return geo.difference(u) if geo is not None else geo
    for q, g in ops:
        if q != pl: geo = vider(geo); lot = []; pl = q
        lot.append(g)
    return axes, vider(geo)


def chaines(axes, tol=1e-4):
    """traits qui se suivent (extremites communes) -> pistes"""
    n = len(axes); p = list(range(n))
    def f(a):
        while p[a] != a: p[a] = p[p[a]]; a = p[a]
        return a
    for i in range(n):
        for j in range(i + 1, n):
            if any(math.hypot(a[0] - b[0], a[1] - b[1]) < tol for a in (axes[i][:2], axes[i][2:]) for b in (axes[j][:2], axes[j][2:])):
                p[f(i)] = f(j)
    g = {}
    for i in range(n): g.setdefault(f(i), []).append(axes[i])
    return sorted(g.values(), key=lambda c: -sum(math.hypot(t[2] - t[0], t[3] - t[1]) for t in c))


def axe(c):
    return unary_union([LineString([t[:2], t[2:]]) if t[:2] != t[2:] else Point(t[:2]) for t in c])


def bouts(c, reste):
    """profondeur de chaque bout de la piste dans le reste du cuivre (pastille, via, autre piste) ; negative s'il
    est dehors. Un bout dedans : la piste entre dans ce cuivre par son axe, donc sur toute sa largeur, quelle qu'elle soit."""
    deg = {}
    for t in c:
        for q in (t[:2], t[2:]):
            k = (round(q[0], 4), round(q[1], 4)); deg[k] = deg.get(k, 0) + 1
    return sorted(reste.boundary.distance(Point(q)) * (1 if reste.contains(Point(q)) else -1) for q, d in deg.items() if d == 1)


def couche(base, cuivre, plan, largeur, nouvelle, erosion=0.05):
    axes, reste = lire(base + "-" + cuivre, largeur)
    P = unary_union(gbr.couche(base + "-" + plan))
    def iles(w, e=0.0):
        g = unary_union([reste] + [axe([t]).buffer(w / 2, gbr.SEG) for t in axes])
        if e: g = g.buffer(-e)
        return len(getattr(g, "geoms", [g]))
    pistes = []
    for c in chaines(axes):
        a = axe(c); xs = [v for t in c for v in (t[0], t[2])]; ys = [v for t in c for v in (t[1], t[3])]
        pistes.append(dict(traits=len(c), longueur=a.length, zone=(min(xs), min(ys), max(xs), max(ys)),
                           plan=a.buffer(largeur / 2).intersection(P).area / a.buffer(largeur / 2).area, bouts=bouts(c, reste)))
    return dict(traits=len(axes), longueur=sum(p["longueur"] for p in pistes), pistes=pistes, iles=(iles(largeur), iles(nouvelle)),
                rognees=(iles(largeur, erosion), iles(nouvelle, erosion)))


def surface(base, cuivre, plan, points, largeur, nouvelle, pastilles):
    """piste d'un cuivre ecrit en surfaces : l'ile qui porte l'axe `points` doit etre cet axe epaissi de `largeur`, plus
    ses pastilles ; le plan de reference doit etre plein dessous, sauf dans ses degagements autour des deux bouts ;
    redessinee a `nouvelle` sur le meme axe, la piste doit rester d'un seul tenant avec ses pastilles"""
    iles = gbr.couche(base + "-" + cuivre)
    a = LineString(points)
    ile = next(g for g in iles if g.contains(a.interpolate(0.5, normalized=True)))
    modele = unary_union([a.buffer(largeur / 2, gbr.SEG)] + list(pastilles))
    P = unary_union(gbr.couche(base + "-" + plan))
    bande = a.buffer(largeur / 2, gbr.SEG); nu = bande.difference(P)
    bouts_ = (Point(points[0]), Point(points[-1]))
    loin = max((min(b.distance(Point(q)) for b in bouts_) for g in getattr(nu, "geoms", [nu]) if not g.is_empty for q in g.exterior.coords), default=0.0)
    neuf = unary_union([a.buffer(nouvelle / 2, gbr.SEG)] + list(pastilles))
    b = ile.bounds
    return dict(longueur=a.length, aire=ile.area, ecart=ile.symmetric_difference(modele).area, plan=1 - nu.area / bande.area, nu_loin=loin,
                voisin=min((g.distance(ile) for g in iles if g is not ile), default=float("inf")),
                tenant=neuf.geom_type == "Polygon" and all(neuf.buffer(1e-6).contains(p) for p in pastilles),
                centre=((b[0] + b[2]) / 2, (b[1] + b[3]) / 2))


PORTATIF = dict(base=os.path.join(M, "portatif/gerber_v213/recepteur_v213"), largeur=0.35, nouvelle=0.3048,
                couches=[("dessus", "F_Cu.gtl", "In1_Cu.g2", "L2"), ("dessous", "B_Cu.gbl", "In2_Cu.g3", "L3")],
                attendu={"dessus": (29, 12, 57.90, 232), "dessous": (4, 2, 22.15, 126)})

# Toit chef V1.1 : reseau GPS_RF, de la broche d'entree radio de U10 a la broche de l'antenne ANT1. `repere` : centre
# de la surface que PCBWay a choisie sur le dessous (« Surface, XC=99.475, YC=53.675 » sur son image du 11 decembre).
# Par piste : nom, cuivre, plan de reference, axe, pastilles des deux bouts, longueur attendue de l'axe, et distance
# minimale attendue a tout autre cuivre de la couche (au moins deux largeurs sur le dessous : la piste est un microruban).
TOIT_CHEF = dict(base=os.path.join(M, "toit_chef/gerber_v11/toit_chef_v11"), largeur=0.35, nouvelle=0.3048, repere=(99.475, 53.675),
                 pistes=[("dessous, de la traversee a l'antenne : celle que PCBWay ajuste", "B_Cu.gbl", "In2_Cu.g3", "L3",
                          [(103.6, 40.7), (103.6, 66.0), (96.0, 66.0)], [Point(103.6, 40.7).buffer(0.25, gbr.SEG), Point(96.0, 66.0).buffer(0.9, gbr.SEG)], 32.90, 0.7),
                         ("dessus, de U10 a la traversee : laissee a 0,35 mm", "F_Cu.gtl", "In1_Cu.g2", "L2",
                          [(100.85, 40.7), (103.6, 40.7)], [box(100.35, 40.35, 101.35, 41.05), Point(103.6, 40.7).buffer(0.25, gbr.SEG)], 2.75, 0.35)])   # broches voisines de U10


def toit_chef():
    c = TOIT_CHEF; ok = True
    print(f"Toit chef V1.1 : reseau GPS_RF, pistes de {c['largeur']} mm dans un cuivre ecrit en surfaces")
    for n, (nom, cuivre, plan, nplan, points, pastilles, longueur, libre) in enumerate(c["pistes"]):
        r = surface(c["base"], cuivre, plan, points, c["largeur"], c["nouvelle"], pastilles)
        print(f"== {nom}")
        print(f"   axe de {r['longueur']:.2f} mm : " + " -> ".join(f"({x:g}, {y:g})" for x, y in points))
        print(f"   la surface du fichier est cet axe en {c['largeur']} mm plus ses deux pastilles, a {r['ecart']:.4f} mm2 pres sur {r['aire']:.2f} mm2")
        print(f"   plan {nplan} sous {100 * r['plan']:.1f} % de la piste ; le reste est a {r['nu_loin']:.2f} mm au plus d'un bout (degagements du plan) ;"
              f" autre cuivre de la couche a {r['voisin']:.2f} mm au plus pres")
        print(f"   redessinee en {c['nouvelle']} mm sur le meme axe : " + ("d'un seul tenant avec ses pastilles" if r["tenant"] else "DETACHEE"))
        if abs(r["longueur"] - longueur) > 0.005 or r["ecart"] > 0.02 or r["nu_loin"] > 1.25 or r["voisin"] < libre or not r["tenant"]: ok = False
        if n == 0:
            juste = math.hypot(r["centre"][0] - c["repere"][0], r["centre"][1] - c["repere"][1]) < 0.002
            print(f"   centre de la surface : ({r['centre'][0]:.3f}, {r['centre'][1]:.3f}) ; surface choisie par PCBWay : ({c['repere'][0]}, {c['repere'][1]})"
                  + (" : c'est elle" if juste else " : CE N'EST PAS ELLE"))
            ok &= juste
    return ok


if __name__ == "__main__":
    c = PORTATIF; ok = True
    print(f"Portatif V2.1.3 : traits de {c['largeur']} mm, ramenes a {c['nouvelle']} mm sur le meme axe")
    for nom, cuivre, plan, nplan in c["couches"]:
        r = couche(c["base"], cuivre, plan, c["largeur"], c["nouvelle"])
        print(f"== {nom} : {r['traits']} traits, {len(r['pistes'])} pistes, {r['longueur']:.2f} mm ; iles {r['iles'][0]} -> {r['iles'][1]} ;"
              f" cuivre rogne de 0,05 mm : {r['rognees'][0]} -> {r['rognees'][1]}")
        for p in r["pistes"]:
            z = p["zone"]
            print(f"   {p['longueur']:6.2f} mm  x {z[0]:5.2f}..{z[2]:5.2f}  y {z[1]:6.2f}..{z[3]:6.2f}  plan {nplan} sous {100 * p['plan']:3.0f} % de la piste"
                  f"  bouts a {' et '.join(f'{v:.3f}' for v in p['bouts'])} mm dans le cuivre")
        n, k, L, i = c["attendu"][nom]
        if (r["traits"], len(r["pistes"]), round(r["longueur"], 2)) != (n, k, L) or r["iles"] != (i, i): ok = False
        if r["rognees"][0] != r["rognees"][1]: ok = False            # un raccord serait devenu plus etroit que 0,1 mm
        if any(v < 0 for p in r["pistes"] for v in p["bouts"]): ok = False   # un bout de piste ne tiendrait que par son arrondi
    print("Aucune piste ne se detache : memes iles, meme en rognant le cuivre de 0,05 mm, et chaque bout de piste est dans une "
          "pastille, un via ou une autre piste." if ok else "ECART : piste detachee, raccord affaibli ou inventaire change.")
    ok2 = toit_chef()
    print("La piste choisie par PCBWay est la bonne, le plan est plein dessous et rien ne se detache a la nouvelle largeur."
          if ok2 else "ECART sur la piste du toit chef.")
    if "--verifier" in sys.argv and not (ok and ok2): sys.exit(1)
