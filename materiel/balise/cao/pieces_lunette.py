"""Lunette sur pivot et porte de vitesse de la balise d'appât (repère de cotes.py).

Lunette : caméra HQ et objectif de 8 mm qui tournent autour du longeron, dessinée tournée vers +X (le sud).
  pièces fixes : manchon_pivot, chapeau_pivot ;
  pièces qui tournent : couronne_lunette, berceau_lunette, porte_pi, capot_lunette, larmier.
Porte de vitesse : le même œil (corps_oeil, cuvette_oeil, bague_dome) sur un tube d'un mètre ; pièces en plus :
  douille_piquet, bouchon_piquet, berceau_batterie. Elle est dessinée dans son propre repère, le sol en z = 0.
"""
import os
import sys
from math import acos, asin, cos, pi, sin, sqrt

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "station", "cao"))
import cadquery as cq  # noqa: E402
from outils import W, boite, contour_gt2, cyl, cyl_x, cyl_y, tourne  # noqa: E402

from cotes import *  # noqa: E402,F401,F403
from pieces_balise import DEMI, EXT, YC, fourreau  # noqa: E402


def entraxe(dents_a, dents_b, courroie_mm, pas=2.0):
    """Entraxe de deux poulies pour une courroie fermée de longueur donnée."""
    ra, rb = dents_a * pas / (2 * pi), dents_b * pas / (2 * pi)

    def longueur(c):
        return 2 * sqrt(c * c - (ra - rb) ** 2) + pi * (ra + rb) + 2 * (ra - rb) * asin((ra - rb) / c)

    bas, haut = abs(ra - rb) + 0.5, courroie_mm
    for _ in range(60):
        milieu = (bas + haut) / 2
        bas, haut = (milieu, haut) if longueur(milieu) < courroie_mm else (bas, milieu)
    return (bas + haut) / 2


MOT_ENT = entraxe(COUR_DENTS, POULIE_DENTS, COURROIE_MM)      # 40,0 mm avec 88 dents, 20 dents et une courroie de 200
MOT_X = -MOT_ENT                                              # le moteur est au nord de l'axe, au-dessus de rien
Z_MOLETTE = (Z_ROUL_BAS + ROUL_L + Z_ROUL_HAUT) / 2           # vis de blocage : elle appuie sur le manchon, entre les roulements
R_BUTEE = CAPOT_R - CAPOT_E / 2                               # rayon moyen de la jupe du capot
Z_DENT_BAS, Z_BUTEE_HAUT = Z_PIV + 8.5, Z_PIV + 13.0          # dent sous la jupe, plot sur la platine : butée à ±174°
X_VISIERE = 85.0                                              # bout de la visière : plus longue, elle entrerait dans le haut du champ
Z_FENETRE, FENETRE_Y = Z_PIV + 44.0, 21.0                     # fenêtre de l'objectif dans la jupe : sa pointe basse, sa demi-largeur
TOURNANTES = ("couronne_lunette", "berceau_lunette", "porte_pi", "capot_lunette", "larmier", "camera_lunette", "raspberry_lunette")


def lumiere(d, course, x, y, z0, z1):
    """Trou oblong vertical, allongé de `course` le long de X : le moteur recule pour tendre la courroie."""
    return W().slot2D(course + d, d, 0).extrude(z1 - z0).translate((x, y, z0))


