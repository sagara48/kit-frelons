"""Station de rucher : toutes les cotes en un seul endroit (millimètres, degrés, grammes).

Repère : origine au sol sur l'axe de rotation ; Z vers le haut ; X vers l'avant (là où regarde la barre) ; Y vers la
gauche. Changer une valeur ici puis relancer `python3 station.py` : pièces, plans et nomenclature suivent.
Les cotes marquées « À VÉRIFIER » viennent de pièces du commerce dont je n'ai pas le plan : les mesurer à la réception.
"""
from math import pi, sqrt

# ---------- matières ----------
CP = 18.0             # contreplaqué bouleau filmé : toutes les plaques usinées sortent du même panneau
PC = 3.0              # polycarbonate du plafond de la cage
RHO = dict(asa=1.07e-3, cp=0.70e-3, alu=2.70e-3, acier=7.85e-3, pc=1.20e-3)   # g/mm3
REMPLISSAGE = 0.45    # pièces imprimées : 4 parois + 25 % de remplissage, soit environ 45 % de la masse pleine

# ---------- profilé du commerce : 30 x 30, rainure de 6 mm ----------
PROFIL = 30.0
RAINURE = 6.0
PROFIL_G_PAR_MM = 0.9         # g/mm (à lire sur la fiche du profilé acheté)
L_MAT = 879.0                 # mât : du plateau de tête au plateau d'appât
L_BARRE = 1000.0              # barre des caméras (une longueur du commerce, sans coupe)
L_POTEAU = 340.0              # deux poteaux du portique
L_TRAVERSE = 300.0            # traverse du portique, entre les poteaux
L_POTELET = 84.0              # potelet de l'antenne (chute du mât)
EQUERRE = 28.0                # équerre de série 30 : ailes de 28 mm, trou à 14 mm de l'angle  (À VÉRIFIER)

# ---------- niveaux (Z) ----------
Z_PIED_DESSUS = 150.0         # dessus du pied (réglable par les trois pieds filetés)

# ---------- axe fixe : tube d'acier fileté 1"1/4 vissé dans une bride de sol, deux roulements 6810 ----------
TUBE_D = 42.4                 # tube « 33/42 » (1"1/4), série moyenne : épaisseur 3,2
TUBE_DI = 36.0
BRIDE_D = 100.0               # bride de sol ronde à 4 trous  (À VÉRIFIER : 92 à 106 mm selon les marques)
BRIDE_E = 6.0                 # épaisseur de son disque       (À VÉRIFIER)
BOSSAGE_D = 58.0              # son bossage taraudé           (À VÉRIFIER)
BOSSAGE_H = 20.0              # hauteur du bossage au-dessus du disque (À VÉRIFIER : règle la hauteur de la bague basse)
BRIDE_PCD = 76.0              # cercle de ses 4 trous         (À VÉRIFIER : percer d'après la pièce)
ROULEMENT = (50.0, 65.0, 7.0) # roulement 6810-2RS (61810) : alésage, diamètre extérieur, largeur
ALESAGE_TUBE = TUBE_D + 0.4   # alésage des bagues et de la poulie enfilées sur le tube (à ajuster au tube reçu)
Z_BOSSAGE = Z_PIED_DESSUS + BRIDE_E + BOSSAGE_H   # 176 : dessus du bossage, où se pose la bague basse
Z_TETE_DESSOUS = Z_PIED_DESSUS + 35.0             # 185 : dessous du plateau de tête, et du roulement bas
Z_TETE_DESSUS = Z_TETE_DESSOUS + CP               # 203 : pied du mât
Z_BARRE = 370.0               # axe de la barre
Z_BARRE_DESSUS = Z_BARRE + PROFIL / 2             # 385
Z_BOITIER = Z_BARRE_DESSUS + 5.0                  # 390 : dessous du boîtier d'électronique
Z_PLATEAU_HAUT = Z_BARRE - PROFIL / 2 - CP        # 337 : dessous du plateau haut (la barre est posée dessus) et du roulement haut
Z_TUBE_HAUT = Z_BARRE - PROFIL / 2 - 3.0          # 352 : sommet du tube, 3 mm sous la barre (le recouper si besoin)
Z_APPAT = Z_TETE_DESSUS + L_MAT + CP              # 1100 : dessus du plateau d'appât
H_APPAT = 85.0                # le plan d'appât est 85 mm au-dessus du plateau (hauteur du distributeur, À VÉRIFIER)
Z_PLAN_APPAT = Z_APPAT + H_APPAT                  # 1185 : là où se pose le frelon
Z_TRAVERSE = Z_APPAT + L_POTEAU - PROFIL / 2      # 1425 : axe de la traverse
Z_TRAVERSE_DESSOUS = Z_TRAVERSE - PROFIL / 2      # 1410
Z_TRAVERSE_DESSUS = Z_TRAVERSE + PROFIL / 2       # 1440

