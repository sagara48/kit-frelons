"""Balise d'appât, sa lunette sur pivot et sa porte de vitesse : assemblage, contrôles et fichiers de fabrication.

    python3 balise.py            # contrôles, STL, STEP, bilan.json
    python3 balise.py --vite     # contrôles seulement
"""
import json
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "station", "cao"))
import cadquery as cq  # noqa: E402
from outils import W, boite, cyl, cyl_x, cyl_y, tourne  # noqa: E402

import pieces_balise as P  # noqa: E402
import pieces_lunette as L  # noqa: E402
from cotes import *  # noqa: E402,F401,F403

RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
ALU, BOIS, IMPRIME, BLANC, SOMBRE, VERRE, CARTE_V, OR, PANNEAU, BLEU = ((196, 200, 205), (158, 118, 82), (232, 228, 214), (250, 250, 248),
                                                                   (58, 62, 68), (186, 212, 222), (46, 120, 84), (214, 178, 92),
                                                                   (36, 52, 92), (60, 90, 170))
ASA = 1.07e-3            # g par mm3
REMPLISSAGE = {"console_tete": 0.42, "console_pot": 0.42, "appui_panneau": 0.5,    # pièces massives : part de matière (parois + remplissage)
               "capot_lunette": 0.95, "larmier": 1.0, "chapeau_pivot": 0.5, "douille_piquet": 1.0, "bouchon_piquet": 1.0}   # parois minces : pleines
PILOTE, PILOTE_X0, PILOTE_Y0 = (20.3, 15.2, 12.0), 150.0, -40.0     # pilote du moteur de la lunette, dans le boîtier (Pololu DRV8834)


class Element:
    def __init__(self, nom, solide, sorte, couleur, masse):
        self.nom, self.solide, self.sorte, self.couleur, self.masse = nom, solide, sorte, couleur, masse
        self.bb = solide.val().BoundingBox()


def assemble(contexte=True, lunette=True, azimut=0.0, moteur=True):
    """La balise. lunette : avec la lunette sur son pivot, tournée de `azimut` degrés depuis le sud ; moteur : pivot motorisé."""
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
    if lunette:
        tube = tube.cut(cyl_x(6.0, -LONG_C / 2 - 1, 0, 0, Z_TROU_LUN))                            # sortie des deux fils de la lunette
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
    ajoute_oeil(ajoute)
    if lunette:
        tr = (lambda x: tourne(x, azimut)) if azimut else (lambda x: x)
        for f in L.IMPRIMEES_LUNETTE:
            ajoute(f.__name__, tr(f()) if f.__name__ in L.TOURNANTES else f(), "imp", IMPRIME)
        for i, r in enumerate(L.roulements()):
            ajoute(f"roulement_{i + 1}", r, "com", ALU, 29)
        ajoute("camera_lunette", tr(L.camera_lunette()), "com", SOMBRE, 30 + 53)       # caméra HQ et objectif de 8 mm (masses à vérifier)
        ajoute("raspberry_lunette", tr(L.raspberry_lunette()), "com", CARTE_V, 11)
        if moteur:
            ajoute("moteur", L.moteur(), "com", SOMBRE, 140)
            ajoute("poulie_moteur", L.poulie_moteur(), "com", ALU, 6)
            ajoute("pilote_moteur", boite(PILOTE_X0, PILOTE_X0 + PILOTE[0], PILOTE_Y0, PILOTE_Y0 + PILOTE[1], zf + 1, zf + 1 + PILOTE[2]), "com", BLEU, 3)
            if contexte:
                ajoute("courroie", L.courroie(), "ctx", SOMBRE, 0)
    if contexte:
        ajoute("piquet", cyl(D_POTEAU, 940, Z_BOIT_HAUT + 30, X_POTEAU), "ctx", BOIS, 0)
    return el


def ajoute_oeil(ajoute, dz=0.0):
    """Ce qui se loge dans l'œil : Raspberry Pi, caméra de 200°, dôme. dz : décalage en hauteur (la porte de vitesse)."""
    zp = P.Z_OEIL_FOND + 2
    pi = boite(-PI_ZERO[0] / 2, PI_ZERO[0] / 2, P.PI_Y - 0.7, P.PI_Y + 0.7, zp, zp + PI_ZERO[2])
    pi = pi.union(boite(-12.5, 12.5, P.PI_Y - 0.7 - 3.2, P.PI_Y - 0.7, zp + 6, zp + PI_ZERO[2] - 4))
    ajoute("raspberry", pi.translate((0, 0, dz)), "com", CARTE_V, 11)
    zc = P.Z_CUV_FOND + 3.5
    cam = boite(-CAM_OEIL[0] / 2, CAM_OEIL[0] / 2, -CAM_OEIL[1] / 2, CAM_OEIL[1] / 2, zc, zc + 1.6).union(cyl(14.0, zc + 1.6, zc + H_OBJECTIF))
    ajoute("camera_oeil", cam.translate((0, 0, dz)), "com", SOMBRE, 6)
    zd = Z_OEIL_PONT
    dome = cyl(DOME_COL, zd, zd + DOME_E).union(W().sphere(DOME_D / 2).translate((0, 0, zd + DOME_E)).cut(boite(-40, 40, -40, 40, zd - 40, zd + DOME_E)))
    dome = dome.cut(W().sphere(DOME_D / 2 - DOME_E).translate((0, 0, zd + DOME_E))).cut(cyl(DOME_D - 2 * DOME_E, zd - 1, zd + DOME_E + 0.1))
    ajoute("dome", dome.translate((0, 0, dz)), "com", VERRE, 9)


