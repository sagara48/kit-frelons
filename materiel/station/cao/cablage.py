"""Schéma de câblage de la station (blocs et liaisons) : `python3 cablage.py` écrit ../plans/cablage.png et .svg.

Le détail broche par broche est dans docs/CONCEPTION_STATION.md ; ce dessin montre qui est relié à quoi et par quoi.
"""
import math
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Rectangle

ICI = os.path.dirname(os.path.abspath(__file__))
SORTIE = os.path.join(os.path.dirname(ICI), "plans")
ENCRE = "#1f2a36"
V12, V5, V6, SIG, USB, CAM = "#c62828", "#ef6c00", "#8e24aa", "#0b5cad", "#2e7d32", "#546e7a"
HAUT = 1900

plt.rcParams.update({"font.family": "DejaVu Sans"})
fig = plt.figure(figsize=(13, HAUT / 100), dpi=100)
ax = fig.add_axes([0, 0, 1, 1])
ax.set_xlim(0, 1300)
ax.set_ylim(HAUT, 0)
ax.axis("off")


def zone(y0, y1, titre, teinte):
    ax.add_patch(Rectangle((20, y0), 1260, y1 - y0, fc=teinte, ec="#b0b7bf", lw=1.0, zorder=0))
    ax.text(34, y0 + 22, titre, fontsize=15, weight="bold", color=ENCRE, va="center", zorder=1)


def bloc(x, y, w, h, titre, lignes=(), fc="white", taille=11.8, titre_taille=13):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0,rounding_size=7", fc=fc, ec=ENCRE, lw=1.5, zorder=3))
    ax.text(x + w / 2, y + 19, titre, fontsize=titre_taille, weight="bold", color=ENCRE, ha="center", va="center", zorder=4)
    for i, t in enumerate(lignes):
        ax.text(x + 12, y + 45 + i * 23.5, t, fontsize=taille, color=ENCRE, va="center", zorder=4)


def fil(points, couleur, texte=None, ou=0.5, decal=(0, -11), lw=2.6):
    xs, ys = zip(*points)
    ax.plot(xs, ys, color=couleur, lw=lw, solid_capstyle="round", solid_joinstyle="round", zorder=2)
    if texte:
        longueurs = [math.hypot(xs[i + 1] - xs[i], ys[i + 1] - ys[i]) for i in range(len(xs) - 1)]
        cible, cumul = ou * sum(longueurs), 0.0
        px, py = xs[-1], ys[-1]
        for i, l in enumerate(longueurs):
            if cumul + l >= cible:
                f = (cible - cumul) / l if l else 0
                px, py = xs[i] + f * (xs[i + 1] - xs[i]), ys[i] + f * (ys[i + 1] - ys[i])
                break
            cumul += l
        ax.text(px + decal[0], py + decal[1], texte, fontsize=11.5, color=couleur, ha="center", va="center", zorder=6,
                bbox=dict(boxstyle="round,pad=0.12", fc="white", ec="none", alpha=0.95))


def fusible(x, y, texte):
    ax.add_patch(FancyBboxPatch((x - 38, y - 13), 76, 26, boxstyle="round,pad=0,rounding_size=6", fc="white", ec=V12, lw=1.6, zorder=5))
    ax.text(x, y, texte, fontsize=11.5, color=V12, ha="center", va="center", weight="bold", zorder=6)


ax.text(650, 34, "Station de rucher — câblage", fontsize=22, weight="bold", color=ENCRE, ha="center", va="center")

# ---------------------------------------------------------------- coin énergie
zone(64, 322, "Coin énergie, à 5-10 m de la station (au sud, dégagé)", "#fff8e1")
bloc(50, 110, 270, 84, "Panneau solaire", ["115 W, 12 V, châssis incliné"])
bloc(450, 110, 300, 84, "Régulateur MPPT 75/10", ["PV · batterie · sortie utilisation"])
bloc(430, 246, 340, 58, "Batterie LiFePO4", ["12,8 V 30 Ah, coupure de charge au froid"], taille=11.3)
bloc(900, 110, 300, 84, "Départ vers la station", ["pris sur la sortie utilisation"])
fil([(320, 152), (450, 152)], V12, "MC4, 4 mm²")
fil([(600, 194), (600, 246)], V12)
fusible(600, 220, "15 A")
fil([(750, 152), (900, 152)], V12)
fusible(825, 152, "7,5 A")
fil([(1050, 194), (1050, 372)], V12, "2 x 2,5 mm² sous gaine, 5 à 10 m", ou=0.3, decal=(-150, 0))

