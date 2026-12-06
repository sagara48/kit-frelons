"""Plans cotés et images de la station : `python3 plans.py` écrit tout dans ../plans.

Les élévations sont des rendus en projection parallèle : les cotes tracées par-dessus sont à l'échelle de l'image.
"""
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Arc, Circle, Polygon

import pieces as P
import rendu
import station
from outils import pol
from parametres import *

SORTIE = os.path.join(station.RACINE, "plans")
ENCRE, BLEU, ROUGE = "#1f2a36", "#0b5cad", "#b6191d"
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 15})


def feuille(img, cadre, titre=None, marge_haut=0.0):
    """Figure dont les coordonnées sont les millimètres de la vue."""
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


def cote(ax, a, b, decal, texte=None, couleur=BLEU, taille=15, cote_txt=0.0):
    """Cote entre deux points, décalée perpendiculairement de `decal` millimètres (lignes d'attache comprises)."""
    a, b = np.array(a, float), np.array(b, float)
    d = b - a
    n = np.array([-d[1], d[0]]) / np.hypot(*d)
    a2, b2 = a + n * decal, b + n * decal
    for p, q in ((a, a2), (b, b2)):
        ax.plot(*zip(p, q + n * np.sign(decal) * 6), color=couleur, lw=0.9)
    ax.annotate("", a2, b2, arrowprops=dict(arrowstyle="<|-|>", color=couleur, lw=1.3, shrinkA=0, shrinkB=0))
    m = (a2 + b2) / 2 + n * cote_txt
    angle = np.degrees(np.arctan2(d[1], d[0]))
    angle = angle - 180 if angle > 90 or angle < -90 else angle
    ax.text(*m, texte if texte else f"{np.hypot(*d):.0f}", color=couleur, fontsize=taille, ha="center", va="center", rotation=angle,
            bbox=dict(boxstyle="round,pad=0.12", fc="white", ec="none", alpha=0.92))


def niveau(ax, z, x0, x1, texte, couleur=ENCRE, cote_droit=True, taille=14):
    """Trait de niveau horizontal avec sa hauteur et sa légende."""
    ax.plot([x0, x1], [z, z], color=couleur, lw=0.9, ls=(0, (6, 4)))
    ax.text(x1 if cote_droit else x0, z, f" {z:.0f}  {texte} ", color=couleur, fontsize=taille, va="center",
            ha="left" if cote_droit else "right", bbox=dict(boxstyle="round,pad=0.1", fc="white", ec="none", alpha=0.9))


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


# ====================================================================================================================

