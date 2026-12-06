"""Balise d'appât : assemblage, contrôles et fichiers de fabrication.

    python3 balise.py            # contrôles, STL, STEP, bilan.json
    python3 balise.py --vite     # contrôles seulement
"""
import json
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "station", "cao"))
import cadquery as cq  # noqa: E402
from outils import W, boite, cyl, cyl_x, tourne  # noqa: E402

import pieces_balise as P  # noqa: E402
from cotes import *  # noqa: E402,F401,F403

RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
ALU, BOIS, IMPRIME, BLANC, SOMBRE, VERRE, CARTE_V, OR, PANNEAU, BLEU = ((196, 200, 205), (158, 118, 82), (232, 228, 214), (250, 250, 248),
                                                                   (58, 62, 68), (186, 212, 222), (46, 120, 84), (214, 178, 92),
                                                                   (36, 52, 92), (60, 90, 170))
ASA = 1.07e-3            # g par mm3
REMPLISSAGE = {"console_tete": 0.42, "console_pot": 0.42, "appui_panneau": 0.5}   # pièces massives : part de matière (parois + remplissage)


class Element:
    def __init__(self, nom, solide, sorte, couleur, masse):
        self.nom, self.solide, self.sorte, self.couleur, self.masse = nom, solide, sorte, couleur, masse
        self.bb = solide.val().BoundingBox()


def assemble(contexte=True):
    el = []

    def ajoute(nom, s, sorte, couleur, masse=None):
        if masse is None:
            masse = s.val().Volume() * ASA * REMPLISSAGE.get(nom, 0.72)
        el.append(Element(nom, s, sorte, couleur, masse))

    for f in P.IMPRIMEES:
        ajoute(f.__name__, f(), "imp", BLANC if f.__name__ in ("plateau_pose", "couvercle") else IMPRIME)
    # longeron : tube carré d'aluminium
    tube = boite(-LONG_C / 2, LONG_C / 2, -LONG_C / 2, LONG_C / 2, Z_LONG_BAS, Z_LONG_HAUT)
    tube = tube.cut(boite(-LONG_C / 2 + LONG_E, LONG_C / 2 - LONG_E, -LONG_C / 2 + LONG_E, LONG_C / 2 - LONG_E, Z_LONG_BAS - 1, Z_LONG_HAUT + 1))
    tube = tube.cut(cyl_x(9.0, 0, LONG_C / 2 + 1, 0, P.Z_SORTIE))                                 # sortie du câble de l'œil
    ajoute("longeron", tube, "com", ALU, tube.val().Volume() * 2.7e-3)
    # pot à mèche
    ajoute("pot", cyl(POT_D, Z_POT_BAS, Z_COUV - COUV_H + 2, X_POT), "com", VERRE, 230 + 450)
    ajoute("couvercle_pot", cyl(COUV_D, Z_COUV - COUV_H + 2.01, Z_COUV, X_POT).cut(cyl(8.0, Z_COUV - COUV_H, Z_COUV + 1, X_POT)), "com", OR, 12)
    ajoute("meche", cyl(7.5, Z_COUV - COUV_H + 2.5, Z_APPAT + 12, X_POT), "com", BLANC, 3)
    # tête
    zf = Z_BOIT_BAS + BOIT_E
    ajoute("verre", cyl(VERRE_D, Z_BOIT_BAS + 0.05, Z_BOIT_BAS + VERRE_E, X_POT), "com", VERRE, 1)
    ajoute("carte", boite(CARTE_X0, CARTE_X0 + CARTE[0], CARTE_Y0, CARTE_Y0 + CARTE[1], zf + 1, zf + 1 + CARTE[2]), "com", CARTE_V, 85 + 48)
    ajoute("camera_appat", cyl(8.0, Z_BOIT_BAS + VERRE_E + 0.3, zf + 2.6, X_POT).union(boite(X_POT - 4.2, X_POT + 4.2, -4.2, 4.2, zf + 2.6, zf + 5.5)), "com", SOMBRE, 2)
    ajoute("accus", boite(ACCUS_X0, ACCUS_X0 + ACCUS[0], ACCUS_Y0, ACCUS_Y0 + ACCUS[1], zf + 1, zf + 1 + ACCUS[2]), "com", SOMBRE, 2 * 48 + 14)
    ajoute("convertisseur", boite(CONV_X0, CONV_X0 + CONV[0], CONV_Y0, CONV_Y0 + CONV[1], zf + 1, zf + 1 + CONV[2]), "com", BLEU, 4)
    ajoute("panneau", P.panneau(), "com", PANNEAU, 455)
    # œil
    zp = P.Z_OEIL_FOND + 2
    pi = boite(-PI_ZERO[0] / 2, PI_ZERO[0] / 2, P.PI_Y - 0.7, P.PI_Y + 0.7, zp, zp + PI_ZERO[2])
    pi = pi.union(boite(-12.5, 12.5, P.PI_Y - 0.7 - 3.2, P.PI_Y - 0.7, zp + 6, zp + PI_ZERO[2] - 4))
    ajoute("raspberry", pi, "com", CARTE_V, 11)
    zc = P.Z_CUV_FOND + 3.5
    cam = boite(-CAM_OEIL[0] / 2, CAM_OEIL[0] / 2, -CAM_OEIL[1] / 2, CAM_OEIL[1] / 2, zc, zc + 1.6).union(cyl(14.0, zc + 1.6, zc + H_OBJECTIF))
    ajoute("camera_oeil", cam, "com", SOMBRE, 6)
    zd = Z_OEIL_PONT
    dome = cyl(DOME_COL, zd, zd + DOME_E).union(W().sphere(DOME_D / 2).translate((0, 0, zd + DOME_E)).cut(boite(-40, 40, -40, 40, zd - 40, zd + DOME_E)))
    dome = dome.cut(W().sphere(DOME_D / 2 - DOME_E).translate((0, 0, zd + DOME_E))).cut(cyl(DOME_D - 2 * DOME_E, zd - 1, zd + DOME_E + 0.1))
    ajoute("dome", dome, "com", VERRE, 9)
    if contexte:
        ajoute("piquet", cyl(D_POTEAU, 940, Z_BOIT_HAUT + 30, X_POTEAU), "ctx", BOIS, 0)
    return el


