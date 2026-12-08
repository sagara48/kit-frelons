"""Cotes de la balise d'appât, en millimètres.

Repère : origine au sol dans l'axe du longeron ; Z vers le haut ; X vers l'avant (le sud : là où regarde le panneau et où
se tient le pot) ; Y vers la gauche de la balise (l'est). Tout ce qui est marqué « à vérifier » se mesure à la réception
de la pièce du commerce, avant d'imprimer.
"""
from math import cos, radians, sin, tan

# --- longeron : tube carré d'aluminium 20 x 20 x 1,5, sanglé au piquet par deux colliers à vis ---
LONG_C, LONG_E = 20.0, 1.5
Z_LONG_BAS, L_LONG = 1040.0, 800.0             # 120 mm de plus qu'au premier dessin : la place du pivot de la lunette, sous l'œil
Z_LONG_HAUT = Z_LONG_BAS + L_LONG
JEU_FOURREAU = 0.35            # jeu d'un fourreau imprimé autour du tube
FOUR_E = 4.0                   # épaisseur des parois d'un fourreau
CONSOLE_L = 40.0               # largeur (en Y) des deux consoles, imprimées couchées sur le flanc

# --- pot à mèche : pot à miel de 500 g à couvercle TO 82 (à vérifier sur le pot réel) ---
X_POT = 140.0
POT_D, POT_H = 88.0, 113.0     # diamètre du corps, hauteur couvercle compris
COUV_D, COUV_H = 85.0, 12.0
Z_APPAT = 1200.0               # dessus du plateau de pose : là où le frelon se pose
PLATEAU_D, PLATEAU_E = 150.0, 3.0
TROU_MECHE = 34.0
Z_COUV = Z_APPAT - PLATEAU_E   # dessus du couvercle
Z_POT_BAS = Z_COUV - POT_H
COUPELLE_H, COUPELLE_E = 28.0, 2.4

# --- tête : boîtier de l'électronique, caméra d'appât vers le bas ---
H_CAMERA = 285.0               # de l'objectif au plateau de pose
BOIT_E = 3.0
Z_BOIT_BAS = Z_APPAT + H_CAMERA - BOIT_E     # dessous du boîtier
BOIT_X0, BOIT_X1 = 16.0, 214.0
BOIT_Y = 48.0                  # demi-largeur extérieure
BOIT_H = 42.0                  # hauteur du bac
Z_BOIT_HAUT = Z_BOIT_BAS + BOIT_H
COUV_E = 3.0
FENETRE_D, VERRE_D, VERRE_E = 8.6, 20.0, 1.5      # trou où entre l'objectif (Ø 8), verre de protection collé dehors

# carte ESP32-S3 + SIM7670G (Waveshare) : 110 x 30,5, avec son support d'accu au dos (à vérifier : épaisseur, trous)
CARTE = (110.0, 30.5, 26.0)
CARTE_X0, CARTE_Y0 = 32.0, -44.0
# support de deux accus 18650 en parallèle (à vérifier)
ACCUS = (78.0, 41.0, 20.0)
ACCUS_X0, ACCUS_Y0 = 32.0, -2.0
# convertisseur 5 V à coupure vraie (Pololu U3V70F5 : 15,2 x 40,6)
CONV = (40.6, 15.2, 6.0)
CONV_X0, CONV_Y0 = 150.0, 20.0

# --- panneau solaire 5,5 V 6 W (Waveshare 24166) : 225 x 195 x 17,6, verre et cadre d'aluminium ---
PAN_L, PAN_W, PAN_E = 225.0, 195.0, 17.6
PAN_PENTE = 30.0
PAN_X_BAS = 226.0                               # arête basse du dessous du panneau, au sud : l'eau tombe au-delà du plateau de pose
PAN_Z_BAS = Z_BOIT_HAUT + COUV_E + 14.0
PAN_X_HAUT = PAN_X_BAS - PAN_L * cos(radians(PAN_PENTE))
PAN_Z_HAUT = PAN_Z_BAS + PAN_L * sin(radians(PAN_PENTE))

# --- œil : Raspberry Pi Zero 2 W et caméra IMX219 à objectif de 200°, sous un dôme, au sommet du longeron ---
OEIL_D = 66.0
Z_OEIL_BAS = Z_LONG_HAUT - 32.0                 # le corps coiffe le haut du tube sur 32 mm
Z_OEIL_PONT = Z_LONG_HAUT + 94.0                # dessus du corps : plan de pose du dôme
PLATINE_E = 3.0
SAILLIE_OBJECTIF = 6.0                           # le sommet de l'objectif dépasse le plan de pose du dôme : il voit l'horizon
DOME_D, DOME_COL, DOME_E = 50.0, 60.0, 2.0      # diamètre extérieur, collerette, épaisseur (à vérifier)
PI_ZERO = (30.0, 5.5, 65.0)
CAM_OEIL = (25.0, 24.0)                         # carte de la caméra ; trous au pas de 21 x 12,5 (à vérifier)
H_OBJECTIF = 18.0                               # de la carte au sommet de l'objectif (à vérifier)
CUV_PROF = H_OBJECTIF - SAILLIE_OBJECTIF + 1.6 + 3.5   # du plan de pose au fond de la cuvette (carte de 1,6 sur plots de 3,5)