def vue_ensemble(el, mail):
    vue = (-52, 18)
    img, cadre = rendu.rend(mail, vue, px_par_mm=1.05, marge=30)
    cadre2 = (cadre[0] - 230, cadre[1] + 250, cadre[2], cadre[3])
    large = np.full((img.shape[0], int(round((cadre2[1] - cadre2[0]) * 1.05)), 3), 255, np.uint8)
    x0 = int(round(230 * 1.05))
    large[:, x0:x0 + img.shape[1]] = img
    fig, ax = feuille(large, cadre2, "Station de rucher — vue d'ensemble (cage ouverte)", 0.035)
    zp = Z_BARRE_DESSUS + H_PIVOT
    g, dr = cadre2[0] + 12, cadre2[1] - 12
    reperes = [
        ((0, 0, P.Z_POTELET + L_POTELET + 45), "caméra de veille", (g, 1490), "left"),
        ((60, -40, P.Z_POTELET + 60), "antenne directive\n(tags)", (dr, 1420), "right"),
        ((P.SERVO_FOND_X - 20, P.LIEN_Y + 10, Z_AXE_SERVO), "servomoteur\nde la cage", (g, 1330), "left"),
        ((60, -60, Z_PLAN_APPAT + CAGE_COURSE + 50), "jupe de la cage\n(relevée)", (dr, 1250), "right"),
        ((40, -30, Z_PLAN_APPAT + 12), "coupelle d'appât", (dr, 1080), "right"),
        ((0, -Y_POTEAU, Z_APPAT + 200), "portique", (g, 1180), "left"),
        ((100, -150, Z_APPAT - 9), "plateau d'appât", (dr, 960), "right"),
        ((X_MAT - 45, 0, Z_BOITIER_RX + 60), "récepteur de tags", (g, 1010), "left"),
        ((X_MAT, 0, 700), "mât (profilé 30 x 30)", (dr, 800), "right"),
        ((20, 60, Z_CASQUETTE + 9), "casquette", (dr, 660), "right"),
        ((30, -90, Z_BOITIER + 70), "boîtier\nd'électronique", (g, 620), "left"),
        ((X_NACELLE + 60, Y_T, zp), "longue focale", (dr, 540), "right"),
        ((X_NACELLE + 20, Y_G, zp + 20), "grand champ", (dr, 450), "right"),
        ((X_NACELLE + 60, -Y_T, zp), "longue focale", (g, 470), "left"),
        ((X_NACELLE, -Y_G, zp + 20), "grand champ", (g, 380), "left"),
        ((X_BARRE, -400, Z_BARRE), "barre des caméras", (g, 280), "left"),
        ((X_MOTEUR, 0, Z_FACE_REDUCTEUR + 60), "motoréducteur", (dr, 330), "right"),
        ((0, -138, Z_PIED_DESSUS + 30), "butée ±190°", (g, 150), "left"),
        ((14, -16, (Z_TETE_DESSUS + Z_PLATEAU_HAUT) / 2 + 20), "axe d'acier et\ndeux roulements", (dr, 215), "right"),
        ((*pol(PIED_R_VERIN, 330), 40), "pied fileté", (dr, 60), "right"),
        ((*pol(PIED_R_PIQUET, 330), 100), "ancre de sol", (dr, 130), "right"),
        ((*pol(300, 210), Z_PIED_DESSUS), "pied en étoile", (g, 40), "left"),
    ]
    for p3, texte, (ex, ey), ha in reperes:
        u, v = projette(vue, p3)
        ey2 = ey + cadre[2] * 0 - 150 * 0
        etiquette(ax, (u, v), texte, (ex, ey2 - 150 + cadre[2] * 0), ha=ha)
    enregistre(fig, "vue_ensemble.png")


def axe(ax, x, z0, z1, texte=None, couleur=ROUGE):
    ax.plot([x, x], [z0, z1], color=couleur, lw=0.9, ls=(0, (12, 3, 2, 3)))
    if texte:
        ax.text(x, z1 + 8, texte, color=couleur, fontsize=13, ha="center", va="bottom", rotation=90)


NIVEAUX = [(0, "sol"), (Z_PIED_DESSUS, "dessus du pied"), (Z_BARRE, "axe de la barre"),
           (Z_BARRE_DESSUS + H_PIVOT, "axe des caméras"), (Z_APPAT, "plateau d'appât"), (Z_PLAN_APPAT, "appât"),
           (Z_TRAVERSE, "traverse"), (P.Z_POTELET + L_POTELET + 53, "sommet")]


def plan_face(mail):
    img, cadre = rendu.rend(mail, "face", cadre=(-600, 800, -70, 1650), px_par_mm=1.0)
    fig, ax = feuille(img, cadre, "Élévation de face (la station regarde vers vous)", 0.035)
    zp = Z_BARRE_DESSUS + H_PIVOT
    cote(ax, (-Y_T, zp), (Y_T, zp), -150, "900 entre longues focales")
    cote(ax, (-Y_G, zp), (Y_G, zp), -205, "500 entre grands champs")
    cote(ax, (-L_BARRE / 2, Z_BARRE), (L_BARRE / 2, Z_BARRE), -205, "barre 1000")
    cote(ax, (-PLATEAU_APPAT_D / 2, Z_APPAT - CP), (PLATEAU_APPAT_D / 2, Z_APPAT - CP), -45, f"plateau Ø {PLATEAU_APPAT_D:.0f}")
    cote(ax, (-Y_POTEAU, Z_TRAVERSE_DESSUS), (Y_POTEAU, Z_TRAVERSE_DESSUS), 165, "330 entre poteaux")
    cote(ax, (-BOITIER[1] / 2, Z_BOITIER + BOITIER[2]), (BOITIER[1] / 2, Z_BOITIER + BOITIER[2]), 60, "boîtier 200")
    cote(ax, (-110, Z_APPAT), (-110, Z_PLAN_APPAT), 150, "85")
    cote(ax, (-350, Z_TETE_DESSUS), (-350, Z_APPAT - CP), 0, f"mât {L_MAT:.0f}")
    for z, t in NIVEAUX:
        niveau(ax, z, 540 if z < 600 else 215, 575, t)
    axe(ax, 0, -40, 1590)
    enregistre(fig, "plan_face.png")


