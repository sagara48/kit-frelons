"""Pièces à imprimer de la balise d'appât, dessinées à leur place (repère de cotes.py)."""
import os
import sys
from math import cos, radians, sin

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "station", "cao"))
import cadquery as cq  # noqa: E402
from outils import W, boite, cyl, cyl_x, cyl_y, tourne  # noqa: E402

from cotes import *  # noqa: E402,F401,F403

DEMI = LONG_C / 2 + JEU_FOURREAU           # demi-côté du trou d'un fourreau
EXT = DEMI + FOUR_E                        # demi-côté extérieur d'un fourreau, en X
YC = CONSOLE_L / 2


def sur_pente(s0, s1, n0, n1, y0, y1):
    """Pavé donné dans le repère du panneau : s le long de la pente depuis l'arête basse, n perpendiculaire (0 = dessous)."""
    b = boite(-s1, -s0, y0, y1, n0, n1)                       # la pente monte vers -X
    return tourne(b, PAN_PENTE, (0, 1, 0)).translate((PAN_X_BAS, 0, PAN_Z_BAS))


def panneau(jeu=0.0):
    return sur_pente(-jeu, PAN_L + jeu, -jeu, PAN_E + jeu, -PAN_W / 2 - jeu, PAN_W / 2 + jeu)


def fourreau(z0, z1, inserts=True):
    """Manchon carré autour du longeron, deux vis de pression M4 dans le flanc +Y (inserts à chaud)."""
    s = boite(-EXT, EXT, -YC, YC, z0, z1).cut(boite(-DEMI, DEMI, -DEMI, DEMI, z0 - 1, z1 + 1))
    if inserts:
        for z in (z0 + 14, z1 - 14):
            s = s.cut(cyl_y(INSERT_M4, DEMI - 0.5, YC + 0.5, 0, z))
    return s


def console(z_haut, x1, x_ame, vis_x, vis_y=0.0):
    """Console imprimée couchée sur le flanc : fourreau, bras horizontal, âme ajourée. vis_x : inserts M4 dans le bras."""
    z0 = z_haut - FOUR_H
    s = fourreau(z0, z_haut)
    s = s.union(boite(EXT - 0.5, x1, -YC, YC, z_haut - BRAS_E, z_haut))
    ame = (W("XZ").polyline([(EXT - 0.5, z0), (x_ame, z_haut - BRAS_E + 0.5), (EXT - 0.5, z_haut - BRAS_E + 0.5)]).close()
           .extrude(-CONSOLE_L).translate((0, -YC, 0)))
    dx, dz = x_ame - EXT, FOUR_H - BRAS_E
    k = 0.52                                                   # évidement : triangle semblable, plus petit
    evid = (W("XZ").polyline([(EXT + 7, z0 + dz * (1 - k) - 2), (EXT + 7 + dx * k * 0.86, z_haut - BRAS_E - 6), (EXT + 7, z_haut - BRAS_E - 6)])
            .close().extrude(-CONSOLE_L - 2).translate((0, -YC - 1, 0)))
    s = s.union(ame).cut(evid)
    for x in vis_x:
        s = s.cut(cyl(INSERT_M4, z_haut - 7.5, z_haut + 0.5, x, vis_y))
    return s


def console_tete():
    return console(Z_BOIT_BAS, BRAS_TETE_X1, 100.0, VIS_BOIT_X, VIS_BOIT_Y)


def console_pot():
    return console(Z_BRAS_POT, BRAS_POT_X1, X_POT, VIS_COUPELLE_X)


def coupelle_pot():
    r_int, r_ext = POT_D / 2 + 1.5, POT_D / 2 + 1.5 + COUPELLE_E
    s = cyl(2 * r_ext, Z_BRAS_POT, Z_BRAS_POT + COUPELLE_H, X_POT).cut(cyl(2 * r_int, Z_POT_BAS, Z_BRAS_POT + COUPELLE_H + 1, X_POT))
    for x in VIS_COUPELLE_X:                                   # vis M4 à tête fraisée, noyées sous le pot
        s = s.cut(cyl(M4, Z_BRAS_POT - 1, Z_POT_BAS + 1, x))
        s = s.cut(W().circle(M4 / 2).workplane(offset=COUPELLE_E).circle(M4 / 2 + COUPELLE_E).loft().translate((x, 0, Z_BRAS_POT + 0.01)))
    for a in (90, 210, 330):                                   # trous d'écoulement
        s = s.cut(cyl(4.0, Z_BRAS_POT - 1, Z_POT_BAS + 1, X_POT + 36 * cos(radians(a)), 36 * sin(radians(a))))
    return s