def assemble_porte(contexte=True):
    """La porte de vitesse, dans son propre repère (sol en z = 0) : le même œil sur un tube d'un mètre."""
    el = []

    def ajoute(nom, sol, sorte, couleur, masse=None):
        if masse is None:
            masse = sol.val().Volume() * ASA * REMPLISSAGE.get(nom, 0.72)
        el.append(Element(nom, sol, sorte, couleur, masse))

    dz = L.PORTE_DZ
    for f in (P.corps_oeil, P.cuvette_oeil, P.bague_dome):
        ajoute(f.__name__, f().translate((0, 0, dz)), "imp", IMPRIME)
    for f in L.IMPRIMEES_PORTE:
        ajoute(f.__name__, f(), "imp", IMPRIME)
    tube = boite(-LONG_C / 2, LONG_C / 2, -LONG_C / 2, LONG_C / 2, PORTE_Z0, L.PORTE_Z1)
    tube = tube.cut(boite(-LONG_C / 2 + LONG_E, LONG_C / 2 - LONG_E, -LONG_C / 2 + LONG_E, LONG_C / 2 - LONG_E, PORTE_Z0 - 1, L.PORTE_Z1 + 1))
    tube = tube.cut(cyl_y(M4, -LONG_C / 2 - 1, LONG_C / 2 + 1, 0, L.Z_GOUPILLE))                   # vis qui goupille le bouchon
    tube = tube.cut(cyl_x(9.0, 0, LONG_C / 2 + 1, 0, L.Z_TROU_PORTE))                              # le câble de la batterie entre dans le tube
    ajoute("tube", tube, "com", ALU, tube.val().Volume() * 2.7e-3)
    ajoute("batterie", boite(P.EXT + 1.5, P.EXT + 1.5 + BATT[2], -BATT[1] / 2, BATT[1] / 2, Z_BATT, Z_BATT + BATT[0]), "com", SOMBRE, 220)
    ajoute_oeil(ajoute, dz)
    if contexte:
        ajoute("fer_rond", cyl(FER_D, FER_HORS_SOL - 800, FER_HORS_SOL), "ctx", SOMBRE, 0)
    return el


TOUR = tuple(a for a in range(-170, 171, 20))        # la butée laisse ±174° à la lunette


def collisions_tour(el, azimuts=TOUR):
    """La lunette parcourt sa course : à chaque position, ce qui tourne ne doit rien toucher de ce qui est fixe."""
    fixes = [e for e in el if e.nom not in L.TOURNANTES and e.sorte != "ctx"]
    tournants = [e for e in el if e.nom in L.TOURNANTES]
    trouve = []
    for az in azimuts:
        for e in tournants:
            a = Element(e.nom, tourne(e.solide, az), e.sorte, e.couleur, e.masse)
            trouve += [(az,) + c for c in collisions([a] + fixes) if a.nom in c[:2]]
    return trouve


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
    "couronne_lunette": ((1, 0, 0), 180), "capot_lunette": ((1, 0, 0), 180), "chapeau_pivot": ((1, 0, 0), 180),
}
POSE_TEXTE = {
    "console_tete": "couchée sur un flanc", "console_pot": "couchée sur un flanc", "appui_panneau": "couché sur un flanc",
    "mors_panneau": "couché sur un flanc", "plateau_pose": "dessus contre le plateau (surface lisse), jupe en l'air",
    "bague_dome": "retournée, logement de la collerette en l'air", "boitier": "fond sur le plateau", "couvercle": "dessous sur le plateau, crochets en l'air",
    "coupelle_pot": "fond sur le plateau", "corps_oeil": "debout, fourreau en bas", "cuvette_oeil": "fond sur le plateau",
    "manchon_pivot": "debout, platine sur le plateau", "couronne_lunette": "retournée, bras sur le plateau", "berceau_lunette": "semelle sur le plateau",
    "porte_pi": "semelle sur le plateau", "capot_lunette": "retourné, toit sur le plateau", "larmier": "à plat", "chapeau_pivot": "retourné, jupe en l'air",
    "douille_piquet": "collerette sur le plateau", "bouchon_piquet": "debout", "berceau_batterie": "debout, tablette sur le plateau",
}