def plan_profil(mail):
    img, cadre = rendu.rend(mail, "profil", cadre=(-560, 800, -70, 1650), px_par_mm=1.0)
    fig, ax = feuille(img, cadre, "Élévation de profil (l'avant est à droite)", 0.035)
    axe(ax, 0, -40, 1620)
    ax.text(12, 1615, "axe de rotation", color=ROUGE, fontsize=13, ha="left", va="center")
    axe(ax, X_MAT, 600, 880, None)
    cote(ax, (X_MAT, 760), (0, 760), 0, "55")
    ax.text(X_MAT - 22, 760, "axe du mât", color=ROUGE, fontsize=13, ha="right", va="center")
    cote(ax, (0, Z_FACE_REDUCTEUR + 95), (X_MOTEUR, Z_FACE_REDUCTEUR + 95), 16, f"{ENTRAXE:.1f}".replace(".", ","))
    cote(ax, (X_BOITIER, Z_BOITIER), (X_BOITIER + BOITIER[0], Z_BOITIER), -120, "77", cote_txt=0)
    x1 = pol(PIED_R_VERIN, 330)[0]
    cote(ax, (-x1, 0), (x1, 0), -38, f"{2 * x1:.0f} entre pieds")
    cote(ax, (-480, 0), (-480, Z_PIED_DESSUS), 0, "150")
    cote(ax, (-175, Z_BOITIER_RX), (-175, Z_BOITIER_RX + BOITIER_RX[2]), 0, "160")
    for z, t in NIVEAUX:
        niveau(ax, z, 440 if z < 300 else 215, 575, t)
    zp = Z_BARRE_DESSUS + H_PIVOT
    etiquette(ax, (X_NACELLE + 60, zp + 35), f"grands champs : site {SITE_G:.0f}°\nlongues focales : site {SITE_T:.0f}°", (330, 520), ha="center")
    etiquette(ax, (X_BOITIER - 60, Z_BOITIER_RX + 40), "récepteur\nde tags", (-360, 820))
    etiquette(ax, (60, P.Z_POTELET + 55), "antenne", (300, 1560))
    etiquette(ax, (P.SERVO_FOND_X - 20, Z_AXE_SERVO), "servomoteur", (-330, 1500))
    etiquette(ax, (X_MOTEUR, Z_FACE_REDUCTEUR + 50), "motoréducteur", (330, 300))
    etiquette(ax, (0, Z_BOITIER + 75), "boîtier\nd'électronique", (330, 700))
    enregistre(fig, "plan_profil.png")


