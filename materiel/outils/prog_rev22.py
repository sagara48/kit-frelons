#!/usr/bin/env python3
"""Platine de programmation rev2.1 -> rev2.2 : J2 (Cortex 10 points) remis dans le bon sens.

En rev2, rev2.1 et rev3, l'empreinte de J2 est l'image dans un miroir du brochage Cortex : la broche 2 est sous la 1 et
la 3 à sa droite (vue de dessus, Y vers le haut). Vu de dessus, le brochage Cortex met la 2 à côté de la 1 sur l'autre
rangée et la 3 à la suite de la 1 sur la même rangée : avec les rangées le long de X, broche 1 à gauche, les impaires
sont sur la rangée du bas (Y = 20,4) et les paires sur celle du haut (Y = 23,6). Aucun sens de fiche ne rattrape un
miroir : il faut échanger les deux rangées de signaux.

    rangée du bas  (impaires) : 1 VTref (3V1), 3 GND, 5 GND, 7 libre, 9 GND
    rangée du haut (paires)   : 2 SWDIO (DIO), 4 SWCLK (CLK), 6, 8, 10 libres

Retouches, sur la rev2.1 :
- dessus : 3V1 descend par X = 30,4 et entre dans la pastille du bas à gauche ; DIO et CLK s'arrêtent sur deux vias sous
  la rangée du bas ; les masses 3, 5, 9 (bas) sont reliées par une piste sous la rangée et une via vers le plan ;
- dessous : DIO et CLK remontent dans le plan de masse jusqu'à deux vias au-dessus de la rangée du haut, reliées aux
  pastilles 2 et 4 ; les vias de masse qui touchaient les pastilles 6 et 10 sont supprimées ;
- sérigraphie : point de la broche 1 déplacé en bas à gauche.

    python3 prog_rev22.py              # écrit programmation/gerber_rev2.2 depuis gerber_rev2.1
"""
import os
import shutil
import sys

from shapely.geometry import box
from shapely.ops import unary_union

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
from gbr import couche, percages  # noqa: E402
from ecrire import ecrire_gerber, piste, rect, rond  # noqa: E402

SRC = os.path.join(ICI, "..", "programmation", "gerber_rev2.1")
DST = os.path.join(ICI, "..", "programmation", "gerber_rev2.2")
VIA, PERCE, ISO = 0.8, 0.4, 0.25
V_DIO_BAS, V_CLK_BAS = (31.46, 17.5), (32.73, 17.5)      # fin des pistes du dessus
V_DIO_HAUT, V_CLK_HAUT = (31.46, 25.2), (32.73, 25.2)    # au-dessus des pastilles 2 et 4 (la seconde existe déjà)
V_GND = (35.9, 17.7)
SUPPRIMEES = [(34.0, 25.2), (36.54, 25.2)]               # vias de masse des anciennes pastilles 5 et 9 (désormais 6 et 10)
NOUVELLES = [V_DIO_BAS, V_CLK_BAS, V_DIO_HAUT, V_GND]
PT1_ANCIEN, PT1 = (30.4, 25.3), (30.4, 18.6)


def dessus(T):
    g = unary_union(T)
    efface = [
        box(30.9, 24.81, 31.95, 27.0),                   # ancienne descente du 3V1 vers la pastille du haut
        box(31.2, 17.95, 31.72, 19.19),                  # DIO entre sa via et la pastille du bas
        box(32.47, 17.95, 32.99, 19.19),                 # CLK entre sa via et la pastille du bas
        box(33.55, 24.81, 34.45, 25.7), box(36.09, 24.81, 36.99, 25.7),   # ponts et vias des anciennes masses 5 et 9
    ]
    g = g.difference(unary_union(efface))
    ajout = [
        piste([(31.0, 26.5), (30.4, 26.5), (30.4, 20.4), (31.46, 20.4)], 0.5),        # 3V1 -> broche 1 (bas)
        rond(*V_DIO_BAS, VIA), rond(*V_CLK_BAS, VIA),
        rond(*V_DIO_HAUT, VIA), rect(V_DIO_HAUT[0], 24.95, 0.5, 0.6),                  # via + pont vers la broche 2 (haut)
        piste([(32.73, 19.3), (32.73, 18.55), (36.54, 18.55), (36.54, 19.3)], 0.3),     # masses 3, 5, 9 (bas)
        piste([(34.0, 18.55), (34.0, 19.3)], 0.3),
        piste([(35.9, 18.55), V_GND], 0.3), rond(*V_GND, VIA),
    ]
    return g.union(unary_union(ajout))


def dessous(Bc):
    g = unary_union(Bc)
    iles = sorted(list(g.geoms) if hasattr(g, "geoms") else [g], key=lambda q: -q.area)
    plan, autres = iles[0], iles[1:]
    dio = unary_union([piste([V_DIO_BAS, V_DIO_HAUT], 0.3), rond(*V_DIO_BAS, VIA), rond(*V_DIO_HAUT, VIA)])
    clk = unary_union([piste([V_CLK_BAS, V_CLK_HAUT], 0.3), rond(*V_CLK_BAS, VIA), rond(*V_CLK_HAUT, VIA)])
    couloir = box(V_DIO_BAS[0], V_DIO_BAS[1], V_CLK_HAUT[0], V_CLK_HAUT[1])           # pas de lamelle de plan isolée entre les deux
    plan = plan.difference(unary_union([dio, clk, couloir]).buffer(ISO, join_style=1))
    return unary_union([plan] + autres + [dio, clk])


def serigraphie(S):
    garde = [s for s in S if not (abs(s.centroid.x - PT1_ANCIEN[0]) < 0.3 and abs(s.centroid.y - PT1_ANCIEN[1]) < 0.3 and s.area < 0.3)]
    assert len(garde) == len(S) - 1, "point de la broche 1 introuvable"
    return unary_union(garde + [rond(*PT1, 0.5)])


def percage(path):
    lignes = open(path).read().splitlines()
    sup = {f"X{x:.3f}Y{y:.3f}" for x, y in SUPPRIMEES}
    out, outil = [], None
    for l in lignes:
        if l in sup: continue
        if l.startswith("T") and not l.startswith("TF"): outil = l
        out.append(l)
        if l == "T1" and outil == "T1":
            out += [f"X{x:.3f}Y{y:.3f}" for x, y in NOUVELLES]
    open(path, "w").write("\n".join(out) + "\n")


if __name__ == "__main__":
    if os.path.isdir(DST): shutil.rmtree(DST)
    shutil.copytree(SRC, DST)
    p = os.path.join(DST, "prog-")
    ecrire_gerber(p + "F_Cu.gtl", dessus(couche(p + "F_Cu.gtl")), "Copper,L1,Top")
    ecrire_gerber(p + "B_Cu.gbl", dessous(couche(p + "B_Cu.gbl")), "Copper,L2,Bot")
    ecrire_gerber(p + "F_Silkscreen.gto", serigraphie(couche(p + "F_Silkscreen.gto")), "Legend,Top")
    percage(p + "PTH.drl")
    t = [(round(x, 2), round(y, 2)) for x, y, d in percages(p + "PTH.drl") if d == PERCE]
    assert all((round(x, 2), round(y, 2)) in t for x, y in NOUVELLES) and not any(s in t for s in SUPPRIMEES)
    print("rev2.2 écrite dans", os.path.relpath(DST))