# ---------- plan ----------
X_MAT = -55.0                 # axe du mât (derrière l'axe de rotation)
X_BARRE = X_MAT + PROFIL      # -25 : axe de la barre, contre la face avant du mât
Y_T = 450.0                   # caméras longue focale : écartement 0,90 m (réglable : elles coulissent sur la barre)
Y_G = 250.0                   # caméras grand champ : écartement 0,50 m
Y_POTEAU = 165.0              # poteaux du portique
SITE_T = 8.0                  # inclinaison des longues focales
SITE_G = 25.0                 # inclinaison des grands champs

# ---------- pied et tête ----------
PIED_R_DISQUE = 165.0
PIED_R_PATTE = 470.0          # bout des pattes
PIED_R_VERIN = 430.0          # pieds filetés M10 de mise à niveau
PIED_R_PIQUET = 370.0
AZIMUTS_PATTES = (90.0, 210.0, 330.0)
TETE_D = 240.0
TROU_TETE = 70.2              # logement de la cage du roulement dans le plateau de tête et le plateau haut

# ---------- entraînement : motoréducteur dans la tête, courroie GT2 sur une poulie fixe ----------
MOTEUR_CARRE = 42.3
MOTEUR_L = 48.0
REDUCTEUR_D = 36.0            # (À VÉRIFIER sur le moteur reçu, comme les deux cotes suivantes)
REDUCTEUR_L = 35.0
ARBRE_D = 8.0
ARBRE_L = 20.0
REDUCTEUR_CENTRAGE_D = 22.0   # bossage de centrage sur la face du réducteur
REDUCTEUR_ENTRAXE_VIS = 28.0  # 4 vis M3 sur un cercle de 28 mm
RAPPORT_REDUCTEUR = 26.85
DENTS_FIXE = 80               # poulie fixe imprimée, serrée sur le tube
DENTS_MOTEUR = 20             # poulie du commerce, alésage 8
COURROIE_DENTS = 116          # courroie fermée GT2 de 232 mm, largeur 6 (ou 10)
PAS_GT2 = 2.0
Z_COURROIE = Z_TETE_DESSUS + 11.0      # 214 : plan médian de la courroie
Z_FACE_REDUCTEUR = Z_TETE_DESSUS + 28.0  # 231 : face d'appui du réducteur (arbre vers le bas)


def entraxe_courroie(dents=COURROIE_DENTS, z1=DENTS_FIXE, z2=DENTS_MOTEUR, pas=PAS_GT2):
    """Entraxe exact pour une courroie fermée (formule de la longueur primitive)."""
    longueur = dents * pas
    d1, d2 = z1 * pas / pi, z2 * pas / pi
    b = longueur - pi * (d1 + d2) / 2
    return (b + sqrt(b * b - 2 * (d1 - d2) ** 2)) / 4


ENTRAXE = entraxe_courroie()  # 63,1 mm : distance entre l'axe de rotation et l'arbre du moteur
X_MOTEUR = ENTRAXE            # le moteur est devant l'axe, sous le boîtier