# ---------------------------------------------------------------- pied
zone(338, 440, "Pied de la station (fixe)", "#eceff1")
bloc(880, 372, 340, 50, "Connecteur étanche 2 broches", [], titre_taille=12.5)
fil([(1050, 422), (1050, 500)], V12, "câble souple 2 x 1,5 mm² par l'axe (il se vrille de ±190°)", ou=0.42, decal=(-262, 0))

# ---------------------------------------------------------------- boîtier
zone(456, 1318, "Boîtier d'électronique (tourne avec la tête)", "#e8f1fb")
bloc(880, 500, 340, 46, "Bornier d'entrée", [], titre_taille=12.5)
fil([(1050, 546), (1050, 600), (185, 600)], V12, "12 V", ou=0.55)
fusible(1050, 574, "F1 5 A")
for x in (185, 495, 805, 1115):
    fil([(x, 600), (x, 650)], V12)
bloc(40, 650, 290, 92, "Abaisseur 5 V permanent", ["0,5 A, toujours en marche", "→ VSYS du Pico, par une diode"])
bloc(350, 650, 290, 92, "Abaisseur principal 5 V", ["5,5 A ; EN : le Pico peut l'arrêter", "→ Raspberry Pi 5 et modem"])
bloc(660, 650, 290, 92, "Abaisseur du servo 6 V", ["2,5 A ; EN : le Pico peut l'arrêter", "→ servomoteur de la cage"])
bloc(970, 650, 290, 92, "Pilote de moteur TMC2209", ["12 V + condensateur de 100 µF", "logique en 3,3 V (du Pico)"])
fusible(185, 625, "F4 1 A")
fusible(805, 625, "F3 2 A")
fusible(1115, 625, "F2 2 A")

bloc(40, 838, 580, 316, "Raspberry Pi Pico 2 — superviseur (toujours alimenté)", [
    "VSYS ← 5 V permanent",
    "GP2 pas · GP3 sens · GP4 marche → pilote du moteur",
    "GP6 ← capteur d'origine (rappel interne au 3,3 V)",
    "GP7 → signal du servomoteur (50 Hz)",
    "GP8 ← contact « fermée »   ·   GP9 ← contact « ouverte »",
    "GP10 ← bouton « fait »",
    "GP11 → arrêt de l'abaisseur principal (transistor 2N7000)",
    "GP12 → arrêt de l'abaisseur du servo (transistor 2N7000)",
    "GP14 SDA · GP15 SCL ↔ inclinomètre et thermomètre",
    "GP26 ← tension d'entrée (pont 47 kΩ / 10 kΩ)",
    "USB ↔ Raspberry Pi 5 : ordres, mesures, chien de garde",
], fc="#fffde7")
bloc(690, 838, 540, 316, "Raspberry Pi 5 + carte Camarray", [
    "USB-C ← 5 V principal (cordon court et gros)",
    "CAM 1 ← carte Camarray ← 4 nappes de 22 broches",
    "CAM 0 ← caméra d'appât (adaptateurs et câble HDMI)",
    "USB ↔ modem 4G (données)",
    "USB ↔ Pico 2",
    "USB ↔ caméra de veille",
    "USB → récepteur de tags (alimentation seulement)",
    "Bluetooth ↔ récepteur de tags (trames)",
    "Bluetooth ↔ régulateur solaire (tension, courant)",
    "J5 ← pile d'horloge  ·  carte microSD « endurance »",
], fc="#fffde7")
bloc(40, 1196, 290, 92, "Inclinomètre, thermomètre", ["deux petits modules I²C", "alimentés en 3,3 V par le Pico"], fc="#fffde7")
bloc(800, 1196, 330, 92, "Modem 4G (format Pi Zero)", ["5 V pris sur l'abaisseur principal", "antennes 4G et GPS dans le boîtier"], fc="#fffde7")

fil([(185, 742), (185, 838)], V5, "5 V", decal=(26, 0))
fil([(495, 742), (495, 790), (860, 790), (860, 838)], V5, "5 V, jusqu'à 5 A", ou=0.5)
fil([(860, 790), (1244, 790), (1244, 1240), (1130, 1240)], V5)
fil([(420, 838), (420, 742)], SIG, "EN", decal=(-20, 0))
fil([(560, 838), (560, 812), (730, 812), (730, 742)], SIG, "EN", ou=0.92, decal=(-20, 0))
fil([(600, 838), (600, 824), (1040, 824), (1040, 742)], SIG, "pas, sens, marche, 3,3 V", ou=0.58, decal=(0, 0))
fil([(620, 1000), (690, 1000)], USB, "USB", decal=(0, -13))
fil([(150, 1154), (150, 1196)], SIG, "I²C", decal=(26, 0))
fil([(940, 1154), (940, 1196)], USB, "USB", decal=(26, 0))

