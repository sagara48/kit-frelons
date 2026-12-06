"""Plans et images de la balise, de sa lunette et de la porte de vitesse, écrits dans ../plans :
`python3 plans_balise.py [ensemble profil tete pieces cablage suivi lunette pivot coupe porte]`."""
import json
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import FancyBboxPatch

import balise
import pieces_balise as P
import pieces_lunette as L
import rendu
from cotes import *
from outils import boite

SORTIE = os.path.join(balise.RACINE, "plans")
ENCRE, BLEU, ROUGE = "#1f2a36", "#0b5cad", "#b6191d"
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 15})


def feuille(img, cadre, titre=None, marge_haut=0.0):
    h, w = img.shape[:2]
    fig = plt.figure(figsize=(w / 100, h / 100 * (1 + marge_haut)), dpi=100)
    ax = fig.add_axes([0, 0, 1, 1 / (1 + marge_haut)])
    ax.imshow(img, extent=cadre, interpolation="lanczos")
    ax.set_xlim(cadre[0], cadre[1])
    ax.set_ylim(cadre[2], cadre[3])
    ax.axis("off")
    if titre:
        fig.text(0.5, 1 - (0.45 if marge_haut < 0.08 else 0.36) * marge_haut / (1 + marge_haut), titre, ha="center", va="center", fontsize=21, weight="bold", color=ENCRE)
    return fig, ax


def cote(ax, a, b, decal, texte=None, couleur=BLEU, taille=15):
    a, b = np.array(a, float), np.array(b, float)
    d = b - a
    n = np.array([-d[1], d[0]]) / np.hypot(*d)
    a2, b2 = a + n * decal, b + n * decal
    for p, q in ((a, a2), (b, b2)):
        ax.plot(*zip(p, q + n * np.sign(decal) * 6), color=couleur, lw=0.9)
    ax.annotate("", a2, b2, arrowprops=dict(arrowstyle="<|-|>", color=couleur, lw=1.3, shrinkA=0, shrinkB=0))
    m = (a2 + b2) / 2
    angle = np.degrees(np.arctan2(d[1], d[0]))
    angle = angle - 180 if angle > 90 or angle < -90 else angle
    ax.text(*m, texte if texte else f"{np.hypot(*d):.0f}", color=couleur, fontsize=taille, ha="center", va="center", rotation=angle,
            bbox=dict(boxstyle="round,pad=0.12", fc="white", ec="none", alpha=0.92))


def niveau(ax, z, x0, x1, texte, couleur=ENCRE, taille=14):
    ax.plot([x0, x1], [z, z], color=couleur, lw=0.9, ls=(0, (6, 4)))
    ax.text(x1, z, f" {z:.0f}  {texte} ", color=couleur, fontsize=taille, va="center", ha="left",
            bbox=dict(boxstyle="round,pad=0.1", fc="white", ec="none", alpha=0.9))


def etiquette(ax, point, texte, vers, couleur=ENCRE, taille=14, ha="center"):
    ax.annotate(texte, point, vers, color=couleur, fontsize=taille, ha=ha, va="center",
                arrowprops=dict(arrowstyle="-", color=couleur, lw=1.0, shrinkA=2, shrinkB=1),
                bbox=dict(boxstyle="round,pad=0.18", fc="white", ec=couleur, lw=0.8, alpha=0.95))


def enregistre(fig, nom):
    os.makedirs(SORTIE, exist_ok=True)
    chemin = os.path.join(SORTIE, nom)
    fig.savefig(chemin, dpi=100)
    plt.close(fig)
    print("écrit", chemin)


def projette(vue, point):
    c, d, h = rendu.repere(vue)
    p = np.array(point, float)
    return float(p @ d), float(p @ h)


def elargit(img, cadre, gauche, droite, px):
    cadre2 = (cadre[0] - gauche, cadre[1] + droite, cadre[2], cadre[3])
    large = np.full((img.shape[0], int(round((cadre2[1] - cadre2[0]) * px)), 3), 255, np.uint8)
    x0 = int(round(gauche * px))
    large[:, x0:x0 + img.shape[1]] = img
    return large, cadre2


def range_etiquettes(ax, vue, reperes, gauche, droite, bas, haut, ligne, taille=14):
    """Étiquettes rangées à gauche (« g ») et à droite (« d ») de l'image, à la hauteur de leur point, sans se chevaucher.
    reperes : (point 3D, texte, côté) ; ligne : hauteur d'une ligne de texte, dans l'unité de l'image."""
    for cote_, x, ha in (("g", gauche, "left"), ("d", droite, "right")):
        lot = sorted(((projette(vue, p3), t) for p3, t, c in reperes if c == cote_), key=lambda q: -q[0][1])
        if not lot:
            continue
        h = [ligne * (t.count("\n") + 1) + ligne * 0.9 for _, t in lot]
        v = [p[1] for p, _ in lot]
        for _ in range(400):
            for i in range(len(v) - 1):
                manque = (h[i] + h[i + 1]) / 2 - (v[i] - v[i + 1])
                if manque > 0:
                    v[i], v[i + 1] = v[i] + manque / 2, v[i + 1] - manque / 2
            v[0] = min(v[0], haut - h[0] / 2)
            v[-1] = max(v[-1], bas + h[-1] / 2)
        for (p, t), vi in zip(lot, v):
            etiquette(ax, p, t, (x, vi), ha=ha, taille=taille)


def cadre_boite(vue, x, y, z, marge=6.0):
    """Cadre de l'image qui contient un pavé donné (pour ne rendre qu'une partie de la balise)."""
    c, d, h = rendu.repere(vue)
    pts = np.array([[a, b, e] for a in x for b in y for e in z], float)
    u, v = pts @ d, pts @ h
    return (u.min() - marge, u.max() + marge, v.min() - marge, v.max() + marge)


class Faux:
    def __init__(self, solide, couleur, nom=""):
        self.solide, self.couleur, self.nom = solide, couleur, nom


