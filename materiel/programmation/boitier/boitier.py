#!/usr/bin/env python3
"""Boîtier imprimé de la platine de programmation (rev2, rev2.1, rev3 : même contour, mêmes trous, mêmes pointes).

Deux pièces, serrées par quatre vis M2 × 10 autotaraudeuses (tête cylindrique) qui traversent le couvercle et la carte
et se vissent dans les colonnes du fond :
- fond : la carte repose sur quatre colonnes et sur un appui sous les pointes (l'appui reprend l'effort quand on
  presse le tag) ;
- couvercle : un puits à la forme du tag (15,6 × 8 mm) au-dessus des pointes, qui pose le tag au bon endroit ;
  ouvertures pour le câble USB-C, la nappe J-Link, la LED et la pointe du multimètre sur les quatre points de mesure.

Repère : celui des Gerber de la carte (mm, origine au coin bas gauche vue de dessus), Z = 0 sous le fond.
Le puits est placé par le calcul : le tag est posé face contre les pointes, donc vu en miroir ; ses pastilles VDD
(3,9 ; 0,7), GND (5,65 ; 0,7), SWDIO (7,4 ; 2,45), SWDCLK (5,65 ; 2,45) tombent sur P1, P2, P3, P4 quand son coin
est en X = 39,6 - x, Y = 4,0 + y. Le tag occupe donc X 24,0 à 39,6 et Y 4,0 à 12,0 (cadre de sérigraphie).

    python3 boitier.py            # contrôles, STL, STEP et vues dans ce dossier
    python3 boitier.py --verifier # contrôles seuls

À mesurer avant d'imprimer : épaisseur de la carte (1,6 supposé), hauteur de J2 (sous 3,6 mm, sinon passe par
l'ouverture de la nappe), course des pointes (le tag libre est à 3,7 mm au-dessus de la carte).
"""
import os
import sys

import cadquery as cq

ICI = os.path.dirname(os.path.abspath(__file__))