def collisions(el, seuil=2.0):
    """Paires d'éléments qui se pénètrent (volume commun en mm3)."""
    trouve = []
    for i, a in enumerate(el):
        for b in el[i + 1:]:
            A, B = a.bb, b.bb
            if (A.xmax < B.xmin + 0.2 or B.xmax < A.xmin + 0.2 or A.ymax < B.ymin + 0.2 or B.ymax < A.ymin + 0.2
                    or A.zmax < B.zmin + 0.2 or B.zmax < A.zmin + 0.2):
                continue
            try:
                v = a.solide.intersect(b.solide).val().Volume()
            except Exception:
                v = 0.0
            if v > seuil:
                trouve.append((a.nom, b.nom, round(v, 1)))
    return trouve


# pose sur le plateau de l'imprimante : rotation (axe, angle) qui amène la face d'appui en bas
POSE = {
    "console_tete": ((1, 0, 0), 90), "console_pot": ((1, 0, 0), 90), "appui_panneau": ((1, 0, 0), 90), "mors_panneau": ((1, 0, 0), 90),
    "plateau_pose": ((1, 0, 0), 180), "bague_dome": ((1, 0, 0), 180),
}
POSE_TEXTE = {
    "console_tete": "couchée sur un flanc", "console_pot": "couchée sur un flanc", "appui_panneau": "couché sur un flanc",
    "mors_panneau": "couché sur un flanc", "plateau_pose": "dessus contre le plateau (surface lisse), jupe en l'air",
    "bague_dome": "retournée, logement de la collerette en l'air", "boitier": "fond sur le plateau", "couvercle": "dessous sur le plateau, crochets en l'air",
    "coupelle_pot": "fond sur le plateau", "corps_oeil": "debout, fourreau en bas", "cuvette_oeil": "fond sur le plateau",
}


def pose(nom, s):
    if nom in POSE:
        axe, ang = POSE[nom]
        s = tourne(s, ang, axe)
    bb = s.val().BoundingBox()
    return s.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -bb.zmin))


def bilan(el):
    imp = [e for e in el if e.sorte == "imp"]
    com = [e for e in el if e.sorte == "com"]
    m_imp, m_com = sum(e.masse for e in imp), sum(e.masse for e in com)
    # vent : surface de face (vue du sud) et de côté, par les boîtes englobantes, coefficient 1,2
    face = sum((e.bb.ymax - e.bb.ymin) * (e.bb.zmax - e.bb.zmin) for e in el if e.nom in ("panneau", "boitier", "pot", "plateau_pose", "corps_oeil", "longeron")) * 1e-6
    vent = {}
    for kmh in (60, 100, 130):
        q = 0.5 * 1.225 * (kmh / 3.6) ** 2
        f = q * 1.2 * face
        vent[kmh] = {"poussee_N": round(f, 1), "moment_au_sol_Nm": round(f * 1.45, 1)}
    return {
        "pieces_imprimees": {e.nom: {"volume_cm3": round(e.solide.val().Volume() / 1000, 1), "masse_g": round(e.masse),
                                     "encombrement_mm": [round(e.bb.xmax - e.bb.xmin), round(e.bb.ymax - e.bb.ymin), round(e.bb.zmax - e.bb.zmin)]} for e in imp},
        "masse_imprimee_g": round(m_imp), "masse_commerce_g": round(m_com), "masse_totale_g": round(m_imp + m_com),
        "hauteurs_mm": {"plateau_de_pose": Z_APPAT, "objectif_camera_appat": Z_BOIT_BAS + VERRE_E, "dessus_longeron": Z_LONG_HAUT,
                        "objectif_oeil": Z_OEIL_PONT + SAILLIE_OBJECTIF, "arete_haute_panneau": round(PAN_Z_HAUT + PAN_E * 0.87, 1)},
        "surface_au_vent_m2": round(face, 3), "vent": vent,
        "collisions": collisions([e for e in el if e.sorte != "ctx"]),
    }


def fabrique():
    el = assemble(contexte=False)
    for d in ("stl", "step"):
        os.makedirs(os.path.join(RACINE, d), exist_ok=True)
    for e in el:
        if e.sorte != "imp":
            continue
        s = pose(e.nom, e.solide)
        cq.exporters.export(s, os.path.join(RACINE, "stl", e.nom + ".stl"), tolerance=0.03, angularTolerance=0.15)
        cq.exporters.export(s, os.path.join(RACINE, "step", e.nom + ".step"))
    asm = cq.Assembly()
    for e in el:
        asm.add(e.solide, name=e.nom, color=cq.Color(*(c / 255 for c in e.couleur)))
    asm.save(os.path.join(RACINE, "step", "balise_assemblee.step"))
    b = bilan(el)
    b["pose"] = POSE_TEXTE
    with open(os.path.join(RACINE, "bilan.json"), "w") as f:
        json.dump(b, f, ensure_ascii=False, indent=1)
    return b


if __name__ == "__main__":
    if "--vite" in sys.argv:
        b = bilan(assemble(contexte=False))
    else:
        b = fabrique()
    print(json.dumps({k: v for k, v in b.items() if k != "pose"}, ensure_ascii=False, indent=1))
