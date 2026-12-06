"""Station de rucher : assemblage, vérifications et fichiers de fabrication.

    python3 station.py            tout : vérifications, STL, STEP, DXF, nomenclature, bilan
    python3 station.py --vite     assemblage et bilan seulement (sans les fichiers ni la recherche de collisions)

Les plans et les images sont faits par `plans.py`, qui relit cet assemblage.
"""
import json
import os
import sys
from math import acos, cos, hypot, pi, sin, sqrt, radians

import cadquery as cq

import pieces as P
from outils import W, boite, cyl, cyl_x, cyl_y, equerre, pol, profil, profil_y, tourne
from parametres import *

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(ICI)

# couleurs (rouge, vert, bleu) des familles de pièces, pour les images
ALU, BOIS, IMPRIME, BOITE, SOMBRE, ACIER, VERRE, BLANC = ((196, 200, 205), (158, 118, 82), (238, 236, 228), (214, 217, 220),
                                                          (64, 66, 72), (150, 156, 163), (150, 196, 222), (245, 245, 245))

# masses des pièces du commerce, en grammes (fiches des marchands quand elles existent, sinon estimation)
MASSE = dict(equerre=30, roulement_demi=190, moteur=570, poulie=12, courroie=6, boitier=450, electronique=420,
             boitier_rx=180, recepteur=130, carte_camera=28, vitre=3, servo=75, antenne=210, coaxial=70, camera_appat=40,
             camera_veille=45, pied_filete=140, piquet=450, distributeur=1700, coupelle=250, cables=350, visserie=350)


class Element:
    def __init__(self, nom, solide, sorte, groupe, couleur, masse, config, cx, plein):
        self.nom, self.solide, self.sorte, self.groupe, self.couleur = nom, solide, sorte, groupe, couleur
        self.masse, self.config, self.cx, self.plein = masse, config, cx, plein
        self.bb = solide.val().BoundingBox()


def masse_imprimee(solide):
    v = solide.val().Volume()
    return v * RHO["asa"] * (REMPLISSAGE if v > 30000 else 0.7)


def courroie():
    """Courroie GT2 fermée, dessinée comme un ruban tendu entre les deux poulies."""
    r1, r2, c = DENTS_FIXE * PAS_GT2 / (2 * pi) - 0.254, DENTS_MOTEUR * PAS_GT2 / (2 * pi) - 0.254, ENTRAXE
    b = acos((r1 - r2) / c)

    def ruban(e):
        pts = [(( r1 + e) * cos(a), (r1 + e) * sin(a)) for a in [b + (2 * pi - 2 * b) * i / 40 for i in range(41)]]
        pts += [(c + (r2 + e) * cos(a), (r2 + e) * sin(a)) for a in [-b + 2 * b * i / 16 for i in range(17)]]
        return W().polyline(pts).close().extrude(6)

    return ruban(1.4).cut(ruban(0.0).translate((0, 0, -0.1)).union(ruban(0.0).translate((0, 0, 0.1)))).translate((0, 0, Z_COURROIE - 3))


def moteur():
    x, zf = X_MOTEUR, Z_FACE_REDUCTEUR
    c = MOTEUR_CARRE / 2
    return (cyl(REDUCTEUR_D, zf, zf + REDUCTEUR_L, x, 0)
            .union(boite(x - c, x + c, -c, c, zf + REDUCTEUR_L, zf + REDUCTEUR_L + MOTEUR_L))
            .union(cyl(ARBRE_D, zf - ARBRE_L, zf, x, 0)))


def coque(x0, x1, y0, y1, z0, z1, e=3.0):
    return boite(x0, x1, y0, y1, z0, z1).cut(boite(x0 + e, x1 - e, y0 + e, y1 - e, z0 + e, z1 - e))