# ---------------------------------------------------------------- hors du boîtier
zone(1334, 1726, "Sur la tête, hors du boîtier", "#eceff1")
bloc(40, 1400, 215, 104, "Capteur d'origine", ["effet Hall, sous le plateau", "5 V · masse · sortie", "aimant dans le pied"], taille=11.3)
bloc(285, 1400, 215, 104, "Contacts et bouton", ["« fermée », « ouverte »", "bouton « fait »", "chacun vers la masse"], taille=11.3)
bloc(530, 1400, 215, 104, "Servomoteur", ["cage de capture", "6 V · masse · signal"], taille=11.3)
bloc(775, 1400, 215, 104, "Récepteur de tags", ["carte du portatif", "au dos du mât ; antenne", "plate par un coaxial"], taille=11.3)
bloc(1020, 1400, 215, 104, "Motoréducteur", ["NEMA 17, 26,85:1", "noir A+ · vert A-", "rouge B+ · bleu B-"], taille=11.3)
bloc(40, 1600, 480, 92, "Quatre caméras de la barre", ["4 nappes de 500 mm, 22 broches au pas de 0,5", "2 grand champ, 2 longue focale"])
bloc(550, 1600, 300, 92, "Caméra d'appât", ["sous la traverse", "câble HDMI fin, 1,5 à 2 m"])
bloc(880, 1600, 370, 92, "Caméra de veille", ["grand angle sous dôme, au sommet", "câble USB de 2 m"])

fil([(60, 1154), (60, 1172), (30, 1172), (30, 1384), (148, 1384), (148, 1400)], SIG, "3 fils", ou=0.42, decal=(30, 0))
fil([(380, 1154), (380, 1400)], SIG, "4 fils + masse", ou=0.55, decal=(62, 0))
fil([(590, 1154), (590, 1400)], SIG, "signal", ou=0.5, decal=(-34, 0))
fil([(675, 742), (675, 1400)], V6, "6 V", ou=0.8, decal=(26, 0))
fil([(785, 1154), (785, 1400)], USB, "USB-C", ou=0.55, decal=(36, 0))
fil([(1200, 742), (1200, 770), (1262, 770), (1262, 1362), (1128, 1362), (1128, 1400)], V12, "4 fils du moteur", ou=0.9, decal=(-10, -13))
fil([(760, 1154), (760, 1558), (280, 1558), (280, 1600)], CAM, "4 nappes de 22 broches", ou=0.75, decal=(0, -13))
fil([(1150, 1154), (1150, 1330), (1005, 1330), (1005, 1575), (700, 1575), (700, 1600)], CAM, "HDMI", ou=0.8, decal=(0, -13))
fil([(1190, 1154), (1190, 1346), (1250, 1346), (1250, 1575), (1065, 1575), (1065, 1600)], USB, "USB", ou=0.86, decal=(0, -13))

# ---------------------------------------------------------------- légende
y = 1762
for i, (c, t) in enumerate(((V12, "12 V"), (V5, "5 V"), (V6, "6 V"), (SIG, "signaux 3,3 V"), (USB, "USB"), (CAM, "caméras"))):
    x = 60 + i * 200
    ax.plot([x, x + 46], [y, y], color=c, lw=4)
    ax.text(x + 56, y, t, fontsize=12.5, color=ENCRE, va="center")
for i, t in enumerate((
        "Les masses sont communes et ne sont pas dessinées.",
        "Fusibles à lame : F1 entrée, F2 moteur, F3 servomoteur, F4 superviseur ; 15 A à la batterie, 7,5 A au départ de ligne.",
        "Le Pico reste alimenté jour et nuit : il coupe et rétablit le 5 V du Raspberry Pi 5 (arrêt de nuit, chien de garde).",
        "Au repos les deux transistors ne conduisent pas : les abaisseurs marchent même si le Pico est absent.")):
    ax.text(60, 1800 + i * 24, t, fontsize=11.8, color=ENCRE, va="center")

os.makedirs(SORTIE, exist_ok=True)
fig.savefig(os.path.join(SORTIE, "cablage.png"), dpi=100)
fig.savefig(os.path.join(SORTIE, "cablage.svg"))
print("écrit", os.path.join(SORTIE, "cablage.png"))