def manchon_pivot():
    """Manchon fixe : serré sur le longeron par deux vis sans tête, il porte les deux roulements, le moteur et la butée."""
    e = PIV_PLAT_E
    s = cyl(PIV_D, Z_PIV, Z_PIV_HAUT).union(cyl(38.0, Z_PIV, Z_ROUL_BAS))                 # portée, épaulement sous la bague intérieure
    s = s.union(cyl(64.0, Z_PIV, Z_PIV + e))
    s = s.union(boite(MOT_X - 27, MOT_X + 27, -26, 26, Z_PIV, Z_PIV + e))                 # patte du moteur : elle lui sert de toit
    s = s.union(boite(-R_BUTEE - 2.5, -R_BUTEE + 2.5, -3, 3, Z_PIV + e - 0.5, Z_BUTEE_HAUT))   # plot de butée, sous la jupe du capot
    s = s.cut(boite(-DEMI, DEMI, -DEMI, DEMI, Z_PIV - 1, Z_PIV_HAUT + 1))                 # logement du tube
    s = s.cut(cyl(PIV_D + 2, Z_JONC, Z_JONC + 1.7).cut(cyl(33.0, Z_JONC - 1, Z_JONC + 3)))    # gorge du circlips
    for sy in (-1, 1):                                                                   # vis de pression M4 sans tête
        s = s.cut(cyl_y(INSERT_M4, sy * (DEMI - 0.5), sy * (PIV_D / 2 + 1), 0, Z_PIV_HAUT - 6))
    s = s.cut(lumiere(23.0, MOT_COURSE, MOT_X, 0, Z_PIV - 1, Z_PIV + e + 1))              # bossage du moteur
    for sx in (-1, 1):
        for sy in (-1, 1):
            s = s.cut(lumiere(M3, MOT_COURSE, MOT_X + sx * MOT_ENTRAXE / 2, sy * MOT_ENTRAXE / 2, Z_PIV - 1, Z_PIV + e + 1))
    return s


VIS_BERCEAU = [(34.0, -24.5), (34.0, 24.5), (48.0, -24.5), (48.0, 24.5)]
VIS_PORTE_PI = [(-38.0, -27.0), (-38.0, 27.0)]
VIS_CAPOT = [(40.0, -24.5), (40.0, 24.5), (-43.2, 0.0)]


def couronne_lunette(lisse=False):
    """Couronne qui tourne sur les roulements : poulie GT2 de 88 dents, deux bras (la caméra au sud, le Raspberry Pi au nord).
    lisse : la denture remplacée par un cylindre, pour le fichier STEP de l'ensemble (88 dents pèsent plusieurs mégaoctets)."""
    pts, r_ext = contour_gt2(COUR_DENTS)
    s = cyl(2 * r_ext, *Z_DENTS) if lisse else W().polyline(pts).close().extrude(Z_DENTS[1] - Z_DENTS[0]).translate((0, 0, Z_DENTS[0]))
    s = s.union(cyl(59.0, Z_COUR_BAS, Z_DENTS[0])).union(cyl(COUR_D, Z_DENTS[1], Z_PLAT_HAUT))
    z0, y1 = Z_PLAT_HAUT - BRAS_PIV_E, JOUE_Y[1] + 0.5
    s = s.union(boite(18, R_BRAS, -y1, y1, z0, Z_PLAT_HAUT).intersect(cyl(2 * R_BRAS, z0 - 1, Z_PLAT_HAUT + 1)))
    s = s.union(boite(-46, -18, -34, 34, z0, Z_PLAT_HAUT))
    s = s.cut(cyl(43.0, Z_COUR_BAS - 1, Z_PLAT_HAUT + 1))
    s = s.cut(cyl(ROUL_D + 0.1, Z_COUR_BAS - 1, Z_ROUL_BAS + ROUL_L + 0.2))               # siège du roulement bas, ouvert en bas
    s = s.cut(cyl(ROUL_D + 0.1, Z_ROUL_HAUT - 0.2, Z_PLAT_HAUT + 1))                      # siège du roulement haut, ouvert en haut
    cone = W().circle(21.5).workplane(offset=2.05).circle((ROUL_D + 0.1) / 2).loft()      # fond du siège en cône : pas de surplomb, la pièce étant imprimée retournée
    s = s.cut(cone.translate((0, 0, Z_ROUL_HAUT - 0.2 - 2.05 + 0.01)))
    s = s.cut(cyl_y(INSERT_M4, 20, COUR_D / 2 + 1, 0, Z_MOLETTE))                         # vis de blocage, vers +Y
    for x, y in VIS_BERCEAU + VIS_PORTE_PI:                                               # vis M3, la tête sous le bras
        s = s.cut(cyl(M3, z0 - 1, Z_PLAT_HAUT + 1, x, y))
    return s


def vers_camera(local):
    """Du repère de la caméra (x le long de l'axe optique, origine au centre de la face avant de la carte) à celui de la balise."""
    return tourne(local, -LUN_SITE, (0, 1, 0)).translate((LUN_XC, 0, LUN_ZC))