def assemble(config="cage", cage_fermee=False):
    """Liste des éléments de la station. config = "cage" (coupelle et cage) ou "distributeur"."""
    el = []

    def ajoute(nom, solide, sorte="commerce", groupe="tete", couleur=ALU, masse=None, cfg="commun", cx=1.2, plein=1.0):
        if cfg not in ("commun", config):
            return
        if masse is None:
            masse = masse_imprimee(solide) if sorte == "imp" else solide.val().Volume() * RHO["cp"]
        el.append(Element(nom, solide, sorte, groupe, couleur, masse, cfg, cx, plein))

    plaques = {f.__name__: f() for f in P.PLAQUES}
    imp = lambda nom, s, **k: ajoute(nom, s, "imp", couleur=IMPRIME, **k)

    # ----- partie fixe -----
    ajoute("pied", plaques["pied"].solide(), "cnc", "fixe", BOIS)
    for i, az in enumerate(AZIMUTS_PATTES):
        x, y = pol(PIED_R_VERIN, az)
        ajoute(f"pied_filete_{i+1}", cyl(10, 18, Z_PIED_DESSUS + 16, x, y).union(cyl(50, 0, 18, x, y)), groupe="fixe",
               couleur=ACIER, masse=MASSE["pied_filete"])
        x, y = pol(PIED_R_PIQUET, az)
        ajoute(f"piquet_{i+1}", cyl(12, 0, Z_PIED_DESSUS + 25, x, y), groupe="fixe", couleur=SOMBRE, masse=MASSE["piquet"])
    ajoute("roulement_fixe", cyl(ROULEMENT_DE, Z_PIED_DESSUS, Z_TETE_DESSOUS - 0.5).cut(cyl(174, Z_PIED_DESSUS - 1, Z_TETE_DESSOUS)),
           groupe="fixe", couleur=ACIER, masse=MASSE["roulement_demi"])
    ajoute("moyeu_poulie", P.moyeu_poulie(), "imp", "fixe", IMPRIME)
    ajoute("butee_poteau", P.butee_poteau(), "imp", "fixe", IMPRIME)

    # ----- tête : plateau, entraînement, butée -----
    ajoute("roulement_tete", cyl(172, Z_PIED_DESSUS + 0.5, Z_TETE_DESSOUS).cut(cyl(ROULEMENT_DI, Z_PIED_DESSUS, Z_TETE_DESSOUS + 1)),
           couleur=ACIER, masse=MASSE["roulement_demi"])
    ajoute("plateau_tete", plaques["plateau_tete"].solide(), "cnc", couleur=BOIS)
    imp("support_moteur", P.support_moteur())
    ajoute("moteur", moteur(), couleur=SOMBRE, masse=MASSE["moteur"])
    d20 = DENTS_MOTEUR * PAS_GT2 / pi - 0.6
    poulie = (cyl(d20, Z_COURROIE - 3.5, Z_COURROIE + 3.5, X_MOTEUR, 0).union(cyl(16, Z_COURROIE - 4.5, Z_COURROIE - 3.5, X_MOTEUR, 0))
              .union(cyl(16, Z_COURROIE + 3.5, Z_COURROIE + 11.5, X_MOTEUR, 0)))
    ajoute("poulie_moteur", poulie.cut(cyl(ARBRE_D, Z_COURROIE - 5, Z_COURROIE + 12, X_MOTEUR, 0)), couleur=ACIER, masse=MASSE["poulie"])
    ajoute("courroie", courroie(), couleur=SOMBRE, masse=MASSE["courroie"])
    imp("butee_coulisseau", P.butee_coulisseau())
    imp("porte_capteur", P.porte_capteur())

    # ----- mât, barre, nacelles -----
    ajoute("mat", profil(L_MAT).translate((X_MAT, 0, Z_TETE_DESSUS)), masse=L_MAT * PROFIL_G_PAR_MM, cx=2.0)
    eq = equerre()
    ajoute("equerre_mat_arriere", tourne(eq, 180).translate((X_MAT - 15, 0, Z_TETE_DESSUS)), masse=MASSE["equerre"])
    ajoute("equerre_mat_gauche", tourne(eq, 90).translate((X_MAT, 15, Z_TETE_DESSUS)), masse=MASSE["equerre"])
    ajoute("equerre_mat_droite", tourne(eq, -90).translate((X_MAT, -15, Z_TETE_DESSUS)), masse=MASSE["equerre"])
    ajoute("barre", profil_y(L_BARRE, X_BARRE, Z_BARRE), masse=L_BARRE * PROFIL_G_PAR_MM, cx=2.0)
    bas = tourne(eq, 180, (1, 0, 0))                    # aile vers +X, l'autre vers le bas
    ajoute("equerre_barre", bas.translate((X_MAT + 15, 0, Z_BARRE - 15)), masse=MASSE["equerre"])
    zp = Z_BARRE_DESSUS + H_PIVOT
    for nom, y, site, longue in (("t_gauche", Y_T, SITE_T, True), ("g_gauche", Y_G, SITE_G, False),
                                 ("g_droite", -Y_G, SITE_G, False), ("t_droite", -Y_T, SITE_T, True)):
        pos = (X_NACELLE, y, zp)
        capot = P.nacelle_capot_t() if longue else P.nacelle_capot_g()
        xv = NACELLE[0] / 2 + (PROF_CAPOT_T if longue else 0)
        imp(f"nacelle_corps_{nom}", tourne(P.nacelle_corps(), -site, (0, 1, 0)).translate(pos))
        imp(f"nacelle_capot_{nom}", tourne(capot, -site, (0, 1, 0)).translate(pos))
        ajoute(f"vitre_{nom}", tourne(cyl_x(VITRE_D, xv, xv + VITRE_E), -site, (0, 1, 0)).translate(pos), couleur=VERRE,
               masse=MASSE["vitre"] + MASSE["carte_camera"])
        imp(f"nacelle_chape_{nom}", P.nacelle_chape().translate(pos))

    # ----- boîtiers -----
    ajoute("boitier", coque(X_BOITIER, X_BOITIER + BOITIER[0], -BOITIER[1] / 2, BOITIER[1] / 2, Z_BOITIER, Z_BOITIER + BOITIER[2]),
           couleur=BOITE, masse=MASSE["boitier"] + MASSE["electronique"])
    imp("passe_cables_a", P.passe_cables_a())
    imp("passe_cables_b", P.passe_cables_b())
    imp("platine_electronique", P.platine_electronique())
    imp("support_casquette", P.support_casquette())
    ajoute("casquette", plaques["casquette"].solide(), "cnc", couleur=BLANC)
    xr = X_MAT - 15
    ajoute("boitier_rx", coque(xr - BOITIER_RX[0], xr, -BOITIER_RX[1] / 2, BOITIER_RX[1] / 2, Z_BOITIER_RX, Z_BOITIER_RX + BOITIER_RX[2]),
           couleur=BOITE, masse=MASSE["boitier_rx"] + MASSE["recepteur"] + MASSE["coaxial"])

    # ----- plateau d'appât et portique -----
    ajoute("plateau_appat", plaques["plateau_appat"].solide(), "cnc", couleur=BOIS)
    ajoute("equerre_plateau_avant", bas.translate((X_MAT + 15, 0, Z_APPAT - CP)), masse=MASSE["equerre"])
    ajoute("equerre_plateau_gauche", tourne(bas, 90).translate((X_MAT, 15, Z_APPAT - CP)), masse=MASSE["equerre"])
    ajoute("equerre_plateau_droite", tourne(bas, -90).translate((X_MAT, -15, Z_APPAT - CP)), masse=MASSE["equerre"])
    for nom, s in (("gauche", 1), ("droite", -1)):
        ajoute(f"poteau_{nom}", profil(L_POTEAU).translate((0, s * Y_POTEAU, Z_APPAT)), masse=L_POTEAU * PROFIL_G_PAR_MM, cx=2.0)
        ajoute(f"equerre_poteau_{nom}_avant", eq.translate((15, s * Y_POTEAU, Z_APPAT)), masse=MASSE["equerre"])
        ajoute(f"equerre_poteau_{nom}_arriere", tourne(eq, 180).translate((-15, s * Y_POTEAU, Z_APPAT)), masse=MASSE["equerre"])
    ajoute("traverse", profil_y(L_TRAVERSE, 0, Z_TRAVERSE), masse=L_TRAVERSE * PROFIL_G_PAR_MM, cx=2.0)
    ajoute("potelet", profil(L_POTELET).translate((0, 0, P.Z_POTELET)), masse=L_POTELET * PROFIL_G_PAR_MM, cx=2.0)
    ajoute("equerre_potelet", tourne(eq, 90).translate((0, 15, P.Z_POTELET)), masse=MASSE["equerre"])
    imp("gousset_portique_gauche", P.gousset_portique(1), plein=0.05)      # plaqués sur des profilés déjà comptés au vent
    imp("gousset_portique_droite", P.gousset_portique(-1), plein=0.05)
    imp("platine_antenne", P.platine_antenne())
    za = P.Z_POTELET + 5
    ajoute("antenne", boite(45, 45 + ANTENNE[0], -ANTENNE[1] / 2, ANTENNE[1] / 2, za, za + ANTENNE[2]).union(boite(20, 45, -15, 15, za + 12, za + 52)),
           couleur=BLANC, masse=MASSE["antenne"])
    imp("boitier_veille", P.boitier_veille())
    imp("bague_dome", P.bague_dome())
    zd = P.Z_POTELET + L_POTELET + 28
    ajoute("dome", W().sphere(25).cut(boite(-30, 30, -30, 30, -30, 0)).union(cyl(60, 0, 1.5)).translate((0, 0, zd)), couleur=VERRE,
           masse=MASSE["camera_veille"])
    imp("boitier_bouton", tourne(P.boitier_bouton(), 180).translate((-15, Y_POTEAU, Z_APPAT + 150)))
    for i, z in enumerate((500, 700)):
        imp(f"attache_cable_{i+1}", tourne(P.attache_cable(), -90, (0, 1, 0)).translate((X_MAT - 15, 0, z)))

    # ----- caméra d'appât : au centre avec la cage, au-dessus du compartiment ouvert avec le distributeur -----
    yc = 0.0 if config == "cage" else -85.0
    imp("chariot_camera", P.chariot_camera().translate((0, yc, 0)))
    imp("boitier_camera", P.boitier_camera().translate((0, yc, 0)), masse=masse_imprimee(P.boitier_camera()) + MASSE["camera_appat"])
    ajoute("vitre_appat", cyl(VITRE_D, Z_TRAVERSE_DESSOUS - 32, Z_TRAVERSE_DESSOUS - 32 + VITRE_E, 0, yc), couleur=VERRE, masse=MASSE["vitre"])

    # ----- configuration « cage » : coupelle sur le disque, jupe, plafond, servomoteur -----
    for i, az in enumerate((0, 120, 240)):
        imp(f"colonne_appat_{i+1}", P.colonne_appat().translate((*pol(COLONNE_R, az), Z_APPAT)), cfg="cage")
    ajoute("disque_appat", plaques["disque_appat"].solide(), "cnc", couleur=BOIS, cfg="cage")
    ajoute("coupelle", cyl(110, Z_PLAN_APPAT, Z_PLAN_APPAT + 22).cut(cyl(104, Z_PLAN_APPAT + 2, Z_PLAN_APPAT + 23)), couleur=BLANC,
           masse=MASSE["coupelle"], cfg="cage")
    for nom, s in (("gauche", 1), ("droite", -1)):
        imp(f"pince_tige_{nom}", P.pince_tige(s), cfg="cage")
        ajoute(f"tige_{nom}", cyl(TIGE_D, Z_PLAN_APPAT - CP, Z_TRAVERSE_DESSOUS, 0, s * TIGE_Y), couleur=ACIER, masse=38, cfg="cage")
        ajoute(f"tirant_{nom}", cyl(5, PLAFOND_Z - 8, Z_TRAVERSE_DESSOUS, 0, s * TIRANT_Y), couleur=ACIER, masse=22, cfg="cage")
    ajoute("plafond_cage", plaques["plafond_cage"].solide(), "cnc", couleur=VERRE, masse=plaques["plafond_cage"].solide().val().Volume() * RHO["pc"],
           cfg="cage")
    zj = Z_PLAN_APPAT if cage_fermee else Z_PLAN_APPAT + CAGE_COURSE
    imp("jupe_cage", P.jupe_cage().translate((0, 0, zj)), cfg="cage", cx=1.2, plein=0.45)
    imp("support_servo", P.support_servo(), cfg="cage")
    ys, zs = P.LIEN_Y + 10, Z_AXE_SERVO
    servo = boite(P.SERVO_FOND_X - SERVO[2], P.SERVO_FOND_X, ys - 20, ys + 20, zs - 10, zs + 10)
    servo = servo.union(boite(P.SERVO_FOND_X - 30.5, P.SERVO_FOND_X - 28, ys - 27.5, ys + 27.5, zs - 10, zs + 10))
    servo = servo.union(cyl_x(6, P.SERVO_FOND_X - SERVO[2] - 4, P.SERVO_FOND_X - SERVO[2], P.LIEN_Y, zs))
    ajoute("servo", servo, couleur=SOMBRE, masse=MASSE["servo"], cfg="cage")
    haut = -1 if cage_fermee else 1                     # manivelle en bas : cage fermée ; en haut : cage ouverte
    xm = P.SERVO_FOND_X - SERVO[2] - 10
    imp("manivelle", (P.manivelle() if haut > 0 else tourne(P.manivelle(), 180, (1, 0, 0))).translate((xm, P.LIEN_Y, zs)), cfg="cage")
    imp("biellette", P.biellette().translate((xm - 5.5, P.LIEN_Y, zs + haut * BRAS_SERVO - BIELLETTE)), cfg="cage")

    # ----- configuration « distributeur » -----
    ajoute("distributeur", cyl(DISTRIBUTEUR_D, Z_APPAT, Z_APPAT + DISTRIBUTEUR_H), couleur=(120, 126, 136), masse=MASSE["distributeur"],
           cfg="distributeur", cx=0.8)
    for i, az in enumerate((0, 135, 225)):
        imp(f"cale_distributeur_{i+1}", tourne(P.cale_distributeur().translate((DISTRIBUTEUR_D / 2 + 0.5, 0, Z_APPAT)), az), cfg="distributeur")
    return el


