"""Plans et images de la balise : `python3 plans_balise.py [ensemble profil tete pieces cablage]` écrit dans ../plans."""
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import FancyBboxPatch

import balise
import pieces_balise as P
import rendu
from cotes import *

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
        fig.text(0.5, 1 - 0.45 * marge_haut / (1 + marge_haut), titre, ha="center", va="center", fontsize=21, weight="bold", color=ENCRE)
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


def vue_ensemble(el):
    vue, px = (-58, 14), 1.5
    img, cadre = rendu.rend(rendu.maillage(el), vue, px_par_mm=px, marge=26)
    img, cadre2 = elargit(img, cadre, 330, 330, px)
    fig, ax = feuille(img, cadre2, "Balise d'appât — vue d'ensemble", 0.04)
    g, dr = cadre2[0] + 12, cadre2[1] - 12
    zo = Z_OEIL_PONT
    reperes = [
        ((0, -20, zo + 22), "œil : caméra de 200°\nsous un dôme", (g, 1800), "left"),
        ((0, -33, zo - 50), "Raspberry Pi Zero 2 W\n(dans le corps de l'œil)", (dr, 1770), "right"),
        ((40, 0, PAN_Z_HAUT + 26), "mors du panneau", (dr, 1690), "right"),
        ((120, -70, PAN_Z_BAS + 70), "panneau solaire de 6 W :\nil sert aussi de toit", (g, 1660), "left"),
        ((170, -48, Z_BOIT_BAS + 20), "boîtier : carte ESP32-S3 et 4G,\naccus, convertisseur", (dr, 1560), "right"),
        ((X_POT, 0, Z_BOIT_BAS), "caméra d'appât,\nvers le bas", (g, 1480), "left"),
        ((60, -20, Z_BOIT_BAS - 30), "console de la tête", (dr, 1440), "right"),
        ((0, -10, 1330), "longeron : tube carré\nd'aluminium de 20", (g, 1330), "left"),
        ((X_POT + 50, -40, Z_APPAT), "plateau de pose blanc", (dr, 1250), "right"),
        ((X_POT, 0, Z_APPAT + 10), "mèche", (g, 1215), "left"),
        ((X_POT + 20, -42, Z_POT_BAS + 60), "pot à miel de 500 g\n(sirop d'appât)", (dr, 1150), "right"),
        ((X_POT - 40, -30, Z_BRAS_POT + 12), "coupelle", (g, 1105), "left"),
        ((80, -20, Z_BRAS_POT - 30), "console du pot", (dr, 1050), "right"),
        ((X_POTEAU, -30, 1000), "piquet de clôture\n(non fourni), deux colliers", (g, 1000), "left"),
    ]
    for p3, texte, vers, ha in reperes:
        etiquette(ax, projette(vue, p3), texte, vers, ha=ha)
    enregistre(fig, "vue_ensemble.png")


def plan_profil(el):
    px = 1.5
    img, cadre = rendu.rend(rendu.maillage(el), "profil", px_par_mm=px, marge=30)
    img, cadre2 = elargit(img, cadre, 150, 420, px)
    fig, ax = feuille(img, cadre2, "Balise d'appât — profil (le sud est à droite), cotes en mm depuis le sol", 0.04)
    xd = cadre[1] + 20
    for z, t in ((Z_OEIL_PONT + SAILLIE_OBJECTIF, "objectif de l'œil"), (Z_LONG_HAUT, "haut du longeron"), (PAN_Z_HAUT, "arête haute du panneau"),
                 (Z_BOIT_BAS, "objectif de la caméra d'appât"), (Z_APPAT, "plateau de pose"), (Z_POT_BAS, "fond du pot"), (Z_LONG_BAS, "bas du longeron")):
        niveau(ax, z, -30, xd, t)
    cote(ax, (X_POT + 96, Z_APPAT), (X_POT + 96, Z_BOIT_BAS), -22, f"{H_CAMERA:.0f}")
    cote(ax, (0, Z_LONG_BAS - 22), (X_POT, Z_LONG_BAS - 22), -16, f"{X_POT:.0f}")
    cote(ax, (-LONG_C / 2 - 60, Z_LONG_BAS), (-LONG_C / 2 - 60, Z_LONG_HAUT), 22, f"longeron {L_LONG:.0f}")
    cote(ax, (PAN_X_BAS + 6, PAN_Z_BAS + 8), (PAN_X_HAUT + 6, PAN_Z_HAUT + 28), 40, f"panneau {PAN_L:.0f} à {PAN_PENTE:.0f}°")
    enregistre(fig, "plan_profil.png")


def vue_tete(el):
    """La tête ouverte : sans couvercle ni panneau, vue de dessus de trois quarts."""
    garde = [e for e in el if e.nom in ("boitier", "carte", "accus", "convertisseur", "camera_appat", "console_tete", "longeron", "appui_panneau", "corps_oeil")]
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
        ((CARTE_X0 + 70, CARTE_Y0 + 15, zf + 27), "carte ESP32-S3 + SIM7670G\n(son accu au dos)", (g, lig(0.20)), "left"),
        ((ACCUS_X0 + 40, ACCUS_Y0 + 20, zf + 21), "deux accus 18650\nen parallèle", (dr, lig(0.86)), "right"),
        ((CONV_X0 + 20, CONV_Y0 + 7, zf + 7), "convertisseur 5 V\nde l'œil (coupure vraie)", (dr, lig(0.60)), "right"),
        ((X_POT, 0, zf + 6), "caméra d'appât\n(objectif dans le fond)", (dr, lig(0.34)), "right"),
        ((VIS_BOIT_X[1], VIS_BOIT_Y, zf), "deux vis M4 vers la console,\nentre la carte et les accus", (g, lig(0.44)), "left"),
        ((BOIT_X0 + 1, 0, P.Z_SORTIE), "câble de l'œil,\npar l'intérieur du tube", (g, lig(0.66)), "left"),
        ((BOIT_X0 + 1, 30, P.Z_SORTIE), "câble du panneau", (g, lig(0.90)), "left"),
    ]
    for p3, texte, vers, ha in reperes:
        etiquette(ax, projette(vue, p3), texte, vers, ha=ha, taille=13)
    enregistre(fig, "vue_tete.png")