def berceau_lunette():
    """Berceau de la caméra HQ : semelle, dosseret incliné de 18°, deux joues qui portent le capot. Vissé par-dessous le bras."""
    zs, (y0, y1) = Z_PLAT_HAUT, JOUE_Y
    dos = boite(-9.6, -6.6, -y0 - 0.5, y0 + 0.5, -24, 21)                                 # dosseret, 5 mm derrière la carte
    for sy in (-1, 1):
        for sz in (-1, 1):
            dos = dos.union(cyl_x(6.0, -6.7, -1.6, sy * CAM_HQ_PAS / 2, sz * CAM_HQ_PAS / 2))
            dos = dos.cut(cyl_x(2.1, -10, -1.5, sy * CAM_HQ_PAS / 2, sz * CAM_HQ_PAS / 2))  # vis M2,5 dans le plastique
    dos = dos.cut(boite(-10, -6, -9, 9, -25, -11))                                        # passage de la nappe, en bas
    s = vers_camera(dos).intersect(boite(0, 80, -30, 30, zs, Z_TOIT))
    s = s.union(boite(29, 56, -y1, y1, zs, zs + 3.0).intersect(cyl(2 * R_BRAS, zs - 1, zs + 4)))    # semelle
    for sy in (-1, 1):
        s = s.union(boite(29, 52, sy * y0, sy * y1, zs, Z_TOIT))                          # joue
    for x, y in VIS_BERCEAU:
        s = s.cut(cyl(INSERT_M3, zs - 1, zs + 6.5, x, y))
    for x, y in VIS_CAPOT[:2]:
        s = s.cut(cyl(INSERT_M3, Z_TOIT - 7, Z_TOIT + 1, x, y))
    return s


PI_PAS = (58.0, 23.0)                         # trous du Raspberry Pi Zero
PI_X = -36.4                                  # dos de sa carte


def porte_pi():
    """Plaque debout sur le bras nord : le Raspberry Pi de la lunette, composants vers l'axe ; sa colonne porte le capot."""
    zs, zc = Z_PLAT_HAUT, PI_LUN_Z
    s = boite(-46, -30, -34, 34, zs, zs + 6.0).union(boite(-42.0, -39.4, -34, 34, zs, zc + 19))
    s = s.union(boite(-47.0, -39.4, -5, 5, zs, Z_TOIT)).cut(cyl(INSERT_M3, Z_TOIT - 7, Z_TOIT + 1, *VIS_CAPOT[2]))
    for sy in (-1, 1):
        for sz in (-1, 1):
            y, z = sy * PI_PAS[0] / 2, zc + sz * PI_PAS[1] / 2
            s = s.union(cyl_x(5.5, -39.5, PI_X, y, z)).cut(cyl_x(2.1, -43, PI_X + 0.1, y, z))
    for x, y in VIS_PORTE_PI:
        s = s.cut(cyl(INSERT_M3, zs - 1, zs + 5.0, x, y))
    return s


def capot_lunette():
    """Capot tournant : toit, jupe qui descend jusqu'à la courroie, visière, dent de butée. Il s'imprime retourné."""
    r, ri = CAPOT_R, CAPOT_R - CAPOT_E
    s = cyl(2 * r, Z_TOIT, Z_TOIT + TOIT_E).union(boite(30, X_VISIERE, -27, 27, Z_TOIT, Z_TOIT + TOIT_E))    # toit et visière
    jupe = cyl(2 * r, Z_CAPOT_BAS, Z_TOIT).cut(cyl(2 * ri, Z_CAPOT_BAS - 1, Z_TOIT + 1))
    fenetre = [(-FENETRE_Y, Z_TOIT + 1), (-FENETRE_Y, Z_FENETRE + FENETRE_Y), (0, Z_FENETRE), (FENETRE_Y, Z_FENETRE + FENETRE_Y), (FENETRE_Y, Z_TOIT + 1)]
    jupe = jupe.cut(W("YZ").polyline(fenetre).close().extrude(40).translate((30, 0, 0)))     # fenêtre de l'objectif, en pointe : pas de pont à l'impression
    jupe = jupe.cut(boite(-4.5, 4.5, 50, 70, Z_CAPOT_BAS - 1, Z_MOLETTE + 5.5))           # passage de la vis de blocage, à l'est
    dent = cyl(2 * r, Z_DENT_BAS, Z_CAPOT_BAS + 1).cut(cyl(2 * ri, Z_DENT_BAS - 1, Z_CAPOT_BAS + 2))
    s = s.union(jupe).union(dent.intersect(boite(0, r + 1, -3.5, 3.5, Z_DENT_BAS - 1, Z_CAPOT_BAS + 2)))   # dent de butée, au sud
    for sy in (-1, 1):                                                                    # joues de la visière
        s = s.union(boite(58, X_VISIERE, sy * 24.6, sy * 27, Z_TOIT - 16, Z_TOIT))
    s = s.cut(cyl(31.0, Z_TOIT - 1, Z_TOIT + TOIT_E + 1))                                  # passage du longeron
    for x, y in VIS_CAPOT:                                                                # trois vis M3 : deux joues, une colonne
        s = s.cut(cyl(M3, Z_TOIT - 1, Z_TOIT + TOIT_E + 1, x, y))
    return s