# ---------------------------------------------------------------- cotes
CARTE = (46.0, 30.0, 1.5)        # longueur, largeur, rayon des coins (Edge_Cuts)
EP_CARTE = 1.6                   # à mesurer
JEU = 0.25                       # entre la carte et les parois
PAROI, FOND, PLAFOND = 1.8, 2.0, 1.4
SOUS_CARTE = 3.0                 # dégagement sous la carte (pattes de J1, trous des points de mesure)
SUR_CARTE = 3.6                  # dégagement au-dessus (USB-C 3,3 mm ; R, C, LED < 1,3 mm)
TROUS = [(3.0, 3.0), (3.0, 27.0), (43.5, 3.0), (43.5, 28.5)]   # vis ; le 5e trou (22,5 ; 28,5) reste libre
D_VIS_PASSAGE, D_VIS_AVANT_TROU, D_TETE, D_COLONNE = 2.4, 1.6, 4.4, 5.0
POINTES = {"3V1": (35.70, 4.70), "GND": (33.95, 4.70), "DIO": (32.20, 6.45), "CLK": (33.95, 6.45)}
H_POINTE = 3.5
TAG = (24.0, 39.6, 4.0, 12.0)    # emprise du tag posé (voir plus haut)
JEU_TAG = 0.15
MESURE = {"DIO": (22.3, 8.0), "CLK": (22.3, 10.54), "GND": (22.3, 13.08), "3V1": (22.3, 15.62)}
D_SONDE = 1.8
USB = (15.0, 9.4, 3.6)           # centre Y, largeur, hauteur de la prise (bouche au bord X = 0)
FICHE_USB = (12.6, 7.0)          # surmoulage de la fiche : passe dans la paroi
J2 = (34.0, 22.0, 11.4, 3.4)     # centre, ouverture : fiche de la nappe 11 x 3 mm (mesuree) + 0,2 de jeu par cote
ERGOT = (2.4, 1.2, -1)           # encoche de l'ergot (2 x 1 mm mesure, + jeu) au milieu du grand cote ; -1 = cote des pointes (Y bas), +1 = cote du bord
LED = (14.0, 28.0, 2.6)
# Appui du tag : le tag se pose face (composants) vers le bas sur un rebord a S_TAG au-dessus de la carte, ce qui fixe
# l'enfoncement des pointes a ENFONCE. Le rebord fait le tour du puits sauf sous la pile (bout X >= PILE_X, pile et
# languettes) et le long des pointes. Pas de butee contre un tag tourne d'un demi-tour : sous la pile retournee, la
# face du tag n'a pas 0,65 mm libres entre ses composants pour un plot ; le sens est donne par la pile gravee.
ENFONCE = 0.5
S_TAG = H_POINTE - ENFONCE
REBORD = (0.5, 1.0)              # largeur sous le bord du tag, epaisseur
PILE_X, POINTES_X = 34.0, 31.0   # le rebord s'arrete a X = 34 (pile, tag x < 5,6) et a X = 31 cote Y bas (pointes)
PILE_DESSUS = (44.0, 9.0)        # pile gravee a cote du puits, du cote ou elle doit aller
ELASTIQUE = (7.0, 3.0)           # bande elastique le long de X : centre Y, largeur
BROCHE1_J2 = (31.46, 21.365)   # broche 1 (VTref) en rev2.2 : rangée des impaires, côté des pointes, à gauche (point de sérigraphie en (30,4 ; 18,6))
BARRETTE = (2.5, 6.0, 1.2)       # couvercle rev2 : barrette 1 x 4 (corps 2,5 mm, broches 6 mm au-dessus) ; trous de 1,2 mm pour les broches
ETRIER = (2.0, 2.5, 0.6)         # étrier d'appui : épaisseur des bras, du dos ; précontrainte sur le poussoir
COMPOSANTS = {                   # emprise (x0, x1, y0, y1) et hauteur, pour le contrôle des collisions
    "J1": (1.0, 7.5, 9.6, 20.4, 3.3), "J2": (30.8, 37.2, 20.3, 23.7, 1.5), "J2 broches": (31.1, 36.9, 21.2, 22.8, 6.0), "U1": (15.5, 18.5, 19.5, 22.5, 1.2),
    "D1": (9.5, 12.5, 19.5, 22.5, 1.2), "C1": (13.3, 14.7, 24.0, 25.9, 1.3), "C2": (17.3, 18.6, 16.6, 18.4, 1.3),
    "R6": (9.5, 11.5, 13.2, 14.3, 0.6), "R7": (9.5, 11.5, 16.2, 17.3, 0.6), "R5": (9.0, 11.0, 27.4, 28.6, 0.6),
    "LED1": (13.0, 15.0, 27.4, 28.6, 0.9),
}

Z_CARTE = FOND + SOUS_CARTE                  # dessous de la carte
Z_DESSUS = Z_CARTE + EP_CARTE                # dessus de la carte = plan de joint
Z_PLAFOND = Z_DESSUS + SUR_CARTE             # dessous du couvercle
Z_HAUT = Z_PLAFOND + PLAFOND                 # dessus du couvercle
L, LA, R = CARTE
X0, Y0, X1, Y1 = -JEU, -JEU, L + JEU, LA + JEU                       # logement de la carte
EX0, EY0, EX1, EY1 = X0 - PAROI, Y0 - PAROI, X1 + PAROI, Y1 + PAROI   # extérieur


def W():
    return cq.Workplane("XY")


def pave(x0, x1, y0, y1, z0, z1):
    return W().box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def arrondi(x0, x1, y0, y1, z0, z1, r):
    return W().box(x1 - x0, y1 - y0, z1 - z0, centered=False).edges("|Z").fillet(r).translate((x0, y0, z0))


def cyl(d, z0, z1, x, y):
    return W().circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def ouverture_usb(z0, z1):
    yc, w, h = USB
    zc = Z_DESSUS + h / 2 - 0.3
    bouche = pave(EX0 - 1, X0 + 0.01, yc - FICHE_USB[0] / 2, yc + FICHE_USB[0] / 2, zc - FICHE_USB[1] / 2, zc + FICHE_USB[1] / 2)
    return bouche.intersect(pave(EX0 - 2, X0 + 1, EY0 - 1, EY1 + 1, z0, z1))