INSERT_M3, INSERT_M4 = 4.0, 5.6                 # perçage d'un insert à chaud
M3, M4 = 3.4, 4.5                               # trous de passage

# vis du boîtier sur la console : dans le couloir entre la carte et les accus
VIS_BOIT_X, VIS_BOIT_Y = (45.0, 100.0), -7.75
BRAS_E = 8.0                   # épaisseur des bras des consoles
BRAS_TETE_X1, BRAS_POT_X1 = 116.0, X_POT + 32.0
FOUR_H = 60.0                  # hauteur d'un fourreau
Z_BRAS_POT = Z_POT_BAS - COUPELLE_E             # dessus du bras qui porte la coupelle
VIS_COUPELLE_X = (X_POT - 26.0, X_POT + 26.0)
X_POTEAU, D_POTEAU = -48.0, 60.0                # piquet de clôture, pour mémoire (non fourni)

# --- lunette : caméra HQ et objectif de 8 mm sur un pivot autour du longeron, entre le mors du panneau et l'œil ---
# Hauteurs comptées depuis Z_PIV, le dessous du manchon (3,5 mm au-dessus du mors du panneau).
Z_PIV = Z_LONG_HAUT - 150.0
PIV_PLAT_E = 4.0                                # platine du manchon : elle porte le moteur, par-dessous
PIV_D = 35.0                                    # portée des deux roulements 6807-2RS (61807-2RS), 35 x 47 x 7 (à ajuster à l'impression)
ROUL_D, ROUL_L = 47.0, 7.0
Z_ROUL_BAS, Z_ROUL_HAUT = Z_PIV + 12.5, Z_PIV + 32.0     # dessous de chaque roulement
Z_PIV_HAUT = Z_PIV + 52.0                       # dessus du manchon
Z_JONC = Z_PIV + 39.4                           # gorge du circlips extérieur de 35 (DIN 471 : fond de 33, largeur 1,6)
COUR_DENTS, POULIE_DENTS, COURROIE_MM = 88, 20, 200.0    # couronne GT2 imprimée, poulie du moteur, courroie fermée de 6 mm
Z_COUR_BAS = Z_PIV + 11.5                       # dessous de la couronne : 4,5 mm au-dessus des têtes de vis du moteur
Z_DENTS = (Z_PIV + 12.5, Z_PIV + 20.5)          # bande dentée, face à la denture d'une poulie montée moyeu en bas
COUR_D = 60.0
Z_PLAT_HAUT = Z_PIV + 41.0                      # dessus de la couronne et de ses deux bras
BRAS_PIV_E = 5.0
R_BRAS = 58.0                                   # bout arrondi du bras de la caméra
LUN_CHAMP = (43.0, 33.0)                        # champ de l'objectif de 8 mm sur la caméra HQ, en degrés (largeur, hauteur)
LUN_SITE = 18.0                                 # l'axe vise 18° au-dessus de l'horizon : champ de 1,5° à 34,5° avec l'objectif de 8 mm
LUN_XC, LUN_ZC = 42.0, Z_PIV + 66.0             # centre de la face avant de la carte, lunette tournée vers +X
CAM_HQ, CAM_HQ_PAS, CAM_HQ_PROF = 38.0, 30.0, 42.0       # carte de la caméra HQ, pas de ses trous, de la carte au bout de l'objectif (à vérifier)
OBJ_D = 30.0                                    # objectif CS de 8 mm (à vérifier ; le capot accepte jusqu'à Ø 36)
JOUE_Y = (20.5, 28.5)                           # les deux joues du berceau, de part et d'autre de la caméra
PI_LUN_Z = Z_PLAT_HAUT + 23.0                   # centre du Raspberry Pi de la lunette, debout sur l'autre bras
MOT_C, MOT_H, MOT_ARBRE = 42.3, 20.0, 20.0      # moteur pas à pas NEMA 17 plat (17HS08-1004S) : sous la platine, au nord
MOT_ENTRAXE = 31.0
MOT_COURSE = 6.0                                # lumières de tension de la courroie
CAPOT_R, CAPOT_E = 64.0, 2.2
Z_CAPOT_BAS, Z_TOIT, TOIT_E = Z_PIV + 14.0, Z_PIV + 97.0, 2.4   # bas de la jupe (elle couvre la courroie), dessous et épaisseur du toit
Z_LARMIER = Z_PIV + 105.0                       # dessus du rebord collé sur le toit, autour du longeron
Z_CHAPEAU = Z_PIV + 107.0                       # dessous du chapeau fixe, serré sur le longeron : il coiffe le rebord
CHAPEAU_D, CHAPEAU_H = 56.0, 10.0
Z_TROU_LUN = Z_PIV + 75.0                       # trou de Ø 6 dans la face nord du tube : sortie des deux fils de la lunette, sous le capot

# --- porte de vitesse : le même œil sur un tube d'un mètre, enfilé sur un fer rond planté dans le sol ---
PORTE_TUBE = 1000.0
PORTE_Z0 = 60.0                                 # bas du tube au-dessus du sol
FER_D, FER_HORS_SOL = 12.0, 400.0               # fer à béton de 12 long de 800, enfoncé de 400 (non fourni)
BATT = (140.0, 70.0, 18.0)                      # batterie USB de 10 000 mAh (à vérifier : elles varient)
Z_BATT = 520.0                                  # dessous de la batterie
