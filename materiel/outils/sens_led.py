#!/usr/bin/env python3
"""Sens des LED d'apres le cuivre. Les LED des cartes nRF sont commandees a l'etat haut : broche -> resistance serie ->
anode, cathode a la masse. La cathode est donc la pastille reliee a la masse, l'anode celle reliee a la resistance.
Aucune de ces LED n'a de repere de polarite en serigraphie : c'est la pastille designee au monteur qui fait foi.

Question de PCBWay du 10 decembre 2026 sur la nacelle (LED1, KT-0603R) : « Could you please confirm the pad orientation
requirement? »

    python3 sens_led.py               # tableau des cartes
    python3 sens_led.py --verifier    # erreur si le cuivre ne donne pas la cathode attendue
    python3 sens_led.py --images      # redessine les schemas de pose joints aux reponses (nacelle, toit voie)
"""
import sys, os, math
H = os.path.dirname(os.path.abspath(__file__)); M = os.path.join(H, "..")
sys.path.insert(0, H)
import gbr
from verifier_brochages import Carte

# carte, gerber, placement, LED, resistance serie, cathode attendue (x, y), schema de pose, nom de la carte chez PCBWay
CARTES = [
    ("Nacelle", "nacelle/gerber/nacelle_drone", "nacelle/nacelle_drone_centroid.csv", "LED1", "R9", (41.6, 40.76),
     "nacelle/pcbway/nacelle_drone_LED1_polarity.png", "nacelle_drone"),
    ("Toit voie", "toit_voie/gerber/toit_voie", "toit_voie/toit_voie_centroid.csv", "LED1", "R1", (3.8, 21.14),
     "toit_voie/pcbway/toit_voie_LED1_polarity.png", "toit_voie"),
    ("Dos de l'ecran V1.1", "dos_ecran/gerber_v11/dos_ecran_v11", "dos_ecran/dos_ecran_centroid.csv", "LED1", "R9", (140.4, 38.68), None, "dos_ecran"),
    ("Toit chef V1.1", "toit_chef/gerber_v11/toit_chef_v11", "toit_chef/toit_chef_centroid.csv", "LED1", "R9", (35.0, 36.6), None, "toit_chef"),
    ("Portatif V2.1.3", "portatif/gerber_v213/recepteur_v213", "portatif/recepteur_v21_centroid.csv", "LED1", "R11", (60.5, 77.55), None, "recepteur_v21"),
]


def pastilles(C, ref, portee=1.4):
    """les deux pastilles d'un composant a deux bornes, autour de son point de placement"""
    x0, y0, bas, _ = C.cpl[ref]
    P = [q for q in C.pads[bas] if abs(q[0] - x0) < portee and abs(q[1] - y0) < portee]
    return sorted(P, key=lambda q: math.hypot(q[0] - x0, q[1] - y0))[:2]


def sens(C, led, res):
    """(cathode, anode, pastille de la resistance cote broche) ou une erreur en clair"""
    L, R = pastilles(C, led), pastilles(C, res)
    if len(L) != 2 or len(R) != 2: raise ValueError("pastilles introuvables")
    masse = [q for q in L if q[3] == C.GND]
    if len(masse) != 1: raise ValueError("la LED n'a pas exactement une pastille a la masse")
    cathode = masse[0]; anode = [q for q in L if q is not cathode][0]
    cote_led = [r for r in R if r[3] == anode[3]]
    if len(cote_led) != 1: raise ValueError("l'anode n'est pas reliee a une seule pastille de la resistance")
    cote_broche = [r for r in R if r is not cote_led[0]][0]
    if cote_broche[3] in (C.GND, C.V33, anode[3]): raise ValueError("la resistance ne va pas vers une broche de commande")
    return cathode, anode, cote_broche