def ouverture_nappe(z0, z1):
    """fiche de la nappe J-Link + encoche de son ergot : la fiche n'entre que dans un sens"""
    xc, yc, w, h = J2; le, pe, cote = ERGOT
    o = arrondi(xc - w / 2, xc + w / 2, yc - h / 2, yc + h / 2, z0, z1, 0.3)
    ye = yc + cote * (h / 2 + pe / 2)
    return o.union(pave(xc - le / 2, xc + le / 2, ye - pe / 2 - 0.3, ye + pe / 2 + 0.3, z0, z1).intersect(
        pave(xc - le / 2, xc + le / 2, min(yc, ye - pe / 2), max(yc, ye + pe / 2), z0, z1)))


def essai_nappe():
    """plaque d'essai de 1,4 mm : la même ouverture, à poser sur J2 pour vérifier l'ajustement et le sens de la fiche ;
    la flèche gravée montre le côté des pointes, le triangle la broche 1"""
    xc, yc, w, h = J2
    p = arrondi(xc - w / 2 - 4, xc + w / 2 + 4, yc - h / 2 - 4.5, yc + h / 2 + 4.5, 0, 1.4, 1.5)
    p = p.cut(ouverture_nappe(-1, 3))
    x1b = BROCHE1_J2[0]; bord = yc - h / 2
    p = p.cut(W().workplane(offset=1.0).polyline([(x1b - 1.0, bord - 2.4), (x1b + 1.0, bord - 2.4), (x1b, bord - 0.8)]).close().extrude(1.0))
    p = p.cut(W().workplane(offset=1.0).center(xc + 3.0, yc - h / 2 - 2.6).text("pointes", 1.6, 1.0, halign="left", valign="center", kind="bold"))
    return p


def fond():
    f = arrondi(EX0, EX1, EY0, EY1, 0, Z_DESSUS, R + PAROI)
    f = f.cut(arrondi(X0, X1, Y0, Y1, FOND, Z_DESSUS + 1, R + JEU))
    for x, y in TROUS:
        f = f.union(cyl(D_COLONNE, FOND - 0.01, Z_CARTE, x, y)).cut(cyl(D_VIS_AVANT_TROU, 0.8, Z_CARTE + 1, x, y))
    xs = [p[0] for p in POINTES.values()]; ys = [p[1] for p in POINTES.values()]
    f = f.union(pave(min(xs) - 2.0, max(xs) + 2.0, min(ys) - 2.0, max(ys) + 2.0, FOND - 0.01, Z_CARTE))   # appui sous les pointes
    yb, wb = ELASTIQUE
    f = f.cut(pave(EX0 - 1, EX1 + 1, yb - wb / 2, yb + wb / 2, -1, 0.8))                   # gorge de l'elastique sous le fond
    for xa, xb in ((EX0 - 1, EX0 + 0.8), (EX1 - 0.8, EX1 + 1)):
        f = f.cut(pave(xa, xb, yb - wb / 2, yb + wb / 2, -1, Z_DESSUS + 1))              # et sur les deux bouts
    return f.cut(ouverture_usb(0, Z_DESSUS + 0.01))


def presse_tag():
    """poussoir : entre dans le puits et appuie le dos du tag sur le rebord ; tenu par un elastique (gorge sur le dessus)"""
    x0, x1, y0, y1 = TAG
    zb = Z_DESSUS + S_TAG + 0.2                                                              # dos du tag pose sur le rebord
    p = arrondi(x0 + 0.1, x1 - 0.1, y0 + 0.1, y1 - 0.1, zb, Z_HAUT + 4.0, 0.6)
    # tete : prise en main ; ne deborde pas a gauche, ou sortent la barrette et ses fiches Dupont (X <= 23,6)
    p = p.union(arrondi(x0 + 0.1, x1 + 2.0, y0 - 0.5, y1 + 0.5, Z_HAUT + 1.2, Z_HAUT + 4.0, 1.5))
    yb, wb = ELASTIQUE
    return p.cut(pave(x0 - 3, x1 + 3, yb - wb / 2, yb + wb / 2, Z_HAUT + 3.2, Z_HAUT + 5))