def larmier():
    """Rebord collé sur le toit autour du longeron : l'eau du toit ne coule pas dans le trou."""
    return cyl(38.0, Z_TOIT + TOIT_E, Z_LARMIER).cut(cyl(31.0, Z_TOIT, Z_LARMIER + 1))


def chapeau_pivot():
    """Chapeau fixe, serré sur le longeron sous l'œil : sa jupe coiffe le rebord du toit qui tourne (chicane contre la pluie)."""
    z, r = Z_CHAPEAU, CHAPEAU_D / 2
    s = cyl(2 * r, z, z + CHAPEAU_H).union(cyl(2 * r, z - 5.5, z).cut(cyl(2 * r - 4.4, z - 6.5, z)))
    s = s.cut(boite(-DEMI, DEMI, -DEMI, DEMI, z - 1, z + CHAPEAU_H + 1))
    s = s.cut(cyl_y(M3, DEMI - 0.5, r + 1, 0, z + CHAPEAU_H / 2)).cut(cyl_y(INSERT_M3, r - 6, r + 1, 0, z + CHAPEAU_H / 2))
    return s


IMPRIMEES_LUNETTE = [manchon_pivot, couronne_lunette, berceau_lunette, porte_pi, capot_lunette, larmier, chapeau_pivot]


# ------------------------------------------------------------------ pièces du commerce de la lunette (pour l'assemblage)

def roulements():
    return [cyl(ROUL_D, z, z + ROUL_L).cut(cyl(PIV_D, z - 1, z + ROUL_L + 1)) for z in (Z_ROUL_BAS, Z_ROUL_HAUT)]


def camera_lunette():
    c = boite(0, 1.6, -CAM_HQ / 2, CAM_HQ / 2, -CAM_HQ / 2, CAM_HQ / 2).translate((-1.6, 0, 0))    # carte
    c = c.union(boite(0, 10.2, -CAM_HQ / 2, CAM_HQ / 2, -CAM_HQ / 2, CAM_HQ / 2))                  # monture CS
    c = c.union(cyl_x(OBJ_D, 10.2, CAM_HQ_PROF))                                                # objectif de 8 mm
    return vers_camera(c)


def raspberry_lunette():
    zc = PI_LUN_Z
    s = boite(PI_X, PI_X + 1.4, -PI_ZERO[2] / 2, PI_ZERO[2] / 2, zc - PI_ZERO[0] / 2, zc + PI_ZERO[0] / 2)
    return s.union(boite(PI_X + 1.4, PI_X + 4.6, -28, 28, zc - 10, zc + 10))


def moteur():
    s = boite(MOT_X - MOT_C / 2, MOT_X + MOT_C / 2, -MOT_C / 2, MOT_C / 2, Z_PIV - MOT_H, Z_PIV)
    return s.union(cyl(22.0, Z_PIV, Z_PIV + 2.0, MOT_X)).union(cyl(5.0, Z_PIV, Z_PIV + MOT_ARBRE, MOT_X))


Z_POULIE = Z_PIV + PIV_PLAT_E + 1.0           # dessous de la poulie du moteur, montée moyeu en bas


def poulie_moteur():
    z = Z_POULIE
    s = cyl(16.0, z, z + 8.0, MOT_X).union(cyl(12.2, z + 8.0, z + 15.0, MOT_X)).union(cyl(16.0, z + 15.0, z + 16.0, MOT_X))
    return s.cut(cyl(5.0, z - 1, z + 17, MOT_X))