def dessiner(C, base, led, res, sortie, nom):
    """schema de pose pour le monteur : vue de dessus, cuivre, pastilles, serigraphie, cathode et anode designees"""
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.path import Path
    from matplotlib.patches import PathPatch, Polygon as MP
    from shapely.geometry import box
    from shapely.geometry.polygon import orient
    cat, ano, _ = sens(C, led, res)
    R = pastilles(C, res)
    xs = [q[0] for q in (cat, ano, *R)]; ys = [q[1] for q in (cat, ano, *R)]
    horizontal = max(xs) - min(xs) > max(ys) - min(ys)
    if not horizontal: raise ValueError("schema prevu pour une LED et sa resistance alignees a l'horizontale")
    x0, x1, yc = min(xs) - 2.6, max(xs) + 2.6, cat[1]
    y0, y1 = yc - 3.0, yc + 3.0
    Z = box(x0, y0, x1, y1)
    fig, ax = plt.subplots(figsize=(11, 11 * (y1 - y0) / (x1 - x0) + 1.2), dpi=120)
    ax.set_facecolor("#0b4a1e")

    def couche(fichier, couleur, z):
        for p in gbr.couche(f"{base}-{fichier}"):
            if not p.intersects(Z): continue
            q = p.intersection(Z)
            for g in getattr(q, "geoms", [q]):
                if g.geom_type != "Polygon" or g.is_empty: continue
                g = orient(g, 1.0)
                pts, codes = [], []
                for anneau in [g.exterior, *g.interiors]:
                    c = list(anneau.coords)
                    pts += c; codes += [Path.MOVETO] + [Path.LINETO] * (len(c) - 2) + [Path.CLOSEPOLY]
                ax.add_patch(PathPatch(Path(pts, codes), facecolor=couleur, edgecolor="none", zorder=z))
    couche("F_Cu.gtl", "#2f9145", 1); couche("F_Silkscreen.gto", "white", 2); couche("F_Mask.gts", "#f2c400", 3)

    def etiquette(q, texte, couleur, dy):
        ax.annotate(texte, xy=(q[0], q[1]), xytext=(q[0], yc + dy), ha="center", va="center", fontsize=17, fontweight="bold",
                    color="white", zorder=9, bbox=dict(boxstyle="round,pad=0.35", fc=couleur, ec="white", lw=1.5),
                    arrowprops=dict(arrowstyle="-|>", color="white", lw=2.5, shrinkA=0, shrinkB=2))
    gauche_cat = cat[0] < ano[0]
    etiquette(cat, "CATHODE (−)\nGND pad", "#1558b0", 2.05)
    etiquette(ano, f"ANODE (+)\nnext to {res}", "#c0281f", -2.05)
    # symbole de diode entre les deux pastilles de la LED (pointe vers la cathode)
    s = 1 if gauche_cat else -1                        # +1 : cathode a gauche
    xm = (cat[0] + ano[0]) / 2
    ax.plot([cat[0], ano[0]], [yc, yc], color="black", lw=2.2, zorder=6)
    ax.add_patch(MP([(xm + s * 0.26, yc + 0.3), (xm + s * 0.26, yc - 0.3), (xm - s * 0.26, yc)], closed=True, fc="black", ec="black", zorder=7))
    ax.plot([xm - s * 0.28, xm - s * 0.28], [yc - 0.32, yc + 0.32], color="black", lw=3, zorder=7)
    xr = sum(r[0] for r in R) / 2
    ax.text(xm, yc - 0.95, led, ha="center", va="center", fontsize=13, color="white", fontweight="bold", zorder=8,
            bbox=dict(boxstyle="round,pad=0.2", fc="#0b4a1e", ec="none", alpha=0.85))
    ax.text(xr, yc - 0.95, res, ha="center", va="center", fontsize=13, color="white", fontweight="bold", zorder=8,
            bbox=dict(boxstyle="round,pad=0.2", fc="#0b4a1e", ec="none", alpha=0.85))
    ax.set_xlim(x0, x1); ax.set_ylim(y0, y1); ax.set_aspect("equal"); ax.set_xticks([]); ax.set_yticks([])
    ax.set_title(f"{nom} - {led} (KT-0603R, red LED): polarity - top view", fontsize=17, fontweight="bold", pad=12)
    ax.set_xlabel(f"Cathode (−) = pad connected to GND, away from {res} (X = {cat[0]:.2f} mm, Y = {cat[1]:.2f} mm)\n"
                  f"Anode (+) = pad next to {res} (X = {ano[0]:.2f} mm, Y = {ano[1]:.2f} mm)", fontsize=14, labelpad=10)
    os.makedirs(os.path.dirname(sortie), exist_ok=True)
    fig.savefig(sortie, bbox_inches="tight", facecolor="white")
    plt.close(fig)


if __name__ == "__main__":
    ok = True
    for nom, base, cpl, led, res, attendu, schema, nom_pcbway in CARTES:
        C = Carte(os.path.join(M, base), os.path.join(M, cpl))
        try:
            cat, ano, br = sens(C, led, res)
        except ValueError as e:
            print(f"{nom:20s} {led} : ECART, {e}"); ok = False; continue
        bon = math.hypot(cat[0] - attendu[0], cat[1] - attendu[1]) < 0.05
        ok &= bon
        print(f"{nom:20s} {led} : cathode ({cat[0]:.2f}, {cat[1]:.2f}) a la masse, anode ({ano[0]:.2f}, {ano[1]:.2f}) vers {res}"
              f" puis la broche de commande -> {'conforme' if bon else 'ECART avec la pastille annoncee ' + str(attendu)}")
        if "--images" in sys.argv and schema:
            dessiner(C, os.path.join(M, base), led, res, os.path.join(M, schema), nom_pcbway)
            print(f"{'':20s} schema : materiel/{schema}")
    if "--verifier" in sys.argv and not ok: sys.exit(1)