def etrier():
    """étrier d'appui : glissé depuis le bout droit du boîtier, il prend le fond par-dessous (sa semelle rentre dans la
    gorge) et appuie sur le poussoir par la gorge de celui-ci, avec une précontrainte de 0,6 mm ; il remplace l'élastique.
    Bout du bras du haut biseauté pour monter sur le poussoir."""
    yb, wb = ELASTIQUE; e, d, pre = ETRIER; w = wb - 0.2; y0e, y1e = yb - w / 2, yb + w / 2
    x0 = TAG[0] + 2.0
    z_bras = Z_HAUT + 4.0 - 0.8 - pre
    dos = pave(EX1 + 0.2, EX1 + 0.2 + d, y0e, y1e, -e, z_bras + e)
    bas = pave(EX0 - 1.0, EX1 + 0.2 + d, y0e, y1e, -e, 0).union(pave(EX0 - 1.0, EX1 + 0.2, y0e + 0.3, y1e - 0.3, -0.01, 0.6))
    haut = pave(x0, EX1 + 0.2 + d, y0e, y1e, z_bras, z_bras + e)
    biseau = W().polyline([(x0 - 0.01, z_bras - 0.01), (x0 + 2.0, z_bras - 0.01), (x0 - 0.01, z_bras + 1.0)]).close().extrude(w + 2)
    biseau = biseau.rotate((0, 0, 0), (1, 0, 0), 90).translate((0, y1e + 1, 0))
    return dos.union(bas).union(haut).cut(biseau)


