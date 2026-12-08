# Lecteur minimal de Gerber (regions G36/G37, polarites LPD/LPC) et de percages Excellon -> shapely
import re, sys
from shapely.geometry import Polygon, Point, MultiPolygon
from shapely.ops import unary_union

def lire_gerber(path):
    txt = open(path).read()
    fs = re.search(r'%FSLAX(\d)(\d)Y\d\d\*%', txt); dec = int(fs.group(2)) if fs else 6
    k = 10 ** dec
    ops = []  # (polarite, polygone)
    pol = 'D'; inreg = False; pts = []; cur = []
    x = y = 0
    for tok in re.findall(r'%[^%]*%|[^*%]+\*', txt):
        tok = tok.strip()
        if tok.startswith('%LPD'): pol = 'D'; continue
        if tok.startswith('%LPC'): pol = 'C'; continue
        if tok.startswith('%'): continue
        if tok.startswith('G36'): inreg = True; pts = []; cur = []; continue
        if tok.startswith('G37'):
            if len(cur) >= 3: pts.append(cur)
            for p in pts:
                try:
                    g = Polygon(p).buffer(0)
                    if not g.is_empty: ops.append((pol, g))
                except Exception: pass
            inreg = False; continue
        m = re.match(r'(?:G0?1)?(?:X(-?\d+))?(?:Y(-?\d+))?D0?([123])\*', tok)
        if m:
            if m.group(1) is not None: x = int(m.group(1)) / k
            if m.group(2) is not None: y = int(m.group(2)) / k
            d = m.group(3)
            if inreg:
                if d == '2':
                    if len(cur) >= 3: pts.append(cur)
                    cur = [(x, y)]
                else: cur.append((x, y))
    return ops

def couche(path):
    """geometrie finale (union des D moins les C, dans l'ordre) -> liste de polygones (iles)"""
    g = None
    for pol, p in lire_gerber(path):
        if pol == 'D': g = p if g is None else g.union(p)
        elif g is not None: g = g.difference(p)
    if g is None: return []
    return list(g.geoms) if hasattr(g, 'geoms') else [g]

def regions(path):
    return [p for pol, p in lire_gerber(path) if pol == 'D']

def percages(path):
    t = {}; cur = None; out = []
    for l in open(path):
        l = l.strip()
        m = re.match(r'T(\d+)C([\d.]+)', l)
        if m: t[m.group(1)] = float(m.group(2)); continue
        m = re.match(r'T(\d+)$', l)
        if m: cur = t.get(m.group(1)); continue
        m = re.match(r'X(-?[\d.]+)Y(-?[\d.]+)', l)
        if m: out.append((float(m.group(1)), float(m.group(2)), cur))
    return out

def ecrire_regions(path, geom, func):
    """ecrit une couche de cuivre sous forme de regions : un polygone par ile, du plus grand au plus petit, chacun
    suivi de ses evidements (LPC). Meme ecriture que portatif/corriger_u2.py. func : par exemple "Copper,L1,Top"."""
    fmt = lambda v: str(int(round(v * 1e6)))
    def region(r):
        c = list(r.coords)
        return "G36*\n" + f"X{fmt(c[0][0])}Y{fmt(c[0][1])}D02*\n" + "\n".join(f"X{fmt(x)}Y{fmt(y)}D01*" for x, y in c[1:]) + "\nG37*\n"
    polys = sorted([q for q in getattr(geom, "geoms", [geom]) if q.geom_type == "Polygon" and not q.is_empty], key=lambda q: -q.area)
    s = "\n".join(["%FSLAX46Y46*%", "%MOMM*%", f"%TF.FileFunction,{func}*%", "%LPD*%", "G01*"]) + "\n"
    for q in polys:
        s += "%LPD*%\n" + region(q.exterior)
        for h in q.interiors: s += "%LPC*%\n" + region(h)
    open(path, "w").write(s + "%LPD*%\nM02*\n")