def pose(nom, s):
    if nom in POSE:
        axe, ang = POSE[nom]
        s = tourne(s, ang, axe)
    bb = s.val().BoundingBox()
    return s.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -bb.zmin))


NOMS_LUNETTE = tuple(f.__name__ for f in L.IMPRIMEES_LUNETTE) + ("roulement_1", "roulement_2", "camera_lunette", "raspberry_lunette", "moteur", "poulie_moteur", "pilote_moteur")
AU_VENT = ("panneau", "boitier", "pot", "plateau_pose", "corps_oeil", "longeron", "capot_lunette")


def masse_imprimee(nom, solide):
    return solide.val().Volume() * ASA * REMPLISSAGE.get(nom, 0.72)


def fiche(e):
    return {"volume_cm3": round(e.solide.val().Volume() / 1000, 1), "masse_g": round(e.masse),
            "encombrement_mm": [round(e.bb.xmax - e.bb.xmin), round(e.bb.ymax - e.bb.ymin), round(e.bb.zmax - e.bb.zmin)]}


def rayons_arretes(ouverture=13.0, portee=70.0):
    """Lancer de rayons : parmi les rayons du bord du champ de la lunette, partis du centre et du bord de sa lentille frontale
    (rayon `ouverture`), combien rencontrent le capot. Doit valoir zéro : c'est ce qui fixe la longueur de la visière."""
    capot = L.capot_lunette().val()
    s, c = sin(radians(LUN_SITE)), cos(radians(LUN_SITE))
    arretes = 0
    for py in (-ouverture, 0.0, ouverture):
        for pz in (-ouverture, 0.0, ouverture):
            if py * py + pz * pz > ouverture * ouverture + 1e-6:
                continue
            o = (LUN_XC + CAM_HQ_PROF * c - pz * s, py, LUN_ZC + CAM_HQ_PROF * s + pz * c)        # point de la lentille frontale
            for ah in (-LUN_CHAMP[0] / 2, 0.0, LUN_CHAMP[0] / 2):
                for av in (-LUN_CHAMP[1] / 2, 0.0, LUN_CHAMP[1] / 2):
                    dx, dy, dz = 1.0, tan(radians(ah)), tan(radians(av))                              # dans le repère de la caméra
                    n = (dx * dx + dy * dy + dz * dz) ** 0.5
                    d = ((dx * c - dz * s) / n, dy / n, (dx * s + dz * c) / n)
                    t = 0.5
                    while t < portee:
                        if capot.isInside(cq.Vector(o[0] + d[0] * t, o[1] + d[1] * t, o[2] + d[2] * t), 1e-6):
                            arretes += 1
                            break
                        t += 1.0
    return arretes


def bilan(el):
    imp = [e for e in el if e.sorte == "imp"]
    com = [e for e in el if e.sorte == "com"]
    lun = [e for e in el if e.nom in NOMS_LUNETTE]
    m_imp, m_com = sum(e.masse for e in imp), sum(e.masse for e in com)
    # vent : surface de face (vue du sud) par les boîtes englobantes, coefficient 1,2 ; bras de levier : hauteur moyenne de ces surfaces
    faces = [((e.bb.ymax - e.bb.ymin) * (e.bb.zmax - e.bb.zmin) * 1e-6, (e.bb.zmin + e.bb.zmax) / 2000) for e in el if e.nom in AU_VENT]
    face = sum(a for a, _ in faces)
    levier = sum(a * z for a, z in faces) / face
    vent = {}
    for kmh in (60, 100, 130):
        q = 0.5 * 1.225 * (kmh / 3.6) ** 2
        f = q * 1.2 * face
        vent[kmh] = {"poussee_N": round(f, 1), "moment_au_sol_Nm": round(f * levier, 1)}
    sans_ctx = [e for e in el if e.sorte != "ctx"]
    b = {
        "pieces_imprimees": {e.nom: fiche(e) for e in imp},
        "masse_imprimee_g": round(m_imp), "masse_commerce_g": round(m_com), "masse_totale_g": round(m_imp + m_com),
        "hauteurs_mm": {"plateau_de_pose": Z_APPAT, "objectif_camera_appat": Z_BOIT_BAS + VERRE_E, "arete_haute_panneau": round(PAN_Z_HAUT + PAN_E * 0.87, 1),
                        "dessus_longeron": Z_LONG_HAUT, "objectif_oeil": Z_OEIL_PONT + SAILLIE_OBJECTIF},
        "surface_au_vent_m2": round(face, 3), "hauteur_moyenne_au_vent_m": round(levier, 2), "vent": vent,
        "collisions": collisions(sans_ctx),
    }
    if lun:
        tourne_ = [e for e in el if e.nom in L.TOURNANTES]
        b["lunette"] = {
            "masse_g": round(sum(e.masse for e in lun)), "masse_imprimee_g": round(sum(e.masse for e in lun if e.sorte == "imp")),
            "masse_qui_tourne_g": round(sum(e.masse for e in tourne_)),
            "hauteurs_mm": {"dessous_du_manchon": Z_PIV, "courroie": round(L.Z_POULIE + 11.5, 1), "dessus_des_bras": Z_PLAT_HAUT,
                            "centre_de_la_camera": LUN_ZC, "toit_du_capot": Z_TOIT + TOIT_E, "dessus_du_chapeau": Z_CHAPEAU + CHAPEAU_H,
                            "dessous_du_corps_de_l_oeil": Z_OEIL_BAS},
            "entraxe_moteur_mm": round(L.MOT_ENT, 2), "reduction": round(COUR_DENTS / POULIE_DENTS, 2),
            "degres_par_pas_entier": round(1.8 * POULIE_DENTS / COUR_DENTS, 3),
            "collisions_sur_la_course": collisions_tour(sans_ctx),
            "rayons_du_champ_arretes_par_le_capot": rayons_arretes(),
        }
    return b