def couvercle(variante="rev2.2"):
    """variante « rev2.2 » : nappe sur J2 ; « rev2 » (J2 en miroir) : barrette de 4 broches dans les points de mesure ; son
    corps reste sous le couvercle, ses broches traversent le dessus et les fiches Dupont se posent dessus : le puits du
    tag garde ses quatre bords"""
    c = arrondi(EX0, EX1, EY0, EY1, Z_DESSUS, Z_HAUT, R + PAROI)
    c = c.cut(arrondi(X0, X1, Y0, Y1, Z_DESSUS - 1, Z_PLAFOND, R + JEU))
    for x, y in TROUS:
        c = c.union(cyl(D_COLONNE, Z_DESSUS, Z_PLAFOND + 0.01, x, y))
        c = c.cut(cyl(D_VIS_PASSAGE, Z_DESSUS - 1, Z_HAUT + 1, x, y)).cut(cyl(D_TETE + 0.4, Z_HAUT - 0.6, Z_HAUT + 1, x, y))
    x0, x1, y0, y1 = TAG
    puits = pave(x0 - JEU_TAG, x1 + JEU_TAG, y0 - JEU_TAG, y1 + JEU_TAG, Z_DESSUS - 1, Z_HAUT + 1)
    evase = (W().rect(x1 - x0 + 2 * JEU_TAG + 2 * 0.5, y1 - y0 + 2 * JEU_TAG + 2 * 0.5)        # chanfrein d'entrée 0,5 mm
             .workplane(offset=-0.5).rect(x1 - x0 + 2 * JEU_TAG, y1 - y0 + 2 * JEU_TAG).loft()
             .translate(((x0 + x1) / 2, (y0 + y1) / 2, Z_HAUT + 0.001)))
    encoche = cyl(6.0, Z_PLAFOND - 1, Z_HAUT + 1, (x0 + x1) / 2, y0 - JEU_TAG)                  # pour prendre le tag
    c = c.cut(puits).cut(evase).cut(encoche)
    # rebord d'appui du tag, porte par une jupe qui descend du plafond autour du puits
    ex0, ex1, ey0, ey1 = x0 - JEU_TAG, x1 + JEU_TAG, y0 - JEU_TAG, y1 + JEU_TAG
    zr = Z_DESSUS + S_TAG
    jupe = pave(ex0 - 0.8, ex1 + 0.8, ey0 - 0.8, ey1 + 0.8, zr - REBORD[1], Z_PLAFOND + 0.01).cut(pave(ex0, ex1, ey0, ey1, zr - 2, Z_PLAFOND + 1))
    rebord = pave(ex0, ex1, ey0, ey1, zr - REBORD[1], zr).cut(pave(x0 + REBORD[0], x1 - REBORD[0], y0 + REBORD[0], y1 - REBORD[0], zr - 2, zr + 1))
    rebord = rebord.cut(pave(PILE_X, ex1 + 1, ey0 - 1, ey1 + 1, zr - 2, zr + 1)).cut(pave(POINTES_X, ex1 + 1, ey0 - 1, (y0 + y1) / 2, zr - 2, zr + 1))
    c = c.union(jupe.union(rebord).cut(encoche))
    c = c.cut(W().workplane(offset=Z_HAUT - 0.4).center(*PILE_DESSUS).circle(2.4).circle(1.9).extrude(1.0))
    c = c.cut(W().workplane(offset=Z_HAUT - 0.4).center(PILE_DESSUS[0], PILE_DESSUS[1]).text("+", 2.2, 1.0, halign="center", valign="center", kind="bold"))
    c = c.cut(W().workplane(offset=Z_HAUT - 0.4).center(PILE_DESSUS[0], PILE_DESSUS[1] + 3.6).text("PILE", 1.7, 1.0, halign="center", valign="center", kind="bold"))
    yb, wb = ELASTIQUE
    for xa, xb in ((EX0 - 1, EX0 + 0.8), (EX1 - 0.8, EX1 + 1)):                             # crans pour l'elastique sur les deux bouts
        c = c.cut(pave(xa, xb, yb - wb / 2, yb + wb / 2, Z_HAUT - 0.8, Z_HAUT + 1))
    if variante == "rev2":
        x22 = MESURE["DIO"][0]
        c = c.cut(pave(x22 - 1.4, x22 + 1.4, MESURE["DIO"][1] - 1.4, MESURE["3V1"][1] + 1.4, Z_DESSUS - 1, Z_DESSUS + BARRETTE[0] + 0.3))   # corps
        for x, y in MESURE.values():
            c = c.cut(cyl(BARRETTE[2], Z_DESSUS - 1, Z_HAUT + 1, x, y))
    else:
        for x, y in MESURE.values():
            c = c.cut(cyl(D_SONDE, Z_DESSUS - 1, Z_HAUT + 1, x, y))
    xc, yc, w, h = J2
    c = c.cut(ouverture_nappe(Z_DESSUS - 1, Z_HAUT + 1))
    c = c.cut(cyl(LED[2], Z_DESSUS - 1, Z_HAUT + 1, LED[0], LED[1]))
    # sens de la nappe : triangle pointé sur la broche 1 de J2 (fil rouge de la nappe), gravé au bord de l'ouverture
    x1b, y1b = BROCHE1_J2; bord = yc - h / 2
    tri = (W().workplane(offset=Z_HAUT - 0.5).polyline([(x1b - 1.0, bord - 2.2), (x1b + 1.0, bord - 2.2), (x1b, bord - 0.6)]).close().extrude(1.0))
    if variante != "rev2": c = c.cut(tri)
    if variante != "rev2": c = c.cut(W().workplane(offset=Z_HAUT - 0.4).center(x1b - 1.5, bord - 1.5).text("fil rouge = 1", 1.7, 1.0, halign="right", valign="center", kind="bold"))
    c = c.cut(ouverture_usb(Z_DESSUS - 0.01, Z_HAUT + 1))
    for nom, (x, y) in MESURE.items():                                                     # inscriptions gravées
        t = (W().workplane(offset=Z_HAUT - 0.4).center(x - 1.5, y).text(nom, 1.8, 1.0, halign="right", valign="center", kind="bold"))
        c = c.cut(t)
    return c