# ---------- butées ±190° et repère d'origine ----------
BUTEE_R = 110.0               # rayon de la lumière du coulisseau dans le plateau de tête
BUTEE_LUMIERE = 8.4           # largeur de la lumière
BUTEE_COURSE = 36.0           # degrés de course libre du coulisseau (donne ±190° de course à la tête)
BUTEE_AZ_TETE = 90.0          # azimut du coulisseau sur la tête ; le doigt fixe est à l'opposé sur le pied
BUTEE_AZ_PIED = 270.0
CAPTEUR_R = 110.0             # capteur à effet Hall sous le bord du plateau de tête, aimant dans le pied

# ---------- boîtiers ----------
BOITIER = (77.0, 200.0, 150.0)      # profondeur (X), largeur (Y), hauteur (Z) : boîtier ABS 200 x 150 x 77
X_BOITIER = X_MAT + PROFIL / 2      # -40 : dos du boîtier contre la face avant du mât
BOITIER_RX = (60.0, 90.0, 160.0)    # boîtier du récepteur de tags (carte de 72 x 140 mm), au dos du mât
Z_BOITIER_RX = 900.0
Z_CASQUETTE = Z_BOITIER + BOITIER[2] + 15.0       # 555 : dessous de la casquette
CASQUETTE = (120.0, 280.0)          # profondeur (X), largeur (Y)

# ---------- caméras de la barre : carte Arducam OV9281 de 40 x 40 mm ----------
CARTE = 40.0
CARTE_ENTRAXE = 34.0          # entraxe supposé des 4 trous de la carte (À VÉRIFIER)
VITRE_D = 30.0                # verre minéral plat de montre, Ø 30 x 1,5
VITRE_E = 1.5
NACELLE = (32.0, 48.0, 48.0)  # corps : profondeur, largeur, hauteur
X_NACELLE = X_BARRE + 13.5    # -11,5 : axe de basculement des nacelles (elles débordent un peu devant la barre)
H_PIVOT = 41.0                # hauteur de l'axe de basculement au-dessus de la barre
PROF_CAPOT_T = 14.0           # rallonge du capot des longues focales (objectif de 12 mm plus long, À VÉRIFIER)
VISIERE_T = 50.0
VISIERE_G = 15.0

# ---------- plateau d'appât, portique, caméra d'appât, cage ----------
PLATEAU_APPAT_D = 370.0
DISQUE_APPAT_D = 220.0
COLONNE_R = 80.0              # trois colonnes sous le disque d'appât
DISTRIBUTEUR_D = 290.0        # distributeur à 5 compartiments (Ø 29 cm d'après les fiches)
DISTRIBUTEUR_H = 90.0         # (À VÉRIFIER)
CAGE_D = 174.0                # jupe à barreaux
CAGE_D_INT = 164.0
CAGE_H = 103.0
CAGE_COURSE = 97.0
BARREAUX = 106                # barreaux de 1,6 mm : jour de 3,4 mm (un frelon ne passe pas, un moucheron si)
PLAFOND_D = 160.0             # disque de polycarbonate
PLAFOND_Z = Z_PLAN_APPAT + 100.0
TIGE_D = 5.0                  # deux tiges inox de guidage de la jupe
TIGE_Y = 95.0
TIRANT_Y = 60.0               # deux tiges filetées M5 qui portent le plafond
SERVO = (40.0, 20.0, 40.5)    # servomoteur étanche de taille standard (longueur, largeur, hauteur)
BRAS_SERVO = CAGE_COURSE / 2  # 48,5 : la manivelle fait un demi-tour entre « ouverte » et « fermée »
BIELLETTE = 100.0
Z_AXE_SERVO = Z_PLAN_APPAT + CAGE_H - 4 + BIELLETTE + BRAS_SERVO   # 1432,5
ANTENNE = (30.0, 125.0, 97.0) # antenne plate 2,4 GHz : épaisseur, largeur, hauteur
CAMERA_APPAT_Z = Z_TRAVERSE_DESSOUS - 28.0        # 1382 : vitre de la caméra d'appât (200 mm au-dessus de l'appât)