FIXE, TOURNE, TOURNE_2, CAPOT = (132, 168, 208), (232, 176, 92), (242, 208, 146), (247, 232, 196)
TEINTES = {"manchon_pivot": FIXE, "chapeau_pivot": FIXE, "couronne_lunette": TOURNE, "berceau_lunette": TOURNE_2, "porte_pi": TOURNE_2,
           "capot_lunette": CAPOT, "larmier": CAPOT}
LEGENDE = "En bleu, ce qui est fixé au longeron ; en ocre, ce qui tourne avec la caméra."


def tranche(el, z0, z1, sauf=(), teintes=None):
    """Les éléments compris entre deux hauteurs, les plus longs coupés à ces hauteurs. teintes : couleurs imposées, par nom."""
    zone = boite(-400, 400, -400, 400, z0, z1)
    garde = []
    for e in el:
        if e.bb.zmax < z0 or e.bb.zmin > z1 or e.nom in sauf:
            continue
        couleur = (teintes or {}).get(e.nom, e.couleur)
        garde.append(Faux(e.solide if (e.bb.zmin >= z0 and e.bb.zmax <= z1) else e.solide.intersect(zone), couleur, e.nom))
    return garde


def sous_titre(fig, texte, marge_haut):
    fig.text(0.5, 1 - 0.80 * marge_haut / (1 + marge_haut), texte, ha="center", va="center", fontsize=14, color=ENCRE)


def vue_ensemble(el):
    vue, px = (-58, 14), 1.5
    img, cadre = rendu.rend(rendu.maillage(el), vue, px_par_mm=px, marge=26)
    img, cadre2 = elargit(img, cadre, 330, 330, px)
    fig, ax = feuille(img, cadre2, "Balise d'appât et sa lunette — vue d'ensemble", 0.04)
    zo = Z_OEIL_PONT
    reperes = [
        ((0, -20, zo + 22), "œil : caméra de 200°\nsous un dôme", "g"),
        ((0, -33, zo - 50), "Raspberry Pi Zero 2 W\n(dans le corps de l'œil)", "d"),
        ((70, -15, LUN_ZC + 10), "lunette : caméra HQ et objectif\nde 8 mm, sous un capot qui tourne", "g"),
        ((L.MOT_X, -21, Z_PIV - 10), "moteur du pivot\n(seconde étape)", "d"),
        ((40, 0, PAN_Z_HAUT + 26), "mors du panneau", "d"),
        ((120, -70, PAN_Z_BAS + 70), "panneau solaire de 6 W :\nil sert aussi de toit", "g"),
        ((170, -48, Z_BOIT_BAS + 20), "boîtier : carte ESP32-S3 et 4G,\naccus, convertisseur", "d"),
        ((X_POT, 0, Z_BOIT_BAS), "caméra d'appât,\nvers le bas", "g"),
        ((60, -20, Z_BOIT_BAS - 30), "console de la tête", "d"),
        ((0, -10, 1330), "longeron : tube carré\nd'aluminium de 20", "g"),
        ((X_POT + 50, -40, Z_APPAT), "plateau de pose blanc", "d"),
        ((X_POT, 0, Z_APPAT + 10), "mèche", "g"),
        ((X_POT + 20, -42, Z_POT_BAS + 60), "pot à miel de 500 g\n(sirop d'appât)", "d"),
        ((X_POT - 40, -30, Z_BRAS_POT + 12), "coupelle", "g"),
        ((80, -20, Z_BRAS_POT - 30), "console du pot", "d"),
        ((X_POTEAU, -30, 1000), "piquet de clôture\n(non fourni), deux colliers", "g"),
    ]
    range_etiquettes(ax, vue, reperes, cadre2[0] + 12, cadre2[1] - 12, cadre2[2] + 10, cadre2[3] - 10, 14.5)
    enregistre(fig, "vue_ensemble.png")


def plan_profil(el):
    px = 1.5
    img, cadre = rendu.rend(rendu.maillage(el), "profil", px_par_mm=px, marge=30)
    img, cadre2 = elargit(img, cadre, 150, 420, px)
    fig, ax = feuille(img, cadre2, "Balise d'appât et sa lunette — profil (le sud est à droite), cotes en mm depuis le sol", 0.04)
    xd = cadre[1] + 20
    for z, t in ((Z_OEIL_PONT + SAILLIE_OBJECTIF, "objectif de l'œil"), (Z_LONG_HAUT, "haut du longeron"), (LUN_ZC, "caméra de la lunette"),
                 (Z_PIV, "dessous du pivot"), (PAN_Z_HAUT, "arête haute du panneau"),
                 (Z_BOIT_BAS, "objectif de la caméra d'appât"), (Z_APPAT, "plateau de pose"), (Z_POT_BAS, "fond du pot"), (Z_LONG_BAS, "bas du longeron")):
        niveau(ax, z, -30, xd, t)
    cote(ax, (X_POT + 96, Z_APPAT), (X_POT + 96, Z_BOIT_BAS), -22, f"{H_CAMERA:.0f}")
    cote(ax, (0, Z_LONG_BAS - 22), (X_POT, Z_LONG_BAS - 22), -16, f"{X_POT:.0f}")
    cote(ax, (-LONG_C / 2 - 86, Z_LONG_BAS), (-LONG_C / 2 - 86, Z_LONG_HAUT), 22, f"longeron {L_LONG:.0f}")
    cote(ax, (PAN_X_BAS + 6, PAN_Z_BAS + 8), (PAN_X_HAUT + 6, PAN_Z_HAUT + 28), 40, f"panneau {PAN_L:.0f} à {PAN_PENTE:.0f}°")
    enregistre(fig, "plan_profil.png")