def plan_pied(el):
    bas = [e for e in el if e.bb.zmin < Z_FACE_REDUCTEUR + 5 and e.nom not in ("barre",)]
    mail = rendu.maillage(bas, tol=0.25)
    img, cadre = rendu.rend(mail, "dessus", cadre=(-470, 470, -330, 540), px_par_mm=1.35)
    fig, ax = feuille(img, cadre, "Pied et plateau de tête, vus de dessus (l'avant est à droite)", 0.045)
    for r, t, c in ((PIED_R_VERIN, f"pieds filetés M10 sur Ø {2 * PIED_R_VERIN:.0f}", BLEU), (PIED_R_PIQUET, f"ancres de sol sur Ø {2 * PIED_R_PIQUET:.0f}", ENCRE)):
        ax.add_patch(Circle((0, 0), r, fill=False, ec=c, lw=0.9, ls=(0, (6, 4))))
        ax.text(*pol(r, 42), t, color=c, fontsize=14, ha="center", va="center", rotation=-48,
                bbox=dict(boxstyle="round,pad=0.12", fc="white", ec="none", alpha=0.92))
    cote(ax, (0, 0), (X_MOTEUR, 0), 78, f"entraxe {ENTRAXE:.1f}".replace(".", ","))
    cote(ax, (X_MAT, 0), (0, 0), -150, "55")
    cote(ax, (-TETE_D / 2, 0), (TETE_D / 2, 0), 245, f"plateau de tête Ø {TETE_D:.0f}")
    cote(ax, (-PIED_R_DISQUE, 0), (PIED_R_DISQUE, 0), 290, f"disque du pied Ø {2 * PIED_R_DISQUE:.0f}")
    ax.add_patch(Arc((0, 0), 2 * BUTEE_R, 2 * BUTEE_R, theta1=BUTEE_AZ_TETE - BUTEE_COURSE / 2, theta2=BUTEE_AZ_TETE + BUTEE_COURSE / 2, ec=ROUGE, lw=2))
    etiquette(ax, pol(BUTEE_R, BUTEE_AZ_TETE + 14), f"coulisseau : {BUTEE_COURSE:.0f}° de course libre", (-300, 210))
    etiquette(ax, pol(137, BUTEE_AZ_PIED), "poteau de butée (fixe)\ndoigt, aimant d'origine", (-290, -250))
    etiquette(ax, (X_MAT, 0), "mât", (-210, 60))
    etiquette(ax, (X_MOTEUR + 5, -30), "moteur sur sa table\n(4 lumières : tension)", (300, -200))
    etiquette(ax, (22, -14), "tube d'acier, poulie de 80 dents\ncâble 12 V dans le tube", (300, -290))
    etiquette(ax, pol(PIED_R_VERIN, 90), "patte", (150, 500))
    enregistre(fig, "plan_pied.png")
    # vue 3D de l'axe, des roulements et de l'entraînement
    exclus = ("barre", "pied_filete", "piquet", "nacelle", "vitre", "boitier", "passe", "platine", "casquette", "support_casquette", "attache")
    proche = [e for e in el if e.bb.zmin < Z_PLATEAU_HAUT + 9 and not e.nom.startswith(exclus)]
    vue = (-35, 30)
    img, cadre = rendu.rend(rendu.maillage(proche, tol=0.15), vue, cadre=(-190, 205, 20, 420), px_par_mm=3.2)
    fig, ax = feuille(img, cadre, "Axe, roulements, entraînement et butée", 0.045)
    for p3, texte, vers in (
            ((0, -21, Z_TUBE_HAUT - 4), "tube d'acier fileté 1\"1/4, fixe\n(le câble 12 V passe dedans)", (-112, 398)),
            ((30, -70, Z_PLATEAU_HAUT + 18), "plateau haut : roulement haut,\nappui de la barre", (118, 398)),
            ((0, -29, Z_COURROIE + 12), "poulie fixe de 80 dents", (-130, 300)),
            ((X_MOTEUR / 2 + 6, -12, Z_COURROIE), "courroie GT2 fermée\nde 232 mm", (140, 95)),
            ((X_MOTEUR, 22, Z_FACE_REDUCTEUR + 70), "motoréducteur 26,85:1\narbre vers le bas", (150, 300)),
            ((0, -115, Z_TETE_DESSUS + 12), "doigt de butée (fixe)", (-125, 70)),
            ((0, BUTEE_R, Z_TETE_DESSUS + 10), "coulisseau", (160, 215)),
            ((X_MAT, -15, Z_TETE_DESSUS + 80), "mât", (-150, 235)),
            ((-60, -90, Z_TETE_DESSUS), "plateau de tête :\nroulement bas dessous", (-135, 150)),
            ((150, -100, Z_PIED_DESSUS), "pied", (150, 150))):
        etiquette(ax, projette(vue, p3), texte, vers)
    enregistre(fig, "vue_entrainement.png")


class _Seul:
    def __init__(self, solide, couleur=station.IMPRIME):
        self.solide, self.couleur = solide, couleur