def plateau_pose():
    """Disque blanc posé sur le couvercle : fond uni pour la caméra, jupe qui le centre sur le couvercle."""
    s = cyl(PLATEAU_D, Z_COUV, Z_APPAT, X_POT).cut(cyl(TROU_MECHE, Z_COUV - 1, Z_APPAT + 1, X_POT))
    jupe = cyl(COUV_D + 1.2 + 5.0, Z_COUV - 7, Z_COUV, X_POT).cut(cyl(COUV_D + 1.2, Z_COUV - 8, Z_COUV + 1, X_POT))
    return s.union(jupe)


# ------------------------------------------------------------------ tête

POTEAUX = [(BOIT_X0 + 7.5, -BOIT_Y + 7.5), (BOIT_X0 + 7.5, BOIT_Y - 7.5), (BOIT_X1 - 7.5, -BOIT_Y + 7.5), (BOIT_X1 - 7.5, BOIT_Y - 7.5)]
Z_SORTIE = Z_BOIT_BAS + 24.0               # hauteur des passages de câbles dans la paroi arrière


def boitier():
    e = BOIT_E
    s = boite(BOIT_X0, BOIT_X1, -BOIT_Y, BOIT_Y, Z_BOIT_BAS, Z_BOIT_HAUT)
    s = s.cut(boite(BOIT_X0 + e, BOIT_X1 - e, -BOIT_Y + e, BOIT_Y - e, Z_BOIT_BAS + e, Z_BOIT_HAUT + 1))
    for x, y in POTEAUX:                                       # poteaux d'angle, insert M3 pour le couvercle
        s = s.union(boite(x - 4.5, x + 4.5, y - 4.5, y + 4.5, Z_BOIT_BAS + e - 0.5, Z_BOIT_HAUT))
        s = s.cut(cyl(INSERT_M3, Z_BOIT_HAUT - 7, Z_BOIT_HAUT + 1, x, y))
    # caméra d'appât : berceau, trou de l'objectif, lamage du verre dehors
    s = s.union(cyl(15.0, Z_BOIT_BAS + e - 0.5, Z_BOIT_BAS + e + 2.5, X_POT))
    s = s.cut(cyl(FENETRE_D, Z_BOIT_BAS - 1, Z_BOIT_BAS + e + 3, X_POT))
    s = s.cut(cyl(VERRE_D + 0.4, Z_BOIT_BAS - 1, Z_BOIT_BAS + VERRE_E + 0.1, X_POT))
    # deux vis M4 vers les inserts de la console
    for x in VIS_BOIT_X:
        s = s.cut(cyl(M4, Z_BOIT_BAS - 1, Z_BOIT_BAS + e + 1, x, VIS_BOIT_Y))
    # nervures qui calent la carte et les accus
    for y in (CARTE_Y0 + CARTE[1] + 0.6, ACCUS_Y0 - 0.6 - 1.6):
        s = s.union(boite(CARTE_X0 + 20, CARTE_X0 + 80, y, y + 1.6, Z_BOIT_BAS + e - 0.5, Z_BOIT_BAS + e + 4))
    # paroi arrière : embout vers le trou du longeron (câble de l'œil), passages du câble du panneau et de celui du moteur
    s = s.union(cyl_x(14.0, LONG_C / 2 + 0.5, BOIT_X0 + 0.5, 0, Z_SORTIE))
    s = s.cut(cyl_x(8.0, LONG_C / 2 - 1, BOIT_X0 + e + 1, 0, Z_SORTIE))
    s = s.cut(cyl_x(6.5, BOIT_X0 - 1, BOIT_X0 + e + 1, 30.0, Z_SORTIE))
    s = s.cut(cyl_x(6.5, BOIT_X0 - 1, BOIT_X0 + e + 1, -30.0, Z_SORTIE))        # câble du moteur de la lunette (à boucher s'il n'y en a pas)
    # trou de respiration au point bas, côté sud
    s = s.cut(cyl(2.0, Z_BOIT_BAS - 1, Z_BOIT_BAS + e + 1, BOIT_X1 - 14, BOIT_Y - 16))
    return s


Z_COUVERCLE = Z_BOIT_HAUT + COUV_E
CROCHETS_Y = (-34.0, 34.0)