def vue_tete(el):
    """La tête ouverte : sans couvercle ni panneau, vue de dessus de trois quarts."""
    garde = [e for e in el if e.nom in ("boitier", "carte", "accus", "convertisseur", "pilote_moteur", "camera_appat", "console_tete", "appui_panneau")]
    garde += tranche([e for e in el if e.nom == "longeron"], Z_BOIT_BAS - 80, Z_BOIT_HAUT + 60)
    vue, px = (-62, 52), 3.0
    mail = rendu.maillage(garde)
    c, d, h = rendu.repere(vue)
    pts = np.array([[BOIT_X0 - 40, -BOIT_Y - 10, Z_BOIT_BAS - 62], [BOIT_X1 + 6, BOIT_Y + 10, Z_BOIT_HAUT + 6], [BOIT_X0 - 40, BOIT_Y + 10, Z_BOIT_HAUT + 6],
                    [BOIT_X1 + 6, -BOIT_Y - 10, Z_BOIT_BAS - 62], [BOIT_X1 + 6, -BOIT_Y - 10, Z_BOIT_HAUT + 6], [BOIT_X0 - 40, BOIT_Y + 10, Z_BOIT_BAS - 62]])
    u, v = pts @ d, pts @ h
    cadre = (u.min() - 12, u.max() + 12, v.min() - 6, v.max() + 14)
    img, cadre = rendu.rend(mail, vue, cadre=cadre, px_par_mm=px)
    img, cadre2 = elargit(img, cadre, 105, 105, px)
    fig, ax = feuille(img, cadre2, "La tête ouverte (couvercle et panneau ôtés)", 0.06)
    g, dr = cadre2[0] + 4, cadre2[1] - 4
    zf = Z_BOIT_BAS + BOIT_E
    v0, v1 = cadre[2], cadre[3]
    lig = lambda k: v0 + (v1 - v0) * k
    reperes = [
        ((CARTE_X0 + 70, CARTE_Y0 + 15, zf + 27), "carte ESP32-S3 + SIM7670G\n(son accu au dos)", (g, lig(0.14)), "left"),
        ((ACCUS_X0 + 40, ACCUS_Y0 + 20, zf + 21), "deux accus 18650\nen parallèle", (dr, lig(0.86)), "right"),
        ((CONV_X0 + 20, CONV_Y0 + 7, zf + 7), "convertisseur 5 V de l'œil\net de la lunette (coupure vraie)", (dr, lig(0.60)), "right"),
        ((X_POT, 0, zf + 6), "caméra d'appât\n(objectif dans le fond)", (dr, lig(0.34)), "right"),
        ((VIS_BOIT_X[1], VIS_BOIT_Y, zf), "deux vis M4 vers la console,\nentre la carte et les accus", (g, lig(0.32)), "left"),
        ((BOIT_X0 + 1, 0, P.Z_SORTIE), "câble de l'œil et de la lunette,\npar l'intérieur du tube", (g, lig(0.70)), "left"),
        ((BOIT_X0 + 1, 30, P.Z_SORTIE), "câble du panneau", (g, lig(0.90)), "left"),
        ((balise.PILOTE_X0 + 10, balise.PILOTE_Y0 + 7, zf + 13), "pilote du moteur de la lunette\n(seconde étape)", (dr, lig(0.12)), "right"),
        ((BOIT_X0 + 1, -30, P.Z_SORTIE), "câble du moteur", (g, lig(0.50)), "left"),
    ]
    for p3, texte, vers, ha in reperes:
        etiquette(ax, projette(vue, p3), texte, vers, ha=ha, taille=13)
    enregistre(fig, "vue_tete.png")


def planche_pieces(fonctions, titre, fichier, cols=4, solides=None):
    px = 2.0
    rangs = (len(fonctions) + cols - 1) // cols
    case_l, case_h = 250, 215
    fig = plt.figure(figsize=(cols * case_l * px / 100, (rangs * case_h * px + 70) / 100), dpi=100)
    fig.text(0.5, 1 - 35 / (rangs * case_h * px + 70), titre, ha="center", va="center", fontsize=21, weight="bold", color=ENCRE)
    for i, f in enumerate(fonctions):
        nom = f.__name__
        brut = f()
        s = balise.pose(nom, brut)
        coul = balise.BLANC if nom in ("plateau_pose", "couvercle") else balise.IMPRIME
        img, cadre = rendu.rend(rendu.maillage([Faux(s, coul)]), (-55, 32), px_par_mm=px, marge=8)
        r, c = divmod(i, cols)
        h_tot = rangs * case_h * px + 70
        ax = fig.add_axes([c / cols, 1 - (70 + (r + 1) * case_h * px) / h_tot, 1 / cols, case_h * px / h_tot])
        ih, iw = img.shape[:2]
        ech = min(1.0, (case_l * px - 20) / iw, (case_h * px - 70) / ih)
        ax.imshow(img, extent=(-iw * ech / 2, iw * ech / 2, -ih * ech / 2 + 22, ih * ech / 2 + 22), interpolation="lanczos")
        ax.set_xlim(-case_l * px / 2, case_l * px / 2)
        ax.set_ylim(-case_h * px / 2, case_h * px / 2)
        ax.axis("off")
        bb = s.val().BoundingBox()
        ax.text(0, -case_h * px / 2 + 30, f"{nom}\n{bb.xlen:.0f} × {bb.ylen:.0f} × {bb.zlen:.0f} mm, ≈ {balise.masse_imprimee(nom, brut):.0f} g", ha="center", va="center", fontsize=14, color=ENCRE)
    enregistre(fig, fichier)


def pieces_imprimees():
    planche_pieces(P.IMPRIMEES, "Pièces à imprimer de la balise, posées comme sur le plateau (ASA)", "pieces_imprimees.png")
    planche_pieces(L.IMPRIMEES_LUNETTE + L.IMPRIMEES_PORTE, "Pièces à imprimer de la lunette (sept) et de la porte de vitesse (trois)", "pieces_lunette.png")


