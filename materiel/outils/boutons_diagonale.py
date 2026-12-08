"""Bouton TS-1102S câblé en diagonale par coupe du cuivre de la face dessus : dos de l'écran et toit chef, V1.1.

Sur ces cartes, l'entrée et la masse sont chacune sur les deux pastilles d'un même côté du bouton. Or, sur un bouton
6 x 6 ordinaire, ce sont les deux pattes face à face (de part et d'autre du corps) qui forment une même borne : chaque
borne relierait l'entrée à la masse, et le bouton serait vu enfoncé en permanence (materiel/BROCHAGE.md, « Boutons
TS-1102S »). Même correction que celle du portatif V2.1.2 (portatif/corriger_boutons.py).

Correction, sans toucher aux pastilles : une pastille garde l'entrée, la pastille en diagonale garde la masse, les
deux autres n'ont plus de liaison. Le bouton marche alors quel que soit le sens des liaisons internes. Seul le cuivre
de la face dessus change : un bout de piste retiré de chaque côté du bouton. Vernis, pâte, sérigraphie, perçages,
autres couches, nomenclature et placement ne changent pas.

python3 boutons_diagonale.py [carte ...]              ->  refait gerber_v11/ à partir de gerber/, puis contrôles
python3 boutons_diagonale.py --verifier [carte ...]   ->  contrôles seuls, sur les fichiers gerber_v11/ du dépôt
"""
import filecmp
import math
import os
import shutil
import sys

H = os.path.dirname(os.path.abspath(__file__))
M = os.path.dirname(H)                                 # dossier materiel/
sys.path.insert(0, H)
import gbr
from shapely.geometry import box
from shapely.ops import unary_union

DX, DY = 3.1, 2.25                                     # pastilles du bouton à (± DX ; ± DY) de son centre
PASTILLE = 1.2 * 1.5                                   # cuivre d'une pastille, mm²

# entree, masse : (côté, rang) de la pastille qui garde la liaison ; côté -1 à gauche, rang -1 en bas.
# coupes : rectangles (x0, y0, x1, y1) retirés du cuivre ; retrait : surface de piste attendue dans ces rectangles.
CARTES = {
    "dos_ecran": dict(
        nom="Dos de l'écran V1.1", src="dos_ecran/gerber/dos_ecran", dst="dos_ecran/gerber_v11/dos_ecran_v11",
        cpl="dos_ecran/dos_ecran_centroid.csv", bouton="SW1", centre=(137.8, 47.4), module="U1", broche="P0.24",
        entree=(-1, -1), masse=(1, 1),
        coupes=[(134.4, 45.9, 135.0, 48.9),            # à gauche : toute la piste entre les deux pastilles
                (140.6, 45.9, 141.2, 46.8)],           # à droite : sous le via de masse (y = 47,4)
        retrait=0.4 * 3.0 + 0.4 * 0.9),
    "toit_chef": dict(
        nom="Toit chef V1.1", src="toit_chef/gerber/toit_chef", dst="toit_chef/gerber_v11/toit_chef_v11",
        cpl="toit_chef/toit_chef_centroid.csv", bouton="SW1", centre=(24.0, 41.0), module="U1", broche="P0.29",
        entree=(1, -1), masse=(-1, 1),
        coupes=[(20.6, 39.5, 21.2, 40.5),              # à gauche : sous l'amorce du via de masse (y = 41)
                (26.8, 41.65, 27.4, 42.5)],            # à droite : au-dessus du départ de l'entrée (y = 41,14)
        retrait=0.4 * 1.0 + 0.4 * 0.85),
}


def nouveau_cuivre(c):
    avant = gbr.couche(os.path.join(M, c["src"]) + "-F_Cu.gtl")
    retire = unary_union([box(*r) for r in c["coupes"]])
    apres = []
    for p in avant:
        d = p.difference(retire) if p.intersects(retire) else p
        apres += [g for g in getattr(d, "geoms", [d]) if g.geom_type == "Polygon" and g.area > 1e-6]
    return avant, apres, retire


def fabriquer(c):
    src, dst = os.path.join(M, c["src"]), os.path.join(M, c["dst"])
    avant, apres, _ = nouveau_cuivre(c)
    shutil.rmtree(os.path.dirname(dst), ignore_errors=True)
    os.makedirs(os.path.dirname(dst))
    for f in sorted(os.listdir(os.path.dirname(src))):
        cible = os.path.join(os.path.dirname(dst), f.replace(os.path.basename(src), os.path.basename(dst), 1))
        if f.endswith("F_Cu.gtl"):
            gbr.ecrire_regions(cible, unary_union(apres), "Copper,L1,Top")
        else:
            shutil.copy(os.path.join(os.path.dirname(src), f), cible)