def coupe_axe(el):
    """Coupe par le plan de symétrie : l'empilement de l'axe fixe, des roulements et de la poulie."""
    from outils import boite
    demi = boite(-400, 400, 0, 400, 0, 500)
    garde = [e for e in el if e.bb.zmin < Z_BARRE + 20 and e.bb.zmax > 100 and abs((e.bb.xmin + e.bb.xmax) / 2) < 140
             and e.bb.ymax > 1 and not e.nom.startswith(("nacelle", "vitre", "boitier", "passe", "platine", "equerre_mat_droite"))]
    coupes = []
    for e in garde:
        s = e.solide.intersect(demi)
        if s.vals() and s.val().Volume() > 1:
            coupes.append(_Seul(s, e.couleur))
    img, cadre = rendu.rend(rendu.maillage(coupes, tol=0.1, ang=0.2), "profil", cadre=(-185, 175, 100, 400), px_par_mm=3.6)
    fig, ax = feuille(img, cadre, "Coupe de l'axe (plan de symétrie, l'avant est à droite)", 0.05)
    zb, zh = Z_TETE_DESSOUS + ROULEMENT[2] / 2, Z_PLATEAU_HAUT + ROULEMENT[2] / 2
    for point, texte, vers in (
            ((TUBE_D / 2 - 1.5, 290), "tube d'acier 33/42 fileté,\nvissé dans la bride", (118, 300)),
            ((BRIDE_D / 2 - 8, Z_PIED_DESSUS + 3), "bride de sol, boulonnée\nà travers pied et renfort", (118, 122)),
            ((-70, Z_PIED_DESSUS - 27), "renfort collé sous le pied", (-112, 110)),
            ((26, Z_BOSSAGE + 4), "bague basse, posée\nsur le bossage", (118, 172)),
            ((29, zb), "roulement bas 6810", (118, 205)),
            ((39, Z_TETE_DESSOUS - 2), "cage du roulement,\nvissée sous le plateau", (-118, 160)),
            ((-100, Z_TETE_DESSOUS + 9), "plateau de tête", (-140, 222)),
            ((26, Z_COURROIE), "poulie fixe de 80 dents", (118, 248)),
            ((X_MOTEUR, Z_FACE_REDUCTEUR + 40), "moteur", (140, 345)),
            ((29, zh), "roulement haut 6810\net sa bague collée", (118, 385)),
            ((-80, Z_PLATEAU_HAUT + 9), "plateau haut", (-140, 322)),
            ((X_BARRE, Z_BARRE), "barre", (-140, 385)),
            ((X_MAT, 270), "mât", (-140, 270))):
        etiquette(ax, point, texte, vers)
    cote(ax, (-165, zb), (-165, zh), 0, f"{zh - zb:.0f} entre roulements")
    enregistre(fig, "coupe_axe.png")