def couvercle():
    """Plaque plate (elle s'imprime dessous sur le plateau), débordante pour faire goutte d'eau ; joint de mousse sur le bord du bac."""
    d = 2.4
    s = boite(BOIT_X0 + 0.6, PAN_X_BAS + 6.0, -BOIT_Y - d, BOIT_Y + d, Z_BOIT_HAUT, Z_COUVERCLE)   # avancée au sud : visière, et pied des crochets
    for x, y in POTEAUX:                                       # vis M3 à tête fraisée
        s = s.cut(cyl(M3, Z_BOIT_HAUT - 1, Z_COUVERCLE + 1, x, y))
        s = s.cut(W().circle(M3 / 2).workplane(offset=1.8).circle(M3 / 2 + 1.8).loft().translate((x, y, Z_COUVERCLE - 1.79)))
    # deux crochets pour l'arête basse du panneau : siège, butée, petit retour par-dessus
    for y in CROCHETS_Y:
        y0, y1 = y - 7, y + 7
        pied = boite(PAN_X_BAS - 30, PAN_X_BAS + 5, y0, y1, Z_COUVERCLE - 0.5, PAN_Z_BAS + 16)
        garde = sur_pente(-4.5, 30, -30, PAN_E + 4.5, y0, y1)                 # ce qu'on garde du pied : sous le panneau, et la butée
        croc = pied.intersect(garde)
        croc = croc.cut(sur_pente(-0.4, 60, -0.3, PAN_E + 0.5, y0 - 1, y1 + 1))  # logement du cadre
        croc = croc.cut(sur_pente(5.0, 60, PAN_E, PAN_E + 10, y0 - 1, y1 + 1))    # le retour ne couvre que 5 mm
        s = s.union(croc)
    return s


Z_APPUI = PAN_Z_HAUT                         # arête haute du dessous du panneau
APPUI_Z0, APPUI_Z1 = PAN_Z_HAUT - 46.0, PAN_Z_HAUT + 14.0


def appui_panneau():
    """Fourreau sur le longeron qui porte l'arête haute du panneau : siège et butée ; le mors se visse par-dessus."""
    s = fourreau(APPUI_Z0, APPUI_Z1)
    bloc = boite(EXT - 0.5, PAN_X_HAUT + 34, -YC, YC, APPUI_Z0, APPUI_Z1 + 12)
    garde = sur_pente(PAN_L - 30, PAN_L + 30, -40, PAN_E, -YC, YC).union(sur_pente(PAN_L, PAN_L + 30, -40, PAN_E + 9, -YC, YC))
    bloc = bloc.intersect(garde).cut(sur_pente(PAN_L - 60, PAN_L + 0.4, -0.3, PAN_E + 20, -YC - 1, YC + 1))
    s = s.union(bloc)
    # insert M4 pour la vis du mors, perpendiculaire au panneau, dans la butée
    axe = cyl(INSERT_M4, PAN_E + 9 - 8, PAN_E + 9 + 1, -(PAN_L + 5.5), 0)
    s = s.cut(tourne(axe, PAN_PENTE, (0, 1, 0)).translate((PAN_X_BAS, 0, PAN_Z_BAS)))
    return s


def mors_panneau():
    """Plaquette qui pince le dessus du cadre contre le siège : une vis M4 dans la butée de l'appui."""
    s = sur_pente(PAN_L - 16, PAN_L + 11, PAN_E + 9.2, PAN_E + 14.2, -YC, YC)
    s = s.union(sur_pente(PAN_L - 16, PAN_L - 0.6, PAN_E + 0.3, PAN_E + 9.3, -YC, YC))
    axe = cyl(M4, PAN_E + 8, PAN_E + 15, -(PAN_L + 5.5), 0)
    return s.cut(tourne(axe, PAN_PENTE, (0, 1, 0)).translate((PAN_X_BAS, 0, PAN_Z_BAS)))


# ------------------------------------------------------------------ œil

Z_OEIL_FOND = Z_LONG_HAUT + 3.0
OEIL_COL = 80.0                              # collerette du haut du corps
R_VIS_DOME = 35.0
AZ_VIS_DOME = (30, 150, 270)
PI_Y = 11.0                                  # plan du circuit du Pi, en avant de l'axe