# ====================================================================================================================
#  Vérifications
# ====================================================================================================================

def collisions(el, seuil=3.0):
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


def tranches(e, pas_z=2.0, maille=2.0):
    """Par tranche de hauteur, rayon mini et maxi d'un élément : ce qu'il balaie quand la tête tourne."""
    import numpy as np
    sommets, triangles = e.solide.val().tessellate(0.3)
    v = np.array([(p.x, p.y, p.z) for p in sommets])
    points = [v]
    for i, j, k in triangles:
        a, b, c = v[i], v[j], v[k]
        n = int(max(np.linalg.norm(b - a), np.linalg.norm(c - a), np.linalg.norm(c - b)) / maille)
        if n >= 2:
            u, w = np.meshgrid(np.arange(n + 1) / n, np.arange(n + 1) / n)
            ok = u + w <= 1.0
            points.append(a + u[ok][:, None] * (b - a) + w[ok][:, None] * (c - a))
    p = np.vstack(points)
    z = np.clip(p[:, 2], e.bb.zmin + 0.25, e.bb.zmax - 0.25)        # les faces du dessus et du dessous comptent pour l'intérieur
    r, iz = np.hypot(p[:, 0], p[:, 1]), np.floor(z / pas_z).astype(int)
    return {int(z): (float(r[iz == z].min()), float(r[iz == z].max())) for z in np.unique(iz)}