def pastilles(C, cx, cy):
    """Les quatre pastilles du bouton : {(côté, rang): pastille}."""
    out = {}
    for sx in (-1, 1):
        for sy in (-1, 1):
            q = min(C.pads[False], key=lambda q: math.hypot(q[0] - cx - sx * DX, q[1] - cy - sy * DY))
            assert math.hypot(q[0] - cx - sx * DX, q[1] - cy - sy * DY) < 0.05, (cx, cy, sx, sy)
            out[(sx, sy)] = q
    return out


def verifier(c):
    from verifier_brochages import Carte
    import brochages_cartes as B
    src, dst = os.path.join(M, c["src"]), os.path.join(M, c["dst"])
    cpl = os.path.join(M, c["cpl"])
    # 1. cuivre de la face dessus : rien d'ajouté, rien de retiré en dehors des coupes, pas de copeau
    avant, _, retire = nouveau_cuivre(c)
    neuf = gbr.couche(dst + "-F_Cu.gtl")
    a, n = unary_union(avant), unary_union(neuf)
    retrait = a.difference(n)
    assert n.difference(a).area < 1e-6, "du cuivre a été ajouté"
    assert retrait.difference(retire.buffer(1e-4)).area < 1e-6, "du cuivre a été retiré hors des coupes"
    assert abs(retrait.area - c["retrait"]) < 1e-3, (retrait.area, c["retrait"])
    assert len(neuf) == len(avant) + 2, (len(neuf), len(avant))
    # 2. les autres fichiers sont ceux d'origine
    autres = [f for f in sorted(os.listdir(os.path.dirname(dst))) if not f.endswith("F_Cu.gtl")]
    assert len(autres) == len(os.listdir(os.path.dirname(src))) - 1
    for f in autres:
        origine = os.path.join(os.path.dirname(src), f.replace(os.path.basename(dst), os.path.basename(src), 1))
        assert filecmp.cmp(os.path.join(os.path.dirname(dst), f), origine, shallow=False), f
    # 3. câblage du bouton, lu dans le cuivre
    A, N = Carte(src, cpl), Carte(dst, cpl)
    for C in (A, N):
        C.controler(c["module"], "E73", B.E73_ALIM)
    seul = lambda C, q: sum(1 for qs in C.pads.values() for p in qs if p[3] == q[3]) == 1
    cx, cy = c["centre"]
    P = pastilles(N, cx, cy)
    entree = N.groupe(c["module"], B.E73[c["broche"]])
    libres = [k for k in P if k not in (c["entree"], c["masse"])]
    assert entree is not None and P[c["entree"]][3] == entree, f"la pastille d'entrée n'est plus sur {c['broche']}"
    assert P[c["masse"]][3] == N.GND, "la pastille de masse n'est plus à la masse"
    assert c["entree"][0] == -c["masse"][0] and c["entree"][1] == -c["masse"][1], "entrée et masse ne sont pas en diagonale"
    for k in libres:
        assert seul(N, P[k]), f"pastille {k} encore reliée"
        ile = [g for g in neuf if g.contains(P[k][2].representative_point())]
        assert len(ile) == 1 and abs(ile[0].area - PASTILLE) < 1e-6, f"pastille {k} : cuivre inattendu"
    assert B.bouton(A, c["bouton"]) == "MEME COTE" and B.bouton(N, c["bouton"]) == "OK"
    # 4. toutes les autres liaisons sont celles d'origine (mêmes groupes de pastilles)
    touchees = {(round(P[k][0], 2), round(P[k][1], 2)) for k in libres}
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
    cote = lambda k: ("bas" if k[1] < 0 else "haut") + " " + ("gauche" if k[0] < 0 else "droite")
    print(f"{c['nom']} : {len(neuf)} îlots de cuivre dessus ({len(avant)} à l'origine), {retrait.area:.2f} mm² de piste"
          f" retirés, rien d'ajouté ; {len(autres)} autres fichiers identiques ; {sum(len(v) for v in gn)} pastilles sur"
          f" les mêmes liaisons ; {c['bouton']} : entrée ({c['broche']}) en {cote(c['entree'])}, masse en {cote(c['masse'])}")


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    for nom in (args or CARTES):
        if "--verifier" not in sys.argv[1:]:
            fabriquer(CARTES[nom])
        verifier(CARTES[nom])