# ---------------------------------------------------------------- contrôles
def verifier(f, c):
    ok = True
    def volume(s): return s.val().Volume()
    carte = arrondi(0, L, 0, LA, Z_CARTE, Z_DESSUS, R)
    for nom, piece in (("fond", f), ("couvercle", c)):
        v = volume(piece.intersect(carte))
        print(f"{nom} : {volume(piece):.0f} mm3, {piece.val().isValid() and 'solide valide' or 'SOLIDE NON VALIDE'} ; empiète sur la carte de {v:.3f} mm3")
        if v > 1e-3 or not piece.val().isValid(): ok = False
    v = volume(f.intersect(c)); print(f"fond et couvercle se touchent sur {v:.3f} mm3")
    if v > 1e-3: ok = False
    for nom, (x0, x1, y0, y1, h) in COMPOSANTS.items():
        v = volume(c.intersect(pave(x0, x1, y0, y1, Z_DESSUS, Z_DESSUS + h)))
        if v > 1e-3: ok = False; print(f"  ERREUR : le couvercle touche {nom} ({v:.2f} mm3)")
    for nom, (x, y) in POINTES.items():          # pointe et tout le volume du tag au-dessus d'elle, jusqu'en haut : libres
        v = volume(c.intersect(cyl(1.4, Z_DESSUS, Z_HAUT + 1, x, y)))
        if v > 1e-3: ok = False; print(f"  ERREUR : pointe {nom} gênée")
    x0, x1, y0, y1 = TAG; zr = Z_DESSUS + S_TAG; xm, ym = (x0 + x1) / 2, (y0 + y1) / 2
    v = volume(c.intersect(pave(x0, x1, y0, y1, zr + 0.001, Z_HAUT)))
    print(f"puits du tag : {x1 - x0 + 2 * JEU_TAG:.1f} × {y1 - y0 + 2 * JEU_TAG:.1f} mm, libre au-dessus du rebord ({v:.3f} mm3 de matière) ; "
          f"rebord à {S_TAG:.1f} mm de la carte : pointes enfoncées de {ENFONCE:.1f} mm, dos du tag à {Z_HAUT - zr - 0.2:.1f} mm sous le dessus")
    if v > 1e-3: ok = False
    # tag dans le bon sens : pile (centre tag (2,9 ; 4,0), Ø 4,8, 1,4 mm + 0,4 de languettes) en X = 39,6 - x, Y = 4 + y ;
    # partout ailleurs, composants de 0,8 mm au plus sous la face
    pile = (39.6 - 2.9, 4.0 + 4.0)
    def tag(pile_xy, z):
        return (pave(x0, x1, y0, y1, z, z + 0.2).union(cyl(4.8, z - 1.8, z, *pile_xy))
                .union(pave(x0 + 0.6, x1 - 0.6, y0 + 0.6, y1 - 0.6, z - 0.8, z)))
    v = volume(c.intersect(tag(pile, zr)))
    print(f"tag dans le bon sens posé sur le rebord : touche le couvercle sur {v:.3f} mm3 (seule sa face doit porter)")
    if v > 1e-3: ok = False
    p = presse_tag()
    v1 = volume(p.intersect(c)); v2 = volume(p.intersect(tag(pile, zr)))
    print(f"poussoir en place : touche le couvercle sur {v1:.3f} mm3, le tag sur {v2:.3f} mm3 (il se pose sur son dos)")
    if v1 > 1e-3 or v2 > 1e-3: ok = False
    # le tag, posé au fond du jeu dans un sens ou l'autre, garde chaque pointe dans sa pastille de 0,9 mm
    pire = JEU_TAG * 2 ** 0.5
    print(f"tag poussé dans un coin du puits : décalé de {pire:.2f} mm au plus (pastilles du tag : rayon 0,45 mm)")
    if pire > 0.3: ok = False
    for x, y in MESURE.values():
        v = volume(c.intersect(cyl(D_SONDE - 0.2, Z_DESSUS, Z_HAUT + 1, x, y)))
        if v > 1e-3: ok = False; print("  ERREUR : point de mesure inaccessible")
    x1b, y1b = BROCHE1_J2; v = volume(c.intersect(pave(x1b - 1.0, x1b + 1.0, J2[1] - J2[3] / 2 - 2.2, J2[1] - J2[3] / 2 - 0.6, Z_HAUT - 0.5, Z_HAUT)))
    print(f"repère de la broche 1 de J2 gravé sous l'ouverture, en X = {x1b} mm ({v:.2f} mm3 retirés)")
    if v < 0.3: ok = False; print("  ERREUR : repère de la broche 1 absent")
    xc, yc, w, h = J2; le, pe, cote = ERGOT
    fiche = lambda s: pave(xc - 5.5, xc + 5.5, yc - 1.5, yc + 1.5, Z_DESSUS + 1.6, Z_HAUT + 2).union(
        pave(xc - 1.0, xc + 1.0, yc + s * 1.5 - (s < 0) * 1.0, yc + s * 1.5 + (s > 0) * 1.0, Z_DESSUS + 1.6, Z_HAUT + 2))
    v_bon, v_mauvais = volume(c.intersect(fiche(cote))), volume(c.intersect(fiche(-cote)))
    print(f"fiche de la nappe (11 × 3 mm, ergot 2 × 1 mm) : dans le bon sens {v_bon:.3f} mm3 contre le couvercle, retournée {v_mauvais:.2f} mm3")
    if v_bon > 1e-3 or v_mauvais < 1.0: ok = False; print("  ERREUR : détrompeur de la nappe")
    print(f"hauteurs : fond {Z_DESSUS:.1f} mm, couvercle {Z_HAUT - Z_DESSUS:.1f} mm, boîtier {EX1 - EX0:.1f} × {EY1 - EY0:.1f} × {Z_HAUT:.1f} mm ; "
          f"vis M2 × 10 : {Z_HAUT - 0.6 - 10:.1f} mm, fond du trou à 0,8 mm")
    if Z_HAUT - 0.6 - 10 < 0.8: ok = False; print("  ERREUR : vis trop longue")
    return ok


