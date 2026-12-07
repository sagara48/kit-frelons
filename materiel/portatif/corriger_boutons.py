"""Portatif V2.1.2 : boutons SW1 à SW4 (TS-1102S) câblés en diagonale.

En V2.1 et V2.1.1, les deux pastilles d'un même côté du bouton sont réunies : l'entrée à gauche, la masse à droite.
Or, sur un bouton 6 x 6 ordinaire, ce sont les deux pattes face à face (de part et d'autre du corps) qui forment une
même borne : dans la bibliothèque KiCad, les empreintes C&K PTS645, Omron B3S-1000, E-Switch TL3342 et l'empreinte
générique 6 x 6 portent le même numéro de pastille à gauche et à droite. Chaque borne relierait alors l'entrée à la
masse, et le bouton serait vu enfoncé en permanence.

Correction, sans toucher aux pastilles : la pastille haut gauche garde l'entrée (son via est juste au-dessus), la
pastille bas droite garde la masse (par l'amorce de son via) ; les pastilles bas gauche et haut droite n'ont plus de
liaison. Le bouton fonctionne alors quel que soit le sens des liaisons internes.

Seul le cuivre de la face dessus change : deux bouts de piste retirés par bouton. Vernis, pâte, sérigraphie, perçages,
autres couches, nomenclature et placement sont ceux de la V2.1.1.

python3 corriger_boutons.py              ->   gerber_v212/ (à partir de gerber_v211/), puis contrôles
python3 corriger_boutons.py --verifier   ->   contrôles seuls, sur les fichiers gerber_v212/ du dépôt
"""
import filecmp
import math
import os
import shutil
import sys

H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(H, "..", "outils"))
sys.path.insert(0, H)
import gbr
from corriger_u2 import ecrire
from shapely.geometry import box
from shapely.ops import unary_union

SRC = os.path.join(H, "gerber_v211", "recepteur_v211")
OUT_DIR = os.path.join(H, "gerber_v212")
NOM = "recepteur_v212"
CPL = os.path.join(H, "recepteur_v21_centroid.csv")
BOUTONS = {"SW1": (31.0, 8.0, "P1.10"), "SW2": (40.0, 8.0, "P0.03"),          # centre (fichier de placement), entrée
           "SW3": (49.0, 8.0, "P0.29"), "SW4": (58.0, 8.0, "P0.31")}
DX, DY = 3.1, 2.25                                     # pastilles à (± DX ; ± DY) du centre
PAD_H = 1.5                                            # hauteur du cuivre d'une pastille (1,2 x 1,5)


def coupes(cx, cy):
    """Les deux bouts de piste à retirer pour un bouton (pistes de 0,4 mm, coupes de 0,6 mm de large)."""
    bas, haut = cy - DY + PAD_H / 2, cy + DY - PAD_H / 2            # bords en regard des pastilles : 6,5 et 9,5
    gauche = box(cx - DX - 0.3, bas, cx - DX + 0.3, haut)           # toute la piste entre les deux pastilles de gauche
    droite = box(cx + DX - 0.3, cy + 0.4, cx + DX + 0.3, haut)      # au-dessus de l'amorce du via de masse (y = 8)
    return gauche, droite


def nouveau_cuivre():
    avant = gbr.couche(SRC + "-F_Cu.gtl")
    retire = unary_union([c for cx, cy, _ in BOUTONS.values() for c in coupes(cx, cy)])
    apres = []
    for p in avant:
        d = p.difference(retire) if p.intersects(retire) else p
        apres += [g for g in getattr(d, "geoms", [d]) if g.geom_type == "Polygon" and g.area > 1e-6]
    return avant, apres, retire


def fabriquer():
    avant, apres, _ = nouveau_cuivre()
    shutil.rmtree(OUT_DIR, ignore_errors=True)
    os.makedirs(OUT_DIR)
    for f in sorted(os.listdir(os.path.dirname(SRC))):
        src = os.path.join(os.path.dirname(SRC), f)
        dst = os.path.join(OUT_DIR, f.replace("recepteur_v211", NOM))
        if f.endswith("F_Cu.gtl"):
            ecrire(dst, unary_union(apres), "Copper,L1,Top")
        else:
            shutil.copy(src, dst)
    return len(avant), len(apres)