class Faux:
    def __init__(self, solide, couleur):
        self.solide, self.couleur = solide, couleur


def pieces_imprimees():
    noms = [f.__name__ for f in P.IMPRIMEES]
    b = balise.bilan(balise.assemble(contexte=False))
    cols, px = 4, 2.0
    rangs = (len(noms) + cols - 1) // cols
    case_l, case_h = 250, 215
    fig = plt.figure(figsize=(cols * case_l * px / 100, (rangs * case_h * px + 70) / 100), dpi=100)
    fig.text(0.5, 1 - 35 / (rangs * case_h * px + 70), "Pièces à imprimer, posées comme sur le plateau (ASA)", ha="center", va="center", fontsize=21, weight="bold", color=ENCRE)
    for i, f in enumerate(P.IMPRIMEES):
        s = balise.pose(f.__name__, f())
        coul = balise.BLANC if f.__name__ in ("plateau_pose", "couvercle") else balise.IMPRIME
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
        d = b["pieces_imprimees"][f.__name__]
        bb = s.val().BoundingBox()
        ax.text(0, -case_h * px / 2 + 30, f"{f.__name__}\n{bb.xlen:.0f} × {bb.ylen:.0f} × {bb.zlen:.0f} mm, ≈ {d['masse_g']} g", ha="center", va="center", fontsize=14, color=ENCRE)
    enregistre(fig, "pieces_imprimees.png")


def cablage():
    fig = plt.figure(figsize=(15, 9), dpi=100)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, 150)
    ax.set_ylim(0, 90)
    ax.axis("off")
    ax.text(75, 86, "Câblage de la balise", ha="center", va="center", fontsize=21, weight="bold", color=ENCRE)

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

    R_F, N_F, V_F, O_F, P_F = "#c0261c", "#22262b", "#1d7d46", "#c46a00", "#6a3fa0"
    bloc(3, 60, 30, 19, "Panneau solaire", ("5,5 V, 6 W", "câble raccourci à 30 cm"), "#e6eefc")
    bloc(3, 27, 30, 24, "Accus", ("2 × 18650 en parallèle", "+ 1 dans le support de la carte", "≈ 10 Ah, 37 Wh", "fusible de 3 A sur le fil +"), "#f6efe1")
    bloc(47, 25, 56, 54, "Carte ESP32-S3 + SIM7670G", (
        "entrée solaire (bornier) : chargeur réglé pour 5 à 6 V", "accu : support de la carte et broches VBAT", "jauge de charge, interrupteur",
        "connecteur de caméra à 24 points", "4G (nano-SIM), Bluetooth, Wi-Fi, carte SD", "",
        "une sortie pour allumer l'œil", "liaison série avec l'œil (TX, RX)", "broches libres : à relever sur le schéma de la carte"), "#e7f4ec")
    bloc(55, 4, 40, 14, "Caméra d'appât", ("OV2640 ou OV5640, nappe d'origine", "objectif dans le fond du boîtier"))
    bloc(117, 56, 30, 23, "Convertisseur 5 V", ("Pololu U3V70F5", "coupure vraie par EN", "rappel à la masse :", "éteint par défaut"), "#fdeeee")
    bloc(117, 14, 30, 32, "Œil", ("Raspberry Pi Zero 2 W", "RXD = GPIO 15", "TXD = GPIO 14", "caméra IMX219 de 200°", "nappe de 73 mm", "carte SD de 32 Go"), "#efeafa")
    fil([(33, 73), (47, 73)], R_F, "+ panneau")
    fil([(33, 66), (47, 66)], N_F, "− panneau")
    fil([(33, 43), (47, 43)], R_F, "+ accus")
    fil([(33, 35), (47, 35)], N_F, "masse")
    fil([(103, 74), (117, 74)], R_F, "+ accus")
    fil([(103, 67), (117, 67)], N_F, "masse")
    fil([(103, 60), (117, 60)], O_F, "marche (EN)")
    fil([(132, 56), (132, 46)], R_F)
    ax.text(134, 51, "5 V", ha="left", va="center", fontsize=11, color=R_F)
    fil([(103, 40), (117, 40)], V_F, "TX → RXD")
    fil([(103, 33), (117, 33)], P_F, "RX ← TXD")
    fil([(103, 27), (110, 27), (110, 20), (117, 20)], N_F, "masse", seg=2, dy=-1.6)
    fil([(75, 25), (75, 18)], "#555c66", lw=3.4)
    ax.text(77, 21.5, "nappe", ha="left", va="center", fontsize=11, color="#555c66")
    ax.text(75, 1.6, "Quatre fils montent à l'œil par l'intérieur du longeron : 5 V, masse, TX, RX.", ha="center", va="center", fontsize=12, color=ENCRE)
    enregistre(fig, "cablage.png")


if __name__ == "__main__":
    quoi = sys.argv[1:] or ["ensemble", "profil", "tete", "pieces", "cablage"]
    el = balise.assemble() if {"ensemble", "profil", "tete"} & set(quoi) else None
    if "ensemble" in quoi:
        vue_ensemble(el)
    if "profil" in quoi:
        plan_profil([e for e in el])
    if "tete" in quoi:
        vue_tete(el)
    if "pieces" in quoi:
        pieces_imprimees()
    if "cablage" in quoi:
        cablage()