def vues(f, c, chemin):
    """à gauche : couvercle vu de dessus, avec la carte, les pointes et le tag ; à droite : fond vu de dessus"""
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.patches import Polygon as Poly, Rectangle, Circle
    fig, axes = plt.subplots(1, 2, figsize=(13, 5.6))
    def pts(w):
        return [(p.x, p.y) for p in w.sample(300)[0]] if hasattr(w, 'sample') else [(p.x, p.y) for p in w.positions([i / 300 for i in range(301)])]
    def coupe(ax, s, z, coul):
        for face in s.section(z).faces().vals():
            ext = pts(face.outerWire())
            ax.add_patch(Poly(ext, closed=True, facecolor=coul, edgecolor="#333", lw=0.6))
            for w in face.innerWires():
                ax.add_patch(Poly(pts(w), closed=True, facecolor="white", edgecolor="#333", lw=0.6))
    ax = axes[0]; coupe(ax, c, Z_HAUT - 0.05, "#e8e2d4")
    x0, x1, y0, y1 = TAG
    ax.add_patch(Rectangle((x0, y0), x1 - x0, y1 - y0, fill=False, ec="#1f6fb2", lw=1.4, ls="--"))
    ax.text((x0 + x1) / 2, y0 - 4.2, "tag 15,6 × 8 posé ici, face aux pointes", ha="center", va="top", fontsize=8, color="#1f6fb2")
    for n, (x, y) in POINTES.items():
        ax.add_patch(Circle((x, y), 0.45, color="#c0392b")); ax.text(x, y - 0.9 if y < 5 else y + 0.9, n, ha="center", va="center", fontsize=6.5, color="#c0392b")
    ax.text(-4.5, USB[0], "USB-C", rotation=90, ha="center", va="center", fontsize=9)
    ax.text(J2[0], J2[1], "nappe\nJ-Link", ha="center", va="center", fontsize=8)
    ax.text(LED[0], LED[1] - 2.4, "LED", ha="center", fontsize=8)
    ax.set_title("Couvercle, vu de dessus (pointes en rouge)")
    ax = axes[1]; coupe(ax, f, FOND - 0.3, "#c9d0d8"); coupe(ax, f, Z_CARTE - 0.05, "#6b7785")
    ax.set_title("Fond, vu de dessus : colonnes M2 et appui sous les pointes")
    for ax in axes:
        ax.set_xlim(EX0 - 7, EX1 + 2); ax.set_ylim(EY0 - 2, EY1 + 2); ax.set_aspect("equal"); ax.axis("off")
    fig.tight_layout(); fig.savefig(chemin, dpi=130); plt.close(fig)