def balayage(el):
    """Paires (pièce fixe, pièce de la tête) qui se toucheraient à un moment de la rotation : (fixe, tête, recouvrement maxi, hauteur)."""
    haut_fixe = max(e.bb.zmax for e in el if e.groupe == "fixe")
    fixes = [(e, tranches(e)) for e in el if e.groupe == "fixe"]
    tete = [(e, tranches(e)) for e in el if e.groupe == "tete" and e.bb.zmin < haut_fixe + 2]
    trouve = []
    for f, tf in fixes:
        for t, tt in tete:
            pire = max(((min(tf[z][1], tt[z][1]) - max(tf[z][0], tt[z][0]), z * 2.0) for z in tf if z in tt), default=(-1, 0))
            if pire[0] > 0.3:
                trouve.append((f.nom, t.nom, round(pire[0], 1), pire[1]))
    return trouve


def bilan(el):
    """Masse, centre de gravité, inertie et prise au vent de la tête ; tenue au renversement de la station."""
    tete = [e for e in el if e.groupe == "tete"]
    fixe = [e for e in el if e.groupe == "fixe"]
    m_tete = sum(e.masse for e in tete) + MASSE["cables"] + MASSE["visserie"]
    m_fixe = sum(e.masse for e in fixe)
    gx = sum(e.masse * (e.bb.xmin + e.bb.xmax) / 2 for e in tete) / m_tete
    gy = sum(e.masse * (e.bb.ymin + e.bb.ymax) / 2 for e in tete) / m_tete
    gz = sum(e.masse * (e.bb.zmin + e.bb.zmax) / 2 for e in tete) / m_tete
    inertie = sum(e.masse * (((e.bb.xmin + e.bb.xmax) / 2) ** 2 + ((e.bb.ymin + e.bb.ymax) / 2) ** 2
                             + (e.bb.xlen ** 2 + e.bb.ylen ** 2) / 12) for e in tete) * 1e-9          # kg.m2
    # vent : surface au maître-couple de chaque pièce, sans compter qu'elles se masquent (pessimiste)
    sx = sum(e.bb.ylen * e.bb.zlen * e.plein * e.cx for e in tete) * 1e-6                             # m2, vent de face
    sy = sum(e.bb.xlen * e.bb.zlen * e.plein * e.cx for e in tete) * 1e-6                             # m2, vent de côté
    hx = sum(e.bb.ylen * e.bb.zlen * e.plein * e.cx * (e.bb.zmin + e.bb.zmax) / 2 for e in tete) * 1e-9 / sx
    hy = sum(e.bb.xlen * e.bb.zlen * e.plein * e.cx * (e.bb.zmin + e.bb.zmax) / 2 for e in tete) * 1e-9 / sy
    # couple autour de l'axe par vent de côté : chaque surface pousse à son abscisse x
    cz = sum(e.bb.xlen * e.bb.zlen * e.plein * e.cx * (e.bb.xmin + e.bb.xmax) / 2 for e in tete) * 1e-9  # m3
    poids = (m_tete + m_fixe) * 9.81e-3
    bras = PIED_R_VERIN / 2 * 1e-3 - hypot(gx, gy) * 1e-3 * m_tete / (m_tete + m_fixe)               # cas le plus défavorable
    rappel = poids * bras
    lignes = []
    for kmh in (40, 60, 80, 100):
        q = 0.613 * (kmh / 3.6) ** 2
        f = q * max(sx, sy)
        renv = q * max(sx * hx, sy * hy)
        lignes.append(dict(kmh=kmh, pression=round(q), effort_N=round(f), renversement_Nm=round(renv, 1),
                           couple_axe_Nm=round(abs(q * cz), 2), arrachement_N=round(max(0.0, (renv - rappel) / ((PIED_R_PIQUET + PIED_R_VERIN / 2) * 1e-3)))))
    v_bascule = sqrt(rappel / (0.613 * max(sx * hx, sy * hy))) * 3.6
    alpha = radians(60.0)                                # accélération du dossier : 60 °/s²
    return dict(masse_tete_kg=round(m_tete / 1000, 2), masse_fixe_kg=round(m_fixe / 1000, 2),
                centre_gravite_tete_mm=[round(gx), round(gy), round(gz)], inertie_kgm2=round(inertie, 3),
                couple_acceleration_Nm=round(inertie * alpha, 2), surface_face_m2=round(sx, 3), surface_cote_m2=round(sy, 3),
                hauteur_poussee_m=round(max(hx, hy), 2), couple_rappel_Nm=round(rappel, 1), vent_de_bascule_sans_piquets_kmh=round(v_bascule),
                vent=lignes, rapport_total=round(RAPPORT_REDUCTEUR * DENTS_FIXE / DENTS_MOTEUR, 2), entraxe_courroie_mm=round(ENTRAXE, 2))