def cablage():
    fig = plt.figure(figsize=(19, 9.8), dpi=100)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, 190)
    ax.set_ylim(0, 98)
    ax.axis("off")
    ax.text(95, 94, "Câblage de la balise, de la lunette et de son pivot", ha="center", va="center", fontsize=21, weight="bold", color=ENCRE)

    def bloc(x, y, l, h, titre, lignes=(), fc="#eef2f6"):
        ax.add_patch(FancyBboxPatch((x, y), l, h, boxstyle="round,pad=0.3,rounding_size=1.2", fc=fc, ec=ENCRE, lw=1.3))
        ax.text(x + l / 2, y + h - 3.0, titre, ha="center", va="center", fontsize=14, weight="bold", color=ENCRE)
        for i, t in enumerate(lignes):
            ax.text(x + l / 2, y + h - 7.2 - 3.6 * i, t, ha="center", va="center", fontsize=11.5, color=ENCRE)

    def fil(pts, couleur, texte=None, dy=1.5, lw=2.4, seg=0):
        xs, ys = zip(*pts)
        ax.plot(xs, ys, color=couleur, lw=lw, solid_capstyle="round", solid_joinstyle="round")
        if texte:
            mx, my = (pts[seg][0] + pts[seg + 1][0]) / 2, (pts[seg][1] + pts[seg + 1][1]) / 2
            ax.text(mx, my + dy, texte, ha="center", va="center", fontsize=11, color=couleur)

    R_F, N_F, V_F, O_F, P_F, B_F = "#c0261c", "#22262b", "#1d7d46", "#c46a00", "#6a3fa0", "#0b5cad"
    bloc(3, 66, 30, 19, "Panneau solaire", ("5,5 V, 6 W", "câble raccourci à 30 cm"), "#e6eefc")
    bloc(3, 33, 30, 24, "Accus", ("2 × 18650 en parallèle", "+ 1 dans le support de la carte", "≈ 10 Ah, 37 Wh", "fusible de 3 A sur le fil +"), "#f6efe1")
    bloc(47, 31, 56, 54, "Carte ESP32-S3 + SIM7670G", (
        "entrée solaire (bornier) : chargeur réglé pour 5 à 6 V", "accu : support de la carte et broches VBAT", "jauge de charge, interrupteur",
        "connecteur de caméra à 24 points", "4G (nano-SIM), Bluetooth, Wi-Fi, carte SD", "",
        "une sortie pour allumer l'œil et la lunette", "liaison série avec l'œil (TX, RX)", "trois sorties pour le moteur du pivot",
        "broches libres : à relever sur le schéma de la carte"), "#e7f4ec")
    bloc(55, 8, 36, 14, "Caméra d'appât", ("OV2640 ou OV5640, nappe d'origine", "objectif dans le fond du boîtier"))
    bloc(117, 62, 30, 23, "Convertisseur 5 V", ("Pololu U3V70F5", "coupure vraie par EN", "rappel à la masse :", "éteint par défaut"), "#fdeeee")
    bloc(117, 20, 30, 32, "Œil", ("Raspberry Pi Zero 2 W", "RXD = GPIO 15", "TXD = GPIO 14", "caméra IMX219 de 200°", "nappe de 73 mm", "carte SD de 32 Go"), "#efeafa")
    bloc(157, 51, 30, 34, "Lunette, sur le pivot", ("Raspberry Pi Zero 2 W", "caméra HQ, objectif de 8 mm", "nappe de 150 mm", "carte SD de 32 Go", "elle reçoit l'heure et le cap", "de l'œil par Wi-Fi"), "#efeafa")
    bloc(157, 6, 30, 36, "Pivot motorisé", ("(seconde étape)", "pilote Pololu DRV8834,", "réglé à 0,5 A par phase", "condensateur de 100 µF", "moteur NEMA 17 plat,", "quatre fils le long du tube"), "#e6eefc")
    fil([(33, 79), (47, 79)], R_F, "+ panneau")
    fil([(33, 72), (47, 72)], N_F, "− panneau")
    fil([(33, 49), (47, 49)], R_F, "+ accus")
    fil([(33, 41), (47, 41)], N_F, "masse")
    fil([(103, 80), (117, 80)], R_F, "+ accus")
    fil([(103, 73), (117, 73)], N_F, "masse")
    fil([(103, 66), (117, 66)], O_F, "marche (EN)")
    fil([(132, 62), (132, 52)], R_F)
    ax.text(134, 57, "5 V", ha="left", va="center", fontsize=11, color=R_F)
    fil([(103, 46), (117, 46)], V_F, "TX → RXD")
    fil([(103, 39), (117, 39)], P_F, "RX ← TXD")
    fil([(103, 33), (110, 33), (110, 26), (117, 26)], N_F, "masse", seg=2, dy=-1.6)
    fil([(147, 79), (157, 79)], R_F)
    fil([(147, 72), (157, 72)], N_F)
    ax.text(154.6, 46.5, "5 V", ha="left", va="center", fontsize=11, color=R_F)
    ax.text(149.6, 46.5, "masse", ha="right", va="center", fontsize=11, color=N_F)
    fil([(153.5, 79), (153.5, 34), (157, 34)], R_F)                      # le même 5 V descend au pilote
    fil([(150.5, 72), (150.5, 27), (157, 27)], N_F)
    for x, y, c in ((153.5, 79, R_F), (150.5, 72, N_F)):
        ax.plot(x, y, marker="o", ms=6, color=c)
    fil([(99, 31), (99, 14), (157, 14)], B_F, "STEP, DIR, SLEEP : trois fils", seg=1)
    fil([(73, 31), (73, 22)], "#555c66", lw=3.4)
    ax.text(75, 26.5, "nappe", ha="left", va="center", fontsize=11, color="#555c66")
    ax.text(95, 2.6, "Dans le longeron : quatre fils vers l'œil (5 V, masse, TX, RX) ; le 5 V et la masse sont repiqués pour la lunette "
            "et sortent du tube sous son capot.", ha="center", va="center", fontsize=12, color=ENCRE)
    enregistre(fig, "cablage.png")