def bilan_porte(el):
    imp = [e for e in el if e.sorte == "imp"]
    return {"pieces_imprimees": {e.nom: fiche(e) for e in imp}, "masse_imprimee_g": round(sum(e.masse for e in imp)),
            "masse_totale_g": round(sum(e.masse for e in el if e.sorte != "ctx")),
            "hauteurs_mm": {"bas_du_tube": PORTE_Z0, "bout_du_fer_rond": FER_HORS_SOL, "vis_du_bouchon": L.Z_GOUPILLE, "dessous_batterie": Z_BATT,
                            "trou_du_cable": L.Z_TROU_PORTE, "haut_du_tube": L.PORTE_Z1, "objectif_oeil": Z_OEIL_PONT + SAILLIE_OBJECTIF + L.PORTE_DZ},
            "collisions": collisions([e for e in el if e.sorte != "ctx"])}


def bilan_complet():
    """Balise avec sa lunette motorisée ; rappel de la balise seule ; porte de vitesse."""
    b = bilan(assemble(contexte=False))
    seule = bilan(assemble(contexte=False, lunette=False))
    b["sans_lunette"] = {k: seule[k] for k in ("masse_imprimee_g", "masse_commerce_g", "masse_totale_g", "surface_au_vent_m2", "vent", "collisions")}
    b["porte_de_vitesse"] = bilan_porte(assemble_porte(contexte=False))
    b["pose"] = POSE_TEXTE
    return b


SANS_STEP = ("couronne_lunette",)      # ses 88 dents font un fichier de 8 Mo : le STL suffit à l'impression ; lisse dans l'ensemble


def fabrique():
    el, elp = assemble(contexte=False), assemble_porte(contexte=False)
    for d in ("stl", "step"):
        os.makedirs(os.path.join(RACINE, d), exist_ok=True)
    propres = [f.__name__ for f in L.IMPRIMEES_PORTE]                # les pièces que la porte ajoute à celles de l'œil
    for e in [x for x in el if x.sorte == "imp"] + [x for x in elp if x.nom in propres]:
        s = pose(e.nom, e.solide)
        cq.exporters.export(s, os.path.join(RACINE, "stl", e.nom + ".stl"), tolerance=0.03, angularTolerance=0.15)
        if e.nom not in SANS_STEP:
            cq.exporters.export(s, os.path.join(RACINE, "step", e.nom + ".step"))
    for nom, ensemble in (("balise_assemblee", el), ("porte_assemblee", elp)):
        asm = cq.Assembly()
        for e in ensemble:
            solide = L.couronne_lunette(lisse=True) if e.nom == "couronne_lunette" else e.solide
            asm.add(solide, name=e.nom, color=cq.Color(*(c / 255 for c in e.couleur)))
        asm.save(os.path.join(RACINE, "step", nom + ".step"))
    b = bilan_complet()
    with open(os.path.join(RACINE, "bilan.json"), "w") as f:
        json.dump(b, f, ensure_ascii=False, indent=1)
    return b


if __name__ == "__main__":
    b = bilan_complet() if "--vite" in sys.argv else fabrique()
    print(json.dumps({k: v for k, v in b.items() if k != "pose"}, ensure_ascii=False, indent=1))