def pastilles(C, cx, cy):
    """Les quatre pastilles d'un bouton : {(côté, rang): pastille}, côté -1 à gauche, rang -1 en bas."""
    out = {}
    for sx in (-1, 1):
        for sy in (-1, 1):
            q = min(C.pads[False], key=lambda q: math.hypot(q[0] - cx - sx * DX, q[1] - cy - sy * DY))
            assert math.hypot(q[0] - cx - sx * DX, q[1] - cy - sy * DY) < 0.05, (cx, cy, sx, sy)
            out[(sx, sy)] = q
    return out


def verifier():
    from verifier_brochages import Carte
    import brochages_cartes as B
    neuf = os.path.join(OUT_DIR, NOM)
    # 1. cuivre de la face dessus : rien d'ajouté, et rien de retiré en dehors des huit coupes
    avant, apres, retire = nouveau_cuivre()
    a, n = unary_union(avant), unary_union(gbr.couche(neuf + "-F_Cu.gtl"))
    retrait = a.difference(n)
    assert n.difference(a).area < 1e-6, "du cuivre a été ajouté"
    assert retrait.difference(retire.buffer(1e-4)).area < 1e-6, "du cuivre a été retiré hors des coupes"
    assert abs(retrait.area - 4 * (0.4 * 3.0 + 0.4 * 1.1)) < 1e-3, retrait.area
    iles = len(gbr.couche(neuf + "-F_Cu.gtl"))
    assert iles == len(avant) + 8, (iles, len(avant))
    # 2. les autres fichiers sont ceux de la V2.1.1
    autres = [f for f in sorted(os.listdir(OUT_DIR)) if not f.endswith("F_Cu.gtl")]
    for f in autres:
        assert filecmp.cmp(os.path.join(OUT_DIR, f), SRC + f[len(NOM):], shallow=False), f
    # 3. câblage des boutons, lu dans le cuivre
    A, N = Carte(SRC, CPL), Carte(neuf, CPL)
    for C in (A, N):
        C.controler("U1", "E73", B.E73_ALIM)
    seul = lambda C, q: sum(1 for qs in C.pads.values() for p in qs if p[3] == q[3]) == 1
    touchees = set()
    for ref, (cx, cy, broche) in BOUTONS.items():
        P = pastilles(N, cx, cy)
        entree = N.groupe("U1", B.E73[broche])
        assert entree is not None and P[(-1, 1)][3] == entree, f"{ref} : la pastille haut gauche n'est plus sur {broche}"
        assert P[(1, -1)][3] == N.GND, f"{ref} : la pastille bas droite n'est plus à la masse"
        assert seul(N, P[(-1, -1)]) and seul(N, P[(1, 1)]), f"{ref} : pastille bas gauche ou haut droite encore reliée"
        assert B.bouton(N, ref) == "OK" and B.bouton(A, ref) == "MEME COTE", ref
        touchees |= {(round(P[k][0], 2), round(P[k][1], 2)) for k in ((-1, -1), (1, 1))}
    # 4. toutes les autres liaisons sont celles de la V2.1.1 (mêmes groupes de pastilles)
    def groupes(C):
        g = {}
        for bas in (False, True):
            for q in C.pads[bas]:
                cle = (bas, round(q[0], 2), round(q[1], 2))
                if cle[1:] not in touchees:
                    g.setdefault(q[3], set()).add(cle)
        return {frozenset(v) for v in g.values()}
    ga, gn = groupes(A), groupes(N)
    assert ga == gn, (len(ga), len(gn), [sorted(x)[:3] for x in ga ^ gn][:6])
    total = sum(len(v) for v in gn)
    print(f"V2.1.2 : {iles} îlots de cuivre dessus ({len(avant)} en V2.1.1), {retrait.area:.2f} mm² de piste retirés,"
          f" rien d'ajouté ; {len(autres)} autres fichiers identiques ; {total} pastilles sur les mêmes liaisons,"
          f" {len(touchees)} pastilles de bouton libérées ; SW1 à SW4 : entrée en haut à gauche, masse en bas à droite")


if __name__ == "__main__":
    if "--verifier" not in sys.argv[1:]:
        avant, apres = fabriquer()
        print(f"{OUT_DIR} : cuivre dessus {avant} -> {apres} îlots")
    verifier()