def vue_lunette(el):
    """La lunette, capot ôté, vue du sud-est ; en médaillon, le capot en place."""
    vue, px = (-35, 28), 4.0
    hors = ("piquet", "panneau", "couvercle", "boitier", "console_tete")
    garde = tranche(el, 1648, 1832, sauf=hors + ("capot_lunette", "larmier"), teintes=TEINTES)
    img, cadre = rendu.rend(rendu.maillage(garde), vue, px_par_mm=px, marge=7)
    img, cadre2 = elargit(img, cadre, 84, 84, px)
    fig, ax = feuille(img, cadre2, "La lunette, capot ôté — vue du sud-est", 0.11)
    sous_titre(fig, LEGENDE, 0.11)
    reperes = [
        ((0, -24, 1822), "corps de l'œil", "g"),
        ((8, -27, 1801), "chapeau fixe : il abrite\nle trou du capot", "g"),
        ((L.PI_X + 1, -20, PI_LUN_Z + 6), "Raspberry Pi Zero 2 W\nde la lunette", "g"),
        ((-10, -21, Z_PLAT_HAUT - 1), "roulement 35 × 47 × 7\n(le second est dessous)", "g"),
        ((12, -24.5, L.Z_POULIE + 11.5), "couronne de 88 dents\net sa courroie", "g"),
        ((L.MOT_X - 5, -21, Z_PIV - 10), "moteur pas à pas plat,\nabrité sous sa platine", "g"),
        ((45, 24.5, Z_TOIT - 4), "berceau : ses deux joues\nportent le capot", "d"),
        ((76, 0, LUN_ZC + 12), "caméra HQ et objectif\nde 8 mm, levés de 18°", "d"),
        ((54, 14, Z_PLAT_HAUT - 2), "bras de la couronne", "d"),
        ((30, 8, Z_PIV + 3.5), "manchon : platine\net portée des roulements", "d"),
        ((45, 0, 1677), "mors du panneau", "d"),
    ]
    haut = cadre2[2] + (cadre2[3] - cadre2[2]) * 0.50
    range_etiquettes(ax, vue, [r for r in reperes if r[2] == "g"], cadre2[0] + 3, cadre2[1] - 3, cadre2[2] + 4, cadre2[3] - 4, 5.6)
    range_etiquettes(ax, vue, [r for r in reperes if r[2] == "d"], cadre2[0] + 3, cadre2[1] - 3, cadre2[2] + 4, haut, 5.6)
    # médaillon : la même vue, capot en place
    ferme = tranche(el, 1690, 1832, sauf=hors + ("appui_panneau", "mors_panneau"), teintes=TEINTES)
    img2, _ = rendu.rend(rendu.maillage(ferme), vue, px_par_mm=1.8, marge=5)
    h2, w2 = img2.shape[:2]
    fw, fh = fig.get_size_inches() * fig.dpi
    haut_image = fh / 1.11
    bx = fig.add_axes([1 - (w2 + 16) / fw, (haut_image - h2 - 6) / fh, w2 / fw, h2 / fh])
    bx.imshow(img2, interpolation="lanczos")
    bx.axis("off")
    fig.text(1 - (w2 / 2 + 16) / fw, (haut_image - h2 - 22) / fh, "capot en place", ha="center", va="center", fontsize=13, color=ENCRE)
    enregistre(fig, "vue_lunette.png")


def vue_pivot(el):
    """Le pivot et son moteur, capot ôté, vus du nord-ouest."""
    vue, px = (150, 25), 4.0
    garde = tranche(el, 1648, 1832, sauf=("piquet", "panneau", "couvercle", "boitier", "console_tete", "capot_lunette", "larmier"), teintes=TEINTES)
    img, cadre = rendu.rend(rendu.maillage(garde), vue, px_par_mm=px, marge=7)
    img, cadre2 = elargit(img, cadre, 86, 86, px)
    fig, ax = feuille(img, cadre2, "Le pivot et son moteur, capot ôté — vue du nord-ouest", 0.11)
    sous_titre(fig, LEGENDE, 0.11)
    reperes = [
        ((0, 28, Z_CHAPEAU + CHAPEAU_H / 2), "vis de serrage du chapeau", "g"),
        ((40, 28.5, Z_TOIT - 12), "berceau et caméra", "g"),
        ((-10, 0, Z_TROU_LUN), "trou de Ø 6 : les deux fils\nde la lunette sortent du tube", "g"),
        ((-40.7, 26, PI_LUN_Z), "porte-carte\n(Raspberry Pi derrière)", "g"),
        ((0, 30, L.Z_MOLETTE), "vis de blocage\n(version à la main)", "g"),
        ((-18, 22, L.Z_POULIE + 11.5), "courroie GT2 fermée\nde 200 mm", "g"),
        ((-43.2, 0, Z_TOIT), "colonne : troisième\nvis du capot", "d"),
        ((L.MOT_X, 0, L.Z_POULIE + 16), "poulie de 20 dents,\nmoyeu en bas", "d"),
        ((-L.R_BUTEE, 0, L.Z_BUTEE_HAUT), "plot de butée : la dent du capot\ns'y arrête (course de ±174°)", "d"),
        ((L.MOT_X - 15.5, -15.5, Z_PIV + 4), "lumières : on recule le moteur\npour tendre la courroie", "d"),
        ((L.MOT_X - 12, -21, Z_PIV - 10), "moteur NEMA 17 plat (20 mm)", "d"),
    ]
    range_etiquettes(ax, vue, reperes, cadre2[0] + 3, cadre2[1] - 3, cadre2[2] + 4, cadre2[3] - 4, 5.6)
    enregistre(fig, "vue_pivot.png")