def plan_portique():
    cadre = (-255, 255, 1050, 1625)
    vues = []
    for ferme in (False, True):
        el = [e for e in station.assemble("cage", cage_fermee=ferme) if e.bb.zmax > 1060]
        m = rendu.maillage(el, tol=0.25)
        vues.append((rendu.rend(m, "face", cadre=cadre, px_par_mm=1.3)[0], rendu.rend(m, "profil", cadre=(-230, 200, 1050, 1625), px_par_mm=1.3)[0]))
    haut = np.hstack([vues[0][0], vues[1][0]])
    bas = np.hstack([vues[0][1], vues[1][1]])
    bas = np.hstack([bas, np.full((bas.shape[0], haut.shape[1] - bas.shape[1], 3), 255, np.uint8)])
    img = np.vstack([haut, bas])
    hmm = cadre[3] - cadre[2]
    fig, ax = feuille(img, (0, 2 * 510, -hmm, hmm), "Portique : cage ouverte (à gauche) et fermée (à droite)", 0.03)

    def haut_g(y, z):                    # coordonnées dans la vue de face de gauche
        return (y + 255, z - 1050)

    def haut_d(y, z):
        return (y + 255 + 510, z - 1050)

    cote(ax, haut_g(-150, Z_PLAN_APPAT), haut_g(-150, PLAFOND_Z), 0, "100")
    cote(ax, haut_g(205, Z_PLAN_APPAT), haut_g(205, Z_TRAVERSE_DESSOUS - 32), 0, f"caméra à {Z_TRAVERSE_DESSOUS - 32 - Z_PLAN_APPAT:.0f}")
    cote(ax, haut_d(118, Z_PLAN_APPAT + CAGE_H), haut_d(118, Z_PLAN_APPAT + CAGE_H + CAGE_COURSE), 0, f"course {CAGE_COURSE:.0f}")
    cote(ax, haut_d(-CAGE_D / 2, Z_PLAN_APPAT), haut_d(CAGE_D / 2, Z_PLAN_APPAT), -62, f"jupe Ø {CAGE_D:.0f}")
    cote(ax, haut_g(-Y_POTEAU, Z_TRAVERSE_DESSUS), haut_g(Y_POTEAU, Z_TRAVERSE_DESSUS), 150, "330")
    etiquette(ax, haut_g(0, PLAFOND_Z), "plafond transparent", haut_g(-150, 1340))
    etiquette(ax, haut_g(TIGE_Y, 1240), "tige de guidage Ø 5", haut_g(195, 1130))
    etiquette(ax, haut_g(TIRANT_Y, 1340), "tirant M5", haut_g(190, 1375))
    etiquette(ax, haut_g(0, 1392), "caméra d'appât", haut_g(-165, 1470))
    etiquette(ax, haut_d(0, Z_PLAN_APPAT + 12), "coupelle", haut_d(-175, 1130))
    etiquette(ax, haut_d(0, 1500), "antenne", haut_d(170, 1585))
    etiquette(ax, haut_d(0, 1560), "caméra de veille", haut_d(-150, 1600))
    ax.text(215, -30, "Profil, cage ouverte", fontsize=15, ha="center", color=ENCRE, weight="bold")
    ax.text(215 + 430, -30, "Profil, cage fermée", fontsize=15, ha="center", color=ENCRE, weight="bold")
    xo = 230                             # la vue de profil commence à X = -230

    def bas_g(x, z):
        return (xo + x, -hmm + z - 1050)

    def bas_d(x, z):
        return (xo + 430 + x, -hmm + z - 1050)

    etiquette(ax, bas_g(P.LIEN_X - 8, Z_AXE_SERVO + 35), "manivelle en haut :\ncage ouverte", bas_g(-125, 1565))
    etiquette(ax, bas_g(P.LIEN_X - 3, Z_PLAN_APPAT + CAGE_COURSE + 125), "biellette\nde 100", bas_g(-180, 1300))
    etiquette(ax, bas_g(P.SERVO_FOND_X - 15, Z_AXE_SERVO), "servomoteur", bas_g(-150, 1440))
    etiquette(ax, bas_d(P.LIEN_X - 8, Z_AXE_SERVO - 30), "manivelle en bas :\nfermée, verrouillée", (880, -hmm + 420))
    etiquette(ax, bas_d(P.LIEN_X + 6, Z_PLAN_APPAT + CAGE_H - 4), "patte de la jupe\n(axe à goupille)", (880, -hmm + 250))
    etiquette(ax, bas_d(60, P.Z_POTELET + 50), "antenne", (880, -hmm + 540))
    enregistre(fig, "plan_portique.png")


def vue_distributeur():
    el = [e for e in station.assemble("distributeur") if e.bb.zmin > 1000]
    vue = (-52, 22)
    img, cadre = rendu.rend(rendu.maillage(el, tol=0.25), vue, px_par_mm=2.2, marge=25)
    cadre2 = (cadre[0] - 90, cadre[1] + 110, cadre[2], cadre[3])
    large = np.full((img.shape[0], int(round((cadre2[1] - cadre2[0]) * 2.2)), 3), 255, np.uint8)
    large[:, int(round(90 * 2.2)):int(round(90 * 2.2)) + img.shape[1]] = img
    fig, ax = feuille(large, cadre2, "Variante « distributeur » (sans cage)", 0.05)
    for p3, texte, vers in (((60, -60, Z_APPAT + DISTRIBUTEUR_H), "distributeur à 5 compartiments\n(Ø 29 cm, posé entre 3 cales)", (cadre2[1] - 120, cadre[2] + 40)),
                            ((0, -85, Z_TRAVERSE_DESSOUS - 20), "caméra d'appât glissée\nau-dessus du compartiment ouvert", (cadre2[0] + 115, cadre[3] - 60)),
                            ((*pol(DISTRIBUTEUR_D / 2 + 6, 225), Z_APPAT + 7), "cale", (cadre2[0] + 40, cadre[2] + 60))):
        etiquette(ax, projette(vue, p3), texte, vers)
    enregistre(fig, "vue_distributeur.png")