def corps_oeil():
    s = cyl(48.0, Z_OEIL_BAS, Z_LONG_HAUT - 9)
    s = s.union(W().circle(24.0).workplane(offset=9.0).circle(OEIL_D / 2).loft().translate((0, 0, Z_LONG_HAUT - 9)))
    s = s.union(cyl(OEIL_D, Z_LONG_HAUT, Z_OEIL_PONT - 13))
    s = s.union(W().circle(OEIL_D / 2).workplane(offset=7.0).circle(OEIL_COL / 2).loft().translate((0, 0, Z_OEIL_PONT - 13)))
    s = s.union(cyl(OEIL_COL, Z_OEIL_PONT - 6, Z_OEIL_PONT))
    # logement du tube, passage du câble, chambre
    s = s.cut(boite(-DEMI, DEMI, -DEMI, DEMI, Z_OEIL_BAS - 1, Z_LONG_HAUT))
    s = s.cut(cyl(13.0, Z_LONG_HAUT - 1, Z_OEIL_FOND + 1))
    s = s.cut(cyl(OEIL_D - 8.0, Z_OEIL_FOND, Z_OEIL_PONT + 1))
    s = s.cut(cyl(62.4, Z_OEIL_PONT - PLATINE_E, Z_OEIL_PONT + 1))            # feuillure de la cuvette
    s = s.cut(W().circle(28.2).workplane(offset=3.2).circle(31.4).loft().translate((0, 0, Z_OEIL_PONT - PLATINE_E - 3.2)))   # siège conique
    # deux glissières pour le Raspberry Pi, debout
    for sx in (-1, 1):
        g = boite(sx * 14.2, sx * 19.5, PI_Y - 3.5, PI_Y + 3.5, Z_OEIL_FOND - 0.5, Z_OEIL_FOND + 40)
        g = g.cut(boite(sx * 14.0, sx * 15.6, PI_Y - 0.9, PI_Y + 0.9, Z_OEIL_FOND + 2, Z_OEIL_FOND + 41))
        s = s.union(g)
    # trois inserts M3 pour la bague du dôme, deux inserts M4 pour serrer le tube
    for a in AZ_VIS_DOME:
        s = s.cut(cyl(INSERT_M3, Z_OEIL_PONT - 6.5, Z_OEIL_PONT + 1, R_VIS_DOME * cos(radians(a)), R_VIS_DOME * sin(radians(a))))
    for z in (Z_OEIL_BAS + 8, Z_OEIL_BAS + 22):
        s = s.cut(cyl_y(INSERT_M4, DEMI - 0.5, 25, 0, z))
    return s


CAM_PAS = (21.0, 12.5)
Z_CUV_FOND = Z_OEIL_PONT - CUV_PROF          # dessus du fond de la cuvette


def cuvette_oeil():
    """Cuvette qui porte la caméra sous le plan du dôme : seul le sommet de l'objectif dépasse, et il voit l'horizon."""
    s = cyl(62.0, Z_OEIL_PONT - PLATINE_E, Z_OEIL_PONT)                        # collerette, dans la feuillure du corps
    s = s.union(W().circle(28.0).workplane(offset=3.0).circle(31.0).loft().translate((0, 0, Z_OEIL_PONT - PLATINE_E - 3.0)))
    s = s.union(cyl(56.0, Z_CUV_FOND - 3.0, Z_OEIL_PONT - PLATINE_E))
    s = s.cut(cyl(51.0, Z_CUV_FOND, Z_OEIL_PONT + 1))
    s = s.cut(boite(-9.5, 9.5, 15.0, 18.0, Z_CUV_FOND - 4, Z_CUV_FOND + 1))    # passage de la nappe
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = sx * CAM_PAS[0] / 2, sy * CAM_PAS[1] / 2
            s = s.union(cyl(5.0, Z_CUV_FOND - 0.5, Z_CUV_FOND + 3.5, x, y)).cut(cyl(1.7, Z_CUV_FOND - 4, Z_CUV_FOND + 4.5, x, y))
    return s


def bague_dome():
    """Bague qui pince la collerette du dôme ; son bord intérieur est en biseau pour ne pas cacher l'horizon."""
    z0 = Z_OEIL_PONT
    s = cyl(OEIL_COL, z0, z0 + 5.0).cut(cyl(DOME_D + 1.0, z0 - 1, z0 + 6))
    s = s.cut(cyl(DOME_COL + 0.8, z0 - 1, z0 + DOME_E + 0.3))                  # logement de la collerette
    biseau = (W().circle(DOME_D / 2 + 0.4).workplane(offset=1.8).circle(DOME_D / 2 + 0.4 + 6.5).loft().translate((0, 0, z0 + DOME_E + 1.4)))
    s = s.cut(biseau)
    for a in AZ_VIS_DOME:                                      # vis M3 à tête fraisée : rien ne dépasse devant l'objectif
        x, y = R_VIS_DOME * cos(radians(a)), R_VIS_DOME * sin(radians(a))
        s = s.cut(cyl(M3, z0 - 1, z0 + 6, x, y))
        s = s.cut(W().circle(M3 / 2).workplane(offset=1.8).circle(M3 / 2 + 1.8).loft().translate((x, y, z0 + 5.0 - 1.79)))
    return s


IMPRIMEES = [console_tete, console_pot, coupelle_pot, plateau_pose, boitier, couvercle, appui_panneau, mors_panneau,
             corps_oeil, cuvette_oeil, bague_dome]
