"""Portatif V2.1.1 : correction de U2 (TP4056, ESOP-8) dont l'empreinte V2.1 etait en miroir.

Les pastilles ne bougent pas ; seul le cuivre de la face dessus sous U2 est refait pour la pose du fichier de
placement (rotation 180, broche 1 en haut a droite, point de serigraphie deja present) :
  rangee du haut (G->D) : 4 VCC = VBUS, 3 GND, 2 PROG, 1 TEMP = GND
  rangee du bas  (G->D) : 5 BAT, 6 STDBY (libre), 7 CHRG, 8 CE = VBUS
Deux vias de masse devenues inutiles (52,6 ; 118,3) et (55,9 ; 122,0) sont retirees. Rien d'autre ne change.
python3 corriger_u2.py  ->  gerber_v211/
"""
import os, sys, shutil, re
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(H, "..", "outils"))
import gbr
from shapely.geometry import box, Point, LineString
from shapely.ops import unary_union

SRC = os.path.join(H, "gerber", "recepteur_v21")
OUT_DIR = os.path.join(H, "gerber_v211"); NOM = "recepteur_v211"
VIAS_RETIREES = [(52.6, 118.3), (55.9, 122.0)]
RING = 0.25                                            # rayon des couronnes de via (0,5 mm)

def trace(pts, w): return LineString(pts).buffer(w / 2, cap_style=1, join_style=1)

def nouveau_cuivre_dessus():
    F = gbr.couche(SRC + "-F_Cu.gtl")
    masque = gbr.regions(SRC + "-F_Mask.gts")
    zone_u2 = box(52.6, 114.5, 57.3, 121.55)
    pads = {}
    for m in masque:
        c = m.centroid
        if zone_u2.contains(c): pads[(round(c.x, 1), round(c.y, 1))] = m.buffer(-0.04, join_style=2)
    # ilots a refaire entierement (pastilles de U2 et leurs amorces) ; EP (masse) conserve
    a_retirer = []
    for p in F:
        c = p.representative_point()
        if p.area < 2.0 and any(p.intersects(q) for q in pads.values()):
            a_retirer.append(p)
    garde = [p for p in F if p not in a_retirer]
    # amorces de PROG (vers la pastille 54,4 haut) et de CHRG (vers 54,4 bas) : on coupe pres de U2
    coupe = unary_union([box(53.9, 119.8, 54.85, 121.6), box(53.95, 112.95, 54.85, 116.2)])
    garde = [g for q in garde for g in getattr(q.difference(coupe), "geoms", [q.difference(coupe)]) if g.area > 1e-4]
    P = lambda x, y: pads[min(pads, key=lambda k: (k[0] - x) ** 2 + (k[1] - y) ** 2)]
    neuf = {
        "VBUS_haut": [P(53.1, 120.7), trace([(53.1, 113.4), (52.3, 114.0), (52.3, 120.3), (52.75, 120.7)], 0.4), Point(53.1, 113.4).buffer(RING)],
        "GND": [P(54.37, 120.7), P(56.91, 120.7), trace([(54.37, 120.0), (54.37, 119.0)], 0.4), trace([(56.91, 120.0), (56.0, 119.0)], 0.4)],
        "PROG": [P(55.64, 120.7), trace([(54.37, 121.75), (55.64, 121.75), (55.64, 121.3)], 0.2)],
        "BAT": [P(53.1, 115.3), trace([(57.6, 116.3), (57.3, 116.45), (53.1, 116.45), (53.1, 116.0)], 0.3), Point(57.6, 116.3).buffer(RING)],
        "STDBY": [P(54.37, 115.3)],
        "CHRG": [P(55.64, 115.3), trace([(54.37, 112.6), (55.64, 112.6), (55.64, 114.6)], 0.2)],
        "VBUS_bas": [P(56.91, 115.3), trace([(58.3, 120.7), (58.3, 115.3), (57.15, 115.3)], 0.35), Point(58.3, 120.7).buffer(RING)],
    }
    return garde, neuf, a_retirer

def ecrire(path, geom, func):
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

def main():
    garde, neuf, _ = nouveau_cuivre_dessus()
    shutil.rmtree(OUT_DIR, ignore_errors=True); os.makedirs(OUT_DIR)
    for f in sorted(os.listdir(os.path.dirname(SRC))):
        src = os.path.join(os.path.dirname(SRC), f); dst = os.path.join(OUT_DIR, f.replace("recepteur_v21", NOM))
        if f.endswith("F_Cu.gtl"):
            ecrire(dst, unary_union(garde + [g for v in neuf.values() for g in v]), "Copper,L1,Top")
        elif f.endswith("B_Cu.gbl"):
            B = [p for p in gbr.couche(src) if not any(p.contains(Point(*v)) and p.area < 0.3 for v in VIAS_RETIREES)]
            ecrire(dst, unary_union(B), "Copper,L2,Bot")
        elif f.endswith("PTH.drl") and "NPTH" not in f:
            lignes = [l for l in open(src) if not any(re.match(rf"X{x:.3f}Y{y:.3f}\s*$", l.strip()) for x, y in VIAS_RETIREES)]
            assert len(lignes) == len(open(src).readlines()) - len(VIAS_RETIREES), "vias a retirer introuvables"
            open(dst, "w").writelines(lignes)
        else:
            shutil.copy(src, dst)
    print("ok", OUT_DIR)

if __name__ == "__main__":
    main()