def planches_cnc():
    plaques = [f() for f in P.PLAQUES]
    fig, axes = plt.subplots(4, 2, figsize=(13, 26), dpi=100)
    fig.suptitle("Plaques à usiner (cotes en mm) — les fichiers DXF font foi", fontsize=21, weight="bold", color=ENCRE, y=0.99)
    teintes = {}
    palette = ["#0b5cad", "#b6191d", "#2e7d32", "#8e24aa", "#ef6c00", "#00838f", "#6d4c41", "#c2185b"]
    for ax, p in zip(axes.flat, plaques):
        fil = p.contour.faces("<Z").val().outerWire()
        # remet les arêtes bout à bout
        segs = [[(q.x, q.y) for q in [a.positionAt(i / 120) for i in range(121)]] for a in fil.Edges()]
        chaine = segs.pop(0)
        while segs:
            fin = np.array(chaine[-1])
            k, sens = min(((i, r) for i in range(len(segs)) for r in (False, True)),
                          key=lambda kr: np.hypot(*(np.array(segs[kr[0]][-1 if kr[1] else 0]) - fin)))
            s = segs.pop(k)
            chaine += s[::-1] if sens else s
        ax.add_patch(Polygon(chaine, closed=True, fc="#ead9c4" if p.matiere == "cp" else "#d6ecf7", ec=ENCRE, lw=1.6))
        for lum in p.lumieres:
            fl = lum.faces("<Z").val().outerWire()
            for a in fl.Edges():
                q = [a.positionAt(i / 20) for i in range(21)]
                ax.plot([w.x for w in q], [w.y for w in q], color=ROUGE, lw=1.6)
        for x, y, d, prof, quoi in p.trous:
            cle = (d, prof)
            teintes.setdefault(cle, palette[len(teintes) % len(palette)])
            ax.add_patch(Circle((x, y), max(d / 2, 2.2), fc=teintes[cle] if prof else "white", ec=teintes[cle], lw=1.8))
        for x, y, d, quoi in p.a_verifier:
            ax.add_patch(Circle((x, y), d / 2, fc="none", ec="#777777", lw=1.2, ls=(0, (3, 2))))
        b = p.contour.val().BoundingBox()
        ax.set_xlim(b.xmin - 0.14 * b.xlen, b.xmax + 0.14 * b.xlen)
        ax.set_ylim(b.ymin - 0.2 * b.ylen, b.ymax + 0.14 * b.ylen)
        ax.set_aspect("equal")
        ax.axis("off")
        matiere = f"contreplaqué filmé {p.epaisseur:.0f}" if p.matiere == "cp" else f"polycarbonate {p.epaisseur:.0f}"
        ax.set_title(f"{p.nom}  —  {matiere}", fontsize=16, color=ENCRE, weight="bold")
        cote(ax, (b.xmin, b.ymin), (b.xmax, b.ymin), -0.09 * b.ylen, f"{b.xlen:.0f}", taille=14)
        cote(ax, (b.xmax, b.ymin), (b.xmax, b.ymax), -0.07 * b.xlen, f"{b.ylen:.0f}", taille=14)
        vus = []
        for x, y, d, prof, quoi in p.trous:
            if (d, prof) not in vus:
                vus.append((d, prof))
        legende = "   ".join(f"Ø {d:g}" + (f" borgne {prof:g}" if prof else "") + f" x{sum(1 for t in p.trous if (t[2], t[3]) == (d, prof))}" for d, prof in vus)
        ax.text((b.xmin + b.xmax) / 2, b.ymin - 0.17 * b.ylen, legende, fontsize=12.5, ha="center", va="top", color=ENCRE, wrap=True)
        for d, prof in vus:                                   # pastilles de légende à côté d'un trou de chaque sorte
            x, y = next((t[0], t[1]) for t in p.trous if (t[2], t[3]) == (d, prof))
            ax.text(x, y + max(d / 2, 2.2) + 0.012 * b.ylen, f"{d:g}", fontsize=11, ha="center", va="bottom", color=teintes[(d, prof)])
    fig.text(0.5, 0.012, "Disque plein : trou borgne percé par le dessus.   Trait rouge : lumière du coulisseau.\n"
             "Cercle pointillé gris : à percer d'après la pièce du commerce reçue (plateau tournant).", fontsize=13.5, ha="center", color=ENCRE)
    fig.tight_layout(rect=(0, 0.028, 1, 0.98))
    enregistre(fig, "planches_cnc.png")