if __name__ == "__main__":
    f, c, c2 = fond(), couvercle(), couvercle("rev2")
    bon = verifier(f, c)
    # couvercle rev2 : corps de la barrette sous le couvercle, broches au travers, puits entier
    x22 = MESURE["DIO"][0]
    corps = pave(x22 - 1.27, x22 + 1.27, MESURE["DIO"][1] - 1.27, MESURE["3V1"][1] + 1.27, Z_DESSUS, Z_DESSUS + BARRETTE[0])
    broches = None
    for x, y in MESURE.values():
        b_ = pave(x - 0.32, x + 0.32, y - 0.32, y + 0.32, Z_DESSUS, Z_DESSUS + BARRETTE[0] + BARRETTE[1])
        broches = b_ if broches is None else broches.union(b_)
    v = c2.intersect(corps.union(broches)).val().Volume(); v2 = c2.intersect(f).val().Volume()
    sort = Z_DESSUS + BARRETTE[0] + BARRETTE[1] - Z_HAUT
    x0, x1, y0, y1 = TAG; v3 = c2.intersect(pave(x0, x1, y0, y1, Z_DESSUS + S_TAG + 0.001, Z_HAUT)).val().Volume()
    garde = c2.intersect(pave(x0 - JEU_TAG - 0.3, x0 - JEU_TAG, y0, y1, Z_PLAFOND, Z_HAUT)).val().Volume()
    print(f"couvercle rev2 : la barrette touche le couvercle sur {v:.3f} mm3, ses broches dépassent de {sort:.1f} mm pour les fiches Dupont ; "
          f"fond et couvercle {v2:.3f} mm3 ; puits libre ({v3:.3f} mm3), bord gauche entier ({garde:.2f} mm3)")
    dupont = pave(x22 - 1.27 - 0.3, x22 + 1.27 + 0.3, MESURE["DIO"][1] - 1.27 - 0.3, MESURE["3V1"][1] + 1.27 + 0.3, Z_HAUT, Z_HAUT + 15)
    v4 = presse_tag().intersect(broches.union(dupont)).val().Volume(); v5 = etrier().intersect(broches.union(dupont)).val().Volume()
    print(f"poussoir et étrier contre les broches et les fiches Dupont (0,3 mm de marge) : {v4:.3f} / {v5:.3f} mm3")
    if v4 > 1e-3 or v5 > 1e-3: bon = False
    if v > 1e-3 or v2 > 1e-3 or v3 > 1e-3 or sort < 3.0 or garde < 0.6 * 0.3 * (y1 - y0) * (Z_HAUT - Z_PLAFOND): bon = False
    # étrier : ne touche ni le fond ni les couvercles ; appuie sur le poussoir de la précontrainte voulue
    et, pt = etrier(), presse_tag()
    v_f, v_c, v_c2, v_p = (et.intersect(s).val().Volume() for s in (f, c, c2, pt))
    print(f"étrier : touche le fond sur {v_f:.3f} mm3, les couvercles sur {v_c:.3f} / {v_c2:.3f} mm3 ; entre de {ETRIER[2]} mm dans la gorge du poussoir ({v_p:.1f} mm3)")
    if v_f > 1e-3 or v_c > 1e-3 or v_c2 > 1e-3 or v_p < 5.0: bon = False
    if v > 1e-3 or v2 > 1e-3: bon = False
    print("Boîtier de la platine de programmation :", "conforme" if bon else "NON CONFORME")
    if "--verifier" not in sys.argv and bon:
        retourne = c.rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, Z_HAUT))      # couvercle imprimé à l'envers, dessus sur le plateau
        poussoir = presse_tag().rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, Z_HAUT + 4.0))   # tête sur le plateau
        retourne2 = c2.rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, Z_HAUT))
        et = etrier().rotate((0, 0, 0), (1, 0, 0), 90)                                         # imprimé couché sur son flanc
        for nom, s in (("fond", f), ("couvercle", retourne), ("couvercle_rev2", retourne2), ("presse_tag", poussoir), ("essai_nappe", essai_nappe()), ("etrier", et)):
            cq.exporters.export(s, os.path.join(ICI, f"{nom}.stl"), tolerance=0.02, angularTolerance=0.1)
            cq.exporters.export(s, os.path.join(ICI, f"{nom}.step"))
        vues(f, c, os.path.join(ICI, "boitier.png")); vues(f, c2, os.path.join(ICI, "boitier_rev2.png"))
        print("STL, STEP et vues écrits")
    sys.exit(0 if bon else 1)