def courroie():
    """La courroie tendue entre la couronne et la poulie (pour les images seulement)."""
    ra, rb = COUR_DENTS / pi + 0.5, POULIE_DENTS / pi + 0.5
    z0, z1 = Z_POULIE + 8.5, Z_POULIE + 14.5

    def bande(ep):
        a, b = ra - ep, rb - ep
        beta = acos((a - b) / MOT_ENT)
        pts = [(-a * cos(beta), a * sin(beta)), (-a * cos(beta), -a * sin(beta)),
               (MOT_X - b * cos(beta), -b * sin(beta)), (MOT_X - b * cos(beta), b * sin(beta))]
        return cyl(2 * a, z0, z1).union(cyl(2 * b, z0, z1, MOT_X)).union(W().polyline(pts).close().extrude(z1 - z0).translate((0, 0, z0)))

    return bande(0.0).cut(bande(1.4).translate((0, 0, -1)).union(bande(1.4).translate((0, 0, 1))))


# ------------------------------------------------------------------ porte de vitesse (repère propre : sol en z = 0)

PORTE_Z1 = PORTE_Z0 + PORTE_TUBE               # haut du tube de la porte
PORTE_DZ = PORTE_Z1 - Z_LONG_HAUT              # décalage qui amène les pièces de l'œil sur ce tube
DEMI_INT = LONG_C / 2 - LONG_E - 0.15          # demi-côté d'une pièce enfilée dans le tube
Z_BOUCHON = FER_HORS_SOL - 30.0                # dessous du bouchon : le fer y entre de 30 mm
Z_GOUPILLE = FER_HORS_SOL + 10.0               # vis M4 qui traverse le tube et le bouchon
Z_TROU_PORTE = Z_BATT + 175.0                  # trou de Ø 9 dans la face avant du tube : le câble de la batterie monte à l'œil


def douille_piquet():
    """Douille du bas du tube : elle le centre sur le fer rond planté dans le sol ; sa collerette bute sur le bout du tube."""
    z0 = PORTE_Z0
    s = boite(-DEMI_INT, DEMI_INT, -DEMI_INT, DEMI_INT, z0, z0 + 40)
    s = s.union(boite(-LONG_C / 2 - 2, LONG_C / 2 + 2, -LONG_C / 2 - 2, LONG_C / 2 + 2, z0 - 3, z0))
    return s.cut(cyl(FER_D + 1.0, z0 - 4, z0 + 41))


def bouchon_piquet():
    """Bouchon goupillé dans le tube par une vis M4 : il repose sur le bout du fer rond et porte la porte."""
    z0 = Z_BOUCHON
    s = boite(-DEMI_INT, DEMI_INT, -DEMI_INT, DEMI_INT, z0, z0 + 50).cut(cyl(FER_D + 1.0, z0 - 1, FER_HORS_SOL))
    return s.cut(cyl_y(M4, -DEMI_INT - 1, DEMI_INT + 1, 0, Z_GOUPILLE))


def berceau_batterie():
    """Fourreau à tablette : la batterie USB debout contre le tube, tenue par une sangle à boucle."""
    l, w, e = BATT
    s = fourreau(Z_BATT - 6, Z_BATT + 54)
    s = s.union(boite(EXT - 0.5, EXT + e + 7, -w / 2 - 3, w / 2 + 3, Z_BATT - 6, Z_BATT))            # tablette
    s = s.union(boite(EXT + e + 4, EXT + e + 7, -w / 2 - 3, w / 2 + 3, Z_BATT - 6, Z_BATT + 22))     # rebord avant
    for sy in (-1, 1):
        s = s.union(boite(EXT - 0.5, EXT + e + 7, sy * (w / 2 + 0.5), sy * (w / 2 + 3), Z_BATT - 6, Z_BATT + 22))
    s = s.cut(boite(-EXT - 1, -EXT + 2.2, -13, 13, Z_BATT + 30, Z_BATT + 33.5))                      # fente de la sangle, derrière le tube
    return s


IMPRIMEES_PORTE = [douille_piquet, bouchon_piquet, berceau_batterie]