def pieces_imprimees():
    noms = [f.__name__ for f in P.IMPRIMEES]
    col, case = 4, 300
    lig = (len(noms) + col - 1) // col
    fig = plt.figure(figsize=(col * case / 100, (lig * (case + 62) + 70) / 100), dpi=100)
    fig.text(0.5, 1 - 34 / (lig * (case + 62) + 70), "Pièces à imprimer (ASA clair)", fontsize=21, weight="bold", ha="center", color=ENCRE)
    for i, f in enumerate(P.IMPRIMEES):
        s = station.a_l_origine(f())
        b = s.val().BoundingBox()
        m = rendu.maillage([_Seul(s)], tol=0.08, ang=0.2)
        img, cadre = rendu.rend(m, (-55, 28), px_par_mm=1.0, marge=0, sur=1)
        dim = max(cadre[1] - cadre[0], cadre[3] - cadre[2])
        img, cadre = rendu.rend(m, (-55, 28), px_par_mm=(case - 24) / dim, marge=0, sur=3)
        r, c = divmod(i, col)
        haut_total = lig * (case + 62) + 70
        ax = fig.add_axes([c / col, 1 - (70 + r * (case + 62) + case) / haut_total, 1 / col, case / haut_total])
        toile = np.full((case, case, 3), 255, np.uint8)
        y0, x0 = (case - img.shape[0]) // 2, (case - img.shape[1]) // 2
        toile[y0:y0 + img.shape[0], x0:x0 + img.shape[1]] = img
        ax.imshow(toile)
        ax.axis("off")
        q = station.QUANTITES.get(f.__name__, 1)
        fig.text((c + 0.5) / col, 1 - (70 + r * (case + 62) + case + 16) / haut_total, f.__name__ + (f"  x{q}" if q > 1 else ""),
                 fontsize=13.5, ha="center", va="center", color=ENCRE, weight="bold")
        fig.text((c + 0.5) / col, 1 - (70 + r * (case + 62) + case + 40) / haut_total, f"{b.xlen:.0f} x {b.ylen:.0f} x {b.zlen:.0f} mm",
                 fontsize=12.5, ha="center", va="center", color="#555555")
    enregistre(fig, "pieces_imprimees.png")




if __name__ == "__main__":
    quoi = sys.argv[1:] or ["ensemble", "face", "profil", "pied", "coupe", "portique", "distributeur", "cnc", "imprimees"]
    el = station.assemble("cage")
    mail = rendu.maillage(el)
    if "ensemble" in quoi:
        vue_ensemble(el, mail)
    if "face" in quoi:
        plan_face(mail)
    if "profil" in quoi:
        plan_profil(mail)
    if "pied" in quoi:
        plan_pied(el)
    if "coupe" in quoi:
        coupe_axe(el)
    if "portique" in quoi:
        plan_portique()
    if "distributeur" in quoi:
        vue_distributeur()
    if "cnc" in quoi:
        planches_cnc()
    if "imprimees" in quoi:
        pieces_imprimees()