# ====================================================================================================================
#  Fichiers de fabrication
# ====================================================================================================================

def a_l_origine(s):
    b = s.val().BoundingBox()
    return s.translate((-b.xmin, -b.ymin, -b.zmin))


def ecrit_dxf(plaque, chemin):
    """DXF d'une plaque : contour, perçages rangés par diamètre, lumières, et à part ce qui se perce d'après la pièce reçue."""
    import ezdxf
    doc = ezdxf.new("R2010")
    doc.units = 4
    msp = doc.modelspace()

    def couche(nom, couleur):
        if nom not in doc.layers:
            doc.layers.add(nom, color=couleur)
        return {"layer": nom}

    def trace(fil, attr):
        for a in fil.Edges():
            p0, p1 = a.startPoint(), a.endPoint()
            if a.geomType() == "LINE":
                msp.add_line((p0.x, p0.y), (p1.x, p1.y), dxfattribs=attr)
            elif a.geomType() == "CIRCLE":
                c, r = a.arcCenter(), a.radius()
                if (p0 - p1).Length < 1e-6:
                    msp.add_circle((c.x, c.y), r, dxfattribs=attr)
                    continue
                import math
                a0, a1 = math.degrees(math.atan2(p0.y - c.y, p0.x - c.x)), math.degrees(math.atan2(p1.y - c.y, p1.x - c.x))
                pm = a.positionAt(0.5)
                am = math.degrees(math.atan2(pm.y - c.y, pm.x - c.x))
                direct = ((am - a0) % 360) < ((a1 - a0) % 360)
                msp.add_arc((c.x, c.y), r, a0 if direct else a1, a1 if direct else a0, dxfattribs=attr)
            else:
                pts = [a.positionAt(i / 24) for i in range(25)]
                msp.add_lwpolyline([(p.x, p.y) for p in pts], dxfattribs=attr)

    trace(plaque.contour.faces("<Z").val().outerWire(), couche("CONTOUR", 7))
    for x, y, d, prof, _ in plaque.trous:
        nom = f"PERCAGE_D{d:g}" if prof is None else f"BORGNE_D{d:g}_PROF{prof:g}"
        msp.add_circle((x, y), d / 2, dxfattribs=couche(nom, 1 if prof is None else 5))
    for lum in plaque.lumieres:
        trace(lum.faces("<Z").val().outerWire(), couche("LUMIERE", 3))
    for x, y, d, _ in plaque.a_verifier:
        msp.add_circle((x, y), d / 2, dxfattribs=couche(f"A_VERIFIER_D{d:g}", 6))
    b = plaque.contour.val().BoundingBox()
    msp.add_text(f"{plaque.nom} - {plaque.matiere} {plaque.epaisseur:g} mm", height=8,
                 dxfattribs=couche("TEXTE", 8)).set_placement((b.xmin, b.ymin - 20))
    doc.saveas(chemin)