def plan_lunette(el):
    """La lunette en coupe par le plan qui contient l'axe du longeron et celui de l'objectif."""
    px = 6.0
    demi = boite(-400, 400, 0, 400, 1000, 2200)
    coupe = []
    for e in tranche(el, 1640, 1840, sauf=("piquet", "panneau", "couvercle", "boitier", "console_tete"), teintes=TEINTES):
        m = e.solide.intersect(demi)
        if m.val().Volume() > 1:
            coupe.append(Faux(m, e.couleur, e.nom))
    img, cadre = rendu.rend(rendu.maillage(coupe), "profil", cadre=(-78, 104, 1664, 1826), px_par_mm=px)
    img, cadre2 = elargit(img, cadre, 66, 70, px)
    fig, ax = feuille(img, cadre2, "La lunette en coupe par l'axe (le sud est à droite), hauteurs en mm depuis le sol", 0.11)
    sous_titre(fig, LEGENDE, 0.11)
    for z, t in ((Z_OEIL_BAS, "dessous du corps de l'œil"), (Z_TOIT + TOIT_E, "toit du capot"), (LUN_ZC, "centre de la caméra"),
                 (Z_PLAT_HAUT, "dessus des bras"), (L.Z_POULIE + 11.5, "courroie"), (Z_PIV, "dessous du manchon")):
        niveau(ax, z, 99, 106, t, taille=13)
    reperes = [
        ((-CAPOT_R + 1, 0, Z_TOIT - 22), "capot : il tourne\navec la caméra", "g"),
        ((-43.2, 0, Z_TOIT - 12), "colonne du capot", "g"),
        ((L.PI_X + 0.7, 0, PI_LUN_Z), "Raspberry Pi Zero 2 W", "g"),
        ((-14, 0, Z_PIV_HAUT - 5), "manchon fixe : deux vis\nle serrent sur le tube", "g"),
        ((-18.6, 0, Z_JONC + 0.8), "circlips de 35", "g"),
        ((-33, 0, Z_PLAT_HAUT - 2.5), "couronne et ses deux bras", "g"),
        ((-20.5, 0, Z_ROUL_BAS + 3.5), "deux roulements 35 × 47 × 7", "g"),
        ((L.MOT_X, 0, L.Z_POULIE + 4), "poulie de 20 dents", "g"),
        ((-L.R_BUTEE, 0, L.Z_BUTEE_HAUT - 4), "plot de butée du capot", "g"),
        ((L.MOT_X, 0, Z_PIV - 10), "moteur pas à pas plat", "g"),
    ]
    range_etiquettes(ax, "profil", reperes, cadre2[0] + 2, cadre2[1] - 2, cadre2[2] + 3, cadre2[3] - 3, 3.9)
    for point, texte, z in (((26, Z_CHAPEAU + 5), "chapeau fixe", 1818.5),
                            ((18, Z_TOIT + TOIT_E + 3), "rebord collé sur le toit", 1798.7),
                            ((66, LUN_ZC + 9), "caméra HQ et objectif\nde 8 mm, levés de 18°", 1773),
                            ((49, Z_PLAT_HAUT + 12), "berceau : semelle,\ndosseret, deux joues", 1743.5),
                            ((CAPOT_R - 1, L.Z_DENT_BAS + 2), "dent de butée du capot", 1718.5),
                            ((50, 1673), "mors du panneau", 1675)):
        etiquette(ax, point, texte, (108, z), ha="left")
    enregistre(fig, "plan_lunette.png")


def vue_porte():
    """La porte de vitesse, de profil ; le bas est écorché pour montrer le fer rond, la douille et le bouchon."""
    px = 1.3
    el = balise.assemble_porte()
    z_coupe = 462.0
    demi, haut = boite(-400, 400, 0, 400, -500, z_coupe), boite(-400, 400, -400, 400, z_coupe, 2000)
    montre = [Faux(boite(-170, 170, 0, 170, -90, 0), (176, 160, 128), "sol")]
    for e in el:
        m = e.solide.intersect(boite(-400, 400, -400, 400, -90, 2000)) if e.nom == "fer_rond" else e.solide
        for zone in (demi, haut):
            try:
                q = m.intersect(zone)
                if q.val().Volume() > 1:
                    montre.append(Faux(q, e.couleur, e.nom))
            except Exception:
                pass
    zo = Z_OEIL_PONT + SAILLIE_OBJECTIF + L.PORTE_DZ
    img, cadre = rendu.rend(rendu.maillage(montre), "profil", cadre=(-175, 175, -95, zo + 40), px_par_mm=px)
    img, cadre2 = elargit(img, cadre, 215, 300, px)
    fig, ax = feuille(img, cadre2, "Porte de vitesse — profil, hauteurs en mm depuis le sol", 0.035)
    for z, t in ((zo, "objectif de l'œil"), (L.PORTE_Z1, "haut du tube"), (L.Z_TROU_PORTE, "trou de Ø 9 : entrée du câble"), (Z_BATT, "dessous de la batterie"),
                 (L.Z_GOUPILLE, "vis M4 du bouchon"), (PORTE_Z0, "bas du tube"), (0, "sol")):
        niveau(ax, z, 60, 182, t)
    reperes = [
        ((0, 0, zo - 60), "œil : les trois pièces et\nl'électronique de l'œil de la balise", "g"),
        ((-10, 0, 880), "tube carré d'aluminium\nde 20, long d'un mètre", "g"),
        ((P.EXT + 10, 0, Z_BATT + 90), "batterie USB debout\ndans son berceau, sanglée", "g"),
        ((-P.EXT, 0, Z_BATT + 20), "berceau : un fourreau\nserré par deux vis", "g"),
        ((-5, 0, L.Z_BOUCHON + 42), "bouchon goupillé : il repose\nsur le bout du fer", "g"),
        ((-7.5, 0, PORTE_Z0 + 20), "douille : elle centre\nle bas du tube", "g"),
        ((-6, 0, 230), "fer à béton de 12, long de 800,\nenfoncé de 400", "g"),
    ]
    range_etiquettes(ax, "profil", reperes, cadre2[0] + 8, cadre2[1] - 8, cadre2[2] + 10, cadre2[3] - 10, 17.5)
    enregistre(fig, "vue_porte.png")


