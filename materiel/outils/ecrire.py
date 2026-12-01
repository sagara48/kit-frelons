# Ecriture Gerber (regions) et outils de retouche de couches
from shapely.geometry import Polygon, MultiPolygon, LineString, Point, box
from shapely.ops import unary_union
def _polys(g):
    if g.is_empty: return []
    return list(g.geoms) if hasattr(g, 'geoms') else [g]
def _ring(pts, k=1e6):
    pts = list(pts)
    s = ''
    for i, (x, y) in enumerate(pts):
        s += f'X{int(round(x * k))}Y{int(round(y * k))}D0{2 if i == 0 else 1}*\n'
    return s
def ecrire_gerber(path, geo, fonction):
    """geo : geometrie finale ; ecrit les iles par aire decroissante, trous en LPC"""
    out = ['%FSLAX46Y46*%', '%MOMM*%', f'%TF.FileFunction,{fonction}*%', '%LPD*%', 'G01*']
    for p in sorted(_polys(geo), key=lambda q: -q.area):
        out.append('%LPD*%'); out.append('G36*'); out.append(_ring(p.exterior.coords).rstrip()); out.append('G37*')
        for h in p.interiors:
            out.append('%LPC*%'); out.append('G36*'); out.append(_ring(h.coords).rstrip()); out.append('G37*')
    out.append('M02*')
    open(path, 'w').write('\n'.join(out) + '\n')
def piste(pts, w):
    return LineString(pts).buffer(w / 2, cap_style=1, join_style=1)
def rect(cx, cy, w, h):
    return box(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2)
def rond(cx, cy, d, res=24):
    return Point(cx, cy).buffer(d / 2, resolution=res)
def ajouter(couche_geo, cuivre, isoler=0.25, masse=False):
    """ajoute du cuivre ; s'il n'est pas a la masse, degage le plan autour"""
    g = unary_union(couche_geo)
    if not masse: g = g.difference(cuivre.buffer(isoler, join_style=1))
    return g.union(cuivre)
