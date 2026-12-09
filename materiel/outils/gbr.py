# Lecteur minimal de Gerber (regions G36/G37, pastilles et traits droits, polarites LPD/LPC) et de percages Excellon -> shapely
import re, sys
from shapely.geometry import Polygon, Point, MultiPolygon, LineString, box
from shapely.ops import unary_union

SEG = 64        # segments par quart de cercle pour les pastilles rondes et les bouts de trait (fleche < 0,1 um a 1 mm de rayon)

def forme_ouverture(ouv, x, y):
    """pastille : ouverture C (diametre), R (largeur, hauteur) ou O (oblong) posee en (x, y)"""
    genre, dim = ouv
    if genre == 'C': return Point(x, y).buffer(dim[0] / 2, SEG)
    if genre == 'R': return box(x - dim[0] / 2, y - dim[1] / 2, x + dim[0] / 2, y + dim[1] / 2)
    if genre == 'O':
        a, b = dim[0], dim[1]; r = min(a, b) / 2
        if a == b: return Point(x, y).buffer(r, SEG)
        return LineString([(x - (a / 2 - r), y - (b / 2 - r)), (x + (a / 2 - r), y + (b / 2 - r))]).buffer(r, SEG)
    raise ValueError(f"ouverture non geree : {genre}")

def lire_gerber(path):
    """liste (polarite, polygone) dans l'ordre du fichier : surfaces, pastilles (D03) et traits droits a ouverture ronde (D01)"""
    txt = open(path).read()
    fs = re.search(r'%FSLAX(\d)(\d)Y\d\d\*%', txt); dec = int(fs.group(2)) if fs else 6
    k = 10 ** dec
    ops = []  # (polarite, polygone)
    pol = 'D'; inreg = False; pts = []; cur = []
    x = y = 0; ouvertures = {}; ouv = None
    for tok in re.findall(r'%[^%]*%|[^*%]+\*', txt):
        tok = tok.strip()
        if tok.startswith('%LPD'): pol = 'D'; continue
        if tok.startswith('%LPC'): pol = 'C'; continue
        m = re.match(r'%ADD(\d+)([A-Za-z_]\w*),?([\d.X]*)\*%', tok)
        if m: ouvertures[int(m.group(1))] = (m.group(2), [float(v) for v in m.group(3).split('X') if v]); continue
        if tok.startswith('%'): continue
        m = re.match(r'(?:G54)?D(\d\d+)\*$', tok)
        if m: ouv = ouvertures.get(int(m.group(1))); continue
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
            x0, y0 = x, y
            if m.group(1) is not None: x = int(m.group(1)) / k
            if m.group(2) is not None: y = int(m.group(2)) / k
            d = m.group(3)
            if inreg:
                if d == '2':
                    if len(cur) >= 3: pts.append(cur)
                    cur = [(x, y)]
                else: cur.append((x, y))
            elif d == '3' and ouv: ops.append((pol, forme_ouverture(ouv, x, y)))
            elif d == '1' and ouv and ouv[0] == 'C':            # trait droit : l'ouverture ronde balaie le segment
                ops.append((pol, (LineString([(x0, y0), (x, y)]) if (x0, y0) != (x, y) else Point(x, y)).buffer(ouv[1][0] / 2, SEG)))
    return ops

def couche(path):
    """geometrie finale (union des D moins les C, dans l'ordre) -> liste de polygones (iles)"""
    g = None; lot = []; pol_lot = 'D'
    def vider(g):                                               # les formes de meme polarite qui se suivent sont reunies d'un coup
        if not lot: return g
        u = unary_union(lot) if len(lot) > 1 else lot[0]
        if pol_lot == 'D': return u if g is None else g.union(u)
        return g.difference(u) if g is not None else g
    for pol, p in lire_gerber(path):
        if pol != pol_lot: g = vider(g); lot = []; pol_lot = pol
        lot.append(p)
    g = vider(g)
    if g is None or g.is_empty: return []
    return [q for q in getattr(g, 'geoms', [g]) if q.geom_type == 'Polygon']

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