def suivi_oeil(numero=None):
    """Un départ simulé, tel que l'œil le voit et vu de dessus. Lit ../plans/trace_oeil.json, écrit depuis appli/ par
    `TRACE=1 npx tsx scripts/sim_balise.ts 300 400 > ../materiel/balise/plans/trace_oeil.json`. Les étiquettes sont
    placées pour ce fichier-là : avec un autre site (SITE=n), les déplacer."""
    from matplotlib.lines import Line2D

    d = json.load(open(os.path.join(SORTIE, "trace_oeil.json"), encoding="utf-8"))
    oeil, nid, portee_dos = np.array(d["oeilPos"]), d["capNid"], d["porteeDos"]
    VERT, GRIS, PALE = "#2f7d32", "#8a9099", "#b9c7d6"
    ecart = lambda a, b: np.degrees(np.angle(np.exp(1j * (a - b))))
    deg = lambda a: np.degrees(a) % 360

    def analyse(v):
        """Le calcul de capDepart (sim_balise.ts), refait ici pour pouvoir le dessiner."""
        det = np.array([[q[0], q[1], q[2], q[3], np.nan if q[4] is None else q[4]] for q in v["det"]])
        k = len(det) - 1
        while k > 0 and det[k, 0] - det[k - 1, 0] <= 1:
            k -= 1
        m = det[k:]
        fin = m[m[:, 0] >= m[-1, 0] - 0.4]
        az_fin = np.arctan2(np.sin(fin[:, 1]).mean(), np.cos(fin[:, 1]).mean())
        pres = m[np.isfinite(m[:, 4]) & (m[:, 4] >= 2.5)]
        q = pres[-1]
        rh = q[4] * np.cos(q[2])
        sortie = np.array([rh * np.sin(q[1]), rh * np.cos(q[1])])
        bout = max(rh + 1, portee_dos) * np.array([np.sin(az_fin), np.cos(az_fin)])
        corrige = np.arctan2(bout[0] - sortie[0], bout[1] - sortie[1])
        assert abs(ecart(corrige, v["cap"]["corrige"])) < 0.1, "le calcul ne retrouve pas celui de la simulation"
        return det, q, sortie, bout, az_fin, corrige

    caps = np.array([w["cap"]["corrige"] for w in d["vols"] if w["cap"]])
    moyenne = np.arctan2(np.sin(caps).mean(), np.cos(caps).mean())
    if numero is None:  # un départ ordinaire : celui dont l'erreur de cap est la médiane (basse) des douze
        e = [abs(ecart(w["cap"]["corrige"], nid)) if w["cap"] else 99 for w in d["vols"]]
        numero = int(np.argsort(e)[(len(e) - 1) // 2])
    v = d["vols"][numero]
    vol = np.array(v["vol"])
    det, q, sortie, bout, az_fin, corrige = analyse(v)
    rel = vol[:, 1:4] - oeil
    az_v, el_v = np.arctan2(rel[:, 0], rel[:, 1]), np.degrees(np.arcsin(rel[:, 2] / np.linalg.norm(rel, axis=1)))
    pts = np.column_stack([np.interp(det[:, 0], vol[:, 0], vol[:, 1]), np.interp(det[:, 0], vol[:, 0], vol[:, 2])])
    ciel = lambda az, el: np.array([(90 - el) * np.sin(az), (90 - el) * np.cos(az)])
    lisible = np.isfinite(det[:, 4])
    boite = dict(boxstyle="round,pad=0.25", fc="white", ec=PALE, lw=0.8, alpha=0.96)

    def note(axe, point, texte, vers, couleur=ENCRE, ha="center"):
        axe.annotate(texte, point, vers, color=couleur, fontsize=13, ha=ha, va="center", zorder=8, bbox=boite,
                     arrowprops=dict(arrowstyle="-", color=couleur, lw=0.9, shrinkA=3, shrinkB=5))

    fig = plt.figure(figsize=(17.6, 10.2), dpi=100)
    fig.text(0.5, 0.968, "Le suivi d'un départ par l'œil : un vol simulé, dix images par seconde", ha="center", va="center", fontsize=21, weight="bold", color=ENCRE)

    # --- à gauche : l'image du ciel ---
    ax = fig.add_axes([0.012, 0.115, 0.47, 0.80])
    ax.set_aspect("equal")
    ax.axis("off")
    ax.set_xlim(-108, 108)
    ax.set_ylim(-108, 108)
    ax.set_title("Ce que voit l'œil : tout le ciel, zénith au centre, redressé comme une carte", fontsize=15, color=ENCRE, pad=4)
    a = np.linspace(0, 2 * np.pi, 361)
    ax.fill(90 * np.sin(a), 90 * np.cos(a), color="#eaf2fb", ec=ENCRE, lw=1.4)
    for el in (30, 60):
        ax.plot((90 - el) * np.sin(a), (90 - el) * np.cos(a), color=PALE, lw=0.8)
        ax.text(0, -(90 - el) - 1.5, f"{el}° au-dessus de l'horizon", ha="center", va="top", fontsize=11, color="#7d8b9a")
    ax.plot(0, 0, marker="+", ms=12, mew=1.2, color="#7d8b9a")
    for nom, az in (("N", 0), ("E", 90), ("S", 180), ("O", 270)):
        ax.text(98 * np.sin(np.radians(az)), 98 * np.cos(np.radians(az)), nom, ha="center", va="center", fontsize=17, weight="bold", color=ENCRE)
    haut = el_v > 0
    ax.plot(*ciel(az_v[haut], el_v[haut]), color=GRIS, lw=1.0, ls=(0, (4, 3)), zorder=2)
    for sel, coul in ((lisible, BLEU), (~lisible, ENCRE)):
        ax.scatter(*ciel(det[sel, 1], np.degrees(det[sel, 2])), s=np.clip(det[sel, 3], 1.6, 12) ** 2 * 2.4, color=coul, zorder=3, lw=0)
    ax.plot([0, 90 * np.sin(corrige)], [0, 90 * np.cos(corrige)], color=ROUGE, lw=1.4, ls=(0, (6, 4)), zorder=1)
    ax.plot([83 * np.sin(nid), 97 * np.sin(nid)], [83 * np.cos(nid), 97 * np.cos(nid)], color=VERT, lw=4.5, zorder=4)
    boucle = det[np.argmin(np.abs(det[:, 0] - (det[0, 0] + 0.8)))]
    note(ax, ciel(det[0, 1], np.degrees(det[0, 2])), f"apparaît au-dessus de l'horizon,\n{det[0, 0]:.1f} s après le décollage".replace(".", ","), (66, 88))
    note(ax, ciel(boucle[1], np.degrees(boucle[2])), f"boucle de départ : à {boucle[3] and 0.028 / boucle[3] / d['pointRad']:.1f} m de l'œil,\nla tache fait {boucle[3]:.0f} points de long".replace(".", ","), (-47, -47))
    note(ax, ciel(q[1], np.degrees(q[2])), f"dernier point où la taille\nde la tache donne la distance\n(à {q[4]:.0f} m de l'œil)", (24, -17))
    note(ax, ciel(det[-1, 1], np.degrees(det[-1, 2])), f"perdu à {v['cap']['loin']:.0f} m (tache de {det[-1, 3]:.0f} points),\naprès {det[-1, 0] - det[0, 0]:.1f} s de suivi".replace(".", ","), (66, -46))

    # --- à droite : le même vol vu de dessus ---
    bx = fig.add_axes([0.535, 0.16, 0.45, 0.735])
    bx.set_aspect("equal")
    bx.set_title("Le même départ vu de dessus, en mètres", fontsize=15, color=ENCRE, pad=8)
    R_T = 16.0
    centre = np.array([np.sin(nid), np.cos(nid)]) * 6.5
    bx.set_xlim(centre[0] - 11.5, centre[0] + 11.5)
    bx.set_ylim(centre[1] - 10.2, centre[1] + 10.2)
    bx.grid(color="#dfe5ec", lw=0.8)
    bx.tick_params(labelsize=12, colors="#5b6672")
    bx.set_xticks(np.arange(-5, 20, 5))
    bx.set_yticks(np.arange(-5, 15, 5))
    for bord in bx.spines.values():
        bord.set_color(PALE)
    pres_v = np.hypot(vol[:, 1], vol[:, 2]) < 30
    bx.plot(vol[pres_v, 1], vol[pres_v, 2], color=GRIS, lw=1.0, ls=(0, (4, 3)), zorder=2)
    for sel, coul in ((lisible, BLEU), (~lisible, ENCRE)):
        bx.scatter(pts[sel, 0], pts[sel, 1], s=26, color=coul, zorder=3, lw=0)
    bx.plot([0, 30 * np.sin(nid)], [0, 30 * np.cos(nid)], color=VERT, lw=2.4, zorder=1)
    bx.plot([0, bout[0]], [0, bout[1]], color=GRIS, lw=1.0, zorder=1)
    loin = sortie + (bout - sortie) / np.hypot(*(bout - sortie)) * 30
    bx.plot([sortie[0], loin[0]], [sortie[1], loin[1]], color=ROUGE, lw=1.6, ls=(0, (6, 4)), zorder=4)
    bx.plot(*sortie, marker="x", ms=13, mew=2.6, color=ROUGE, zorder=5)
    bx.plot(*bout, marker="o", ms=9, mfc="white", mec=ROUGE, mew=2, zorder=5)
    bx.plot(0, 0, marker="s", ms=11, color=ENCRE, zorder=6)
    arc = nid + np.radians(np.linspace(-34, 34, 60))
    bx.plot(R_T * np.sin(arc), R_T * np.cos(arc), color=PALE, lw=0.8, zorder=1)
    trait = lambda c, demi, **k: bx.plot([(R_T - demi) * np.sin(c), (R_T + demi) * np.sin(c)], [(R_T - demi) * np.cos(c), (R_T + demi) * np.cos(c)], **k)
    for c in caps:
        trait(c, 0.45, color=ROUGE, lw=1.2, alpha=0.6, zorder=4)
    trait(moyenne, 0.9, color=ROUGE, lw=3.2, zorder=5)
    note(bx, (0, 0), "balise", (-2.6, 1.6))
    note(bx, sortie, "sortie de boucle, placée grâce\nà la taille de la tache", (sortie[0] - 3.4, sortie[1] + 4.0), ROUGE)
    note(bx, bout, f"fin de suivi supposée à {np.hypot(*bout):.0f} m,\ndans l'azimut des derniers points", (bout[0] - 1.2, bout[1] - 5.2), ROUGE)
    note(bx, pts[-1], f"perdu en réalité à {v['cap']['loin']:.0f} m", (pts[-1, 0] - 3.4, pts[-1, 1] + 3.0))
    note(bx, R_T * np.array([np.sin(moyenne), np.cos(moyenne)]), f"les douze départs du site :\nmoyenne {deg(moyenne):.0f}°, nid à {deg(nid):.0f}°", (centre[0] + 6.6, centre[1] - 7.6), ROUGE)

    fig.legend(handles=[
        Line2D([], [], marker="o", ls="", ms=11, color=BLEU, label="frelon vu, tache d'au moins 4 points : sa taille donne la distance"),
        Line2D([], [], marker="o", ls="", ms=6, color=ENCRE, label="frelon vu, tache plus petite : la direction seule"),
        Line2D([], [], color=GRIS, lw=1.2, ls=(0, (4, 3)), label="le vol réel, vu ou non"),
        Line2D([], [], color=ROUGE, lw=1.6, ls=(0, (6, 4)), label=f"cap retenu pour ce vol : {deg(corrige):.0f}° (de la sortie de boucle à la fin de suivi)"),
        Line2D([], [], color=GRIS, lw=1.2, label=f"azimut du point de perte, sans correction : {deg(az_fin):.0f}°"),
        Line2D([], [], color=VERT, lw=3, label=f"direction vraie du nid : {deg(nid):.0f}°"),
    ], loc="lower center", ncol=2, fontsize=13, frameon=False, bbox_to_anchor=(0.5, 0.005), columnspacing=3, handlelength=2.6)
    enregistre(fig, "suivi_oeil.png")
    return dict(numero=numero, brut=deg(az_fin), corrige=deg(corrige), nid=deg(nid), moyenne=deg(moyenne), perdu=v["cap"]["loin"], duree=det[-1, 0] - det[0, 0], images=len(det))


if __name__ == "__main__":
    quoi = sys.argv[1:] or ["ensemble", "profil", "tete", "pieces", "cablage", "suivi", "lunette", "pivot", "coupe", "porte"]
    el = balise.assemble() if {"ensemble", "profil", "tete", "lunette", "pivot", "coupe"} & set(quoi) else None
    if "ensemble" in quoi:
        vue_ensemble(el)
    if "profil" in quoi:
        plan_profil(el)
    if "tete" in quoi:
        vue_tete(el)
    if "pieces" in quoi:
        pieces_imprimees()
    if "cablage" in quoi:
        cablage()
    if "suivi" in quoi:
        suivi_oeil()
    if "lunette" in quoi:
        vue_lunette(el)
    if "pivot" in quoi:
        vue_pivot(el)
    if "coupe" in quoi:
        plan_lunette(el)
    if "porte" in quoi:
        vue_porte()