QUANTITES = dict(gousset_portique=2, nacelle_corps=4, nacelle_capot_g=2, nacelle_capot_t=2, nacelle_chape=4, colonne_appat=3, cale_distributeur=3,
                 pince_tige=2, attache_cable=12)


def fabrique():
    """Écrit les STL et STEP des pièces imprimées, les DXF des plaques, et rend la nomenclature des pièces à fabriquer."""
    for d in ("stl", "step", "dxf"):
        os.makedirs(os.path.join(RACINE, d), exist_ok=True)
    table = []
    for f in P.IMPRIMEES:
        s = a_l_origine(f())
        nom = f.__name__
        cq.exporters.export(s, os.path.join(RACINE, "stl", nom + ".stl"), tolerance=0.03, angularTolerance=0.2)
        if nom not in ("jupe_cage", "moyeu_poulie"):        # ces deux-là pèsent plusieurs Mo en STEP : le STL suffit
            cq.exporters.export(s, os.path.join(RACINE, "step", nom + ".step"))
        b = s.val().BoundingBox()
        table.append(dict(nom=nom, sorte="imprimée", quantite=QUANTITES.get(nom, 1), role=f.__doc__.strip().split("\n")[0],
                          dimensions=[round(b.xlen, 1), round(b.ylen, 1), round(b.zlen, 1)], volume_cm3=round(s.val().Volume() / 1000, 1),
                          masse_g=round(masse_imprimee(s))))
    for f in P.PLAQUES:
        p = f()
        ecrit_dxf(p, os.path.join(RACINE, "dxf", p.nom + ".dxf"))
        s = p.solide()
        cq.exporters.export(a_l_origine(s), os.path.join(RACINE, "step", p.nom + ".step"))
        b = s.val().BoundingBox()
        table.append(dict(nom=p.nom, sorte="usinée", quantite=1, role=f.__doc__.strip().split("\n")[0], matiere=p.matiere,
                          dimensions=[round(b.xlen, 1), round(b.ylen, 1), round(b.zlen, 1)], volume_cm3=round(s.val().Volume() / 1000, 1),
                          masse_g=round(s.val().Volume() * RHO[p.matiere]),
                          percages=[dict(x=round(x, 1), y=round(y, 1), d=d, profondeur=prof, quoi=q) for x, y, d, prof, q in p.trous],
                          a_verifier=[dict(x=round(x, 1), y=round(y, 1), d=d, quoi=q) for x, y, d, q in p.a_verifier]))
    return table


if __name__ == "__main__":
    vite = "--vite" in sys.argv
    resultat = {}
    for config in ("cage", "distributeur"):
        el = assemble(config)
        resultat[config] = bilan(el)
        b = resultat[config]
        print(f"\n=== configuration « {config} » : {len(el)} éléments ===")
        print(json.dumps(b, ensure_ascii=False, indent=1))
        if not vite:
            col = collisions(el)
            bal = balayage(el)
            resultat[config]["collisions"] = col
            resultat[config]["balayage"] = bal
            print("collisions :", col)
            print("volumes balayés qui se recoupent (fixe, tête, recouvrement en rayon, en hauteur) :", bal)
    if not vite:
        resultat["pieces"] = fabrique()
        with open(os.path.join(RACINE, "bilan.json"), "w") as f:
            json.dump(resultat, f, ensure_ascii=False, indent=1)
        print("\nfichiers écrits dans", RACINE)
