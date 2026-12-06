"""Pièces à fabriquer de la station de rucher : plaques usinées (CNC) et pièces imprimées.

Chaque fonction rend la pièce à sa place dans la station (repère de `parametres.py`), sauf les pièces répétées
(nacelles, colonnes, cales, attaches) qui sont rendues dans leur repère propre et placées par `station.py`.
"""
from math import cos, sin, radians, sqrt

from outils import W, boite, contour_gt2, cyl, cyl_x, cyl_y, lumiere_arc, pol, tourne
from parametres import *

# ====================================================================================================================
#  Plaques usinées : un contour, des perçages, des lumières ; `station.py` en tire le volume et le fichier DXF
# ====================================================================================================================


class Plaque:
    """Plaque découpée à la CNC. Les trous sont décrits un par un pour que le DXF les range par diamètre."""

    def __init__(self, nom, matiere, epaisseur, z_dessous, contour, note=""):
        self.nom, self.matiere, self.epaisseur, self.z0, self.note = nom, matiere, epaisseur, z_dessous, note
        self.contour = contour          # volume plein, posé en z = 0, épaisseur = celle de la plaque
        self.trous = []                 # (x, y, diamètre, profondeur ou None si débouchant, commentaire)
        self.lumieres = []              # volumes à enlever sur toute l'épaisseur
        self.a_verifier = []            # (x, y, diamètre, commentaire) : à percer d'après la pièce du commerce reçue

    def trou(self, x, y, d, prof=None, quoi=""):
        self.trous.append((x, y, d, prof, quoi))

    def solide(self):
        s = self.contour
        e = self.epaisseur
        for x, y, d, prof, _ in self.trous:
            s = s.cut(cyl(d, -0.1, e + 0.1, x, y) if prof is None else cyl(d, e - prof, e + 0.1, x, y))
        for lum in self.lumieres:
            s = s.cut(lum)
        return s.translate((0, 0, self.z0))


def _trous_bride(p):
    p.trou(0, 0, 30.0, quoi="passage du câble 12 V sous la bride")
    for i in range(4):
        p.a_verifier.append((*pol(BRIDE_PCD / 2, 45 + 90 * i), 7.0, "boulon M6 de la bride de sol (à percer d'après la bride)"))


def pied():
    """Pied en étoile à trois pattes : pieds filetés de mise à niveau au bout, ancres juste avant, bride de l'axe au centre."""
    s = W().circle(PIED_R_DISQUE).extrude(CP)
    r1 = PIED_R_PATTE - 35
    for az in AZIMUTS_PATTES:
        patte = (W().polyline([(40, -62), (r1, -35), (r1, 35), (40, 62)]).close().extrude(CP)
                 .union(W().center(r1, 0).circle(35).extrude(CP)))
        s = s.union(tourne(patte, az))
    p = Plaque("pied", "cp", CP, Z_PIED_DESSUS - CP, s, "Pied en étoile ; chants à saturer (époxy ou peinture)")
    _trous_bride(p)
    for az in AZIMUTS_PATTES:
        p.trou(*pol(PIED_R_VERIN, az), 12.0, quoi="douille à frapper M10 du pied fileté")
        p.trou(*pol(PIED_R_PIQUET, az), 14.0, quoi="ancre de sol")
    for t in (-32, 32):
        x, y = pol(138, BUTEE_AZ_PIED)
        p.trou(x - t * sin(radians(BUTEE_AZ_PIED)), y + t * cos(radians(BUTEE_AZ_PIED)), 5.5, quoi="vis M5 du poteau de butée")
    return p


def renfort_pied():
    """Renfort collé et boulonné sous le centre du pied : double l'épaisseur là où la bride de l'axe fait levier."""
    p = Plaque("renfort_pied", "cp", CP, Z_PIED_DESSUS - 2 * CP, W().circle(100).extrude(CP), "Renfort sous le centre du pied")
    _trous_bride(p)
    return p


def _trous_palier(p):
    p.trou(0, 0, TROU_TETE, quoi="cage du roulement (emmanchée par dessous)")
    for sx in (-1, 1):
        for sy in (-1, 1):
            p.trou(sx * 29, sy * 29, 3.0, quoi="avant-trou d'une vis à bois 4 x 16 de la cage du roulement")


def plateau_tete():
    """Plateau de tête : porte le roulement bas, le pied du mât, le moteur et la butée."""
    p = Plaque("plateau_tete", "cp", CP, Z_TETE_DESSOUS, W().circle(TETE_D / 2).extrude(CP), "Plateau de tête")
    _trous_palier(p)
    p.trou(X_MAT, 0, 8.5, quoi="vis M8 dans l'âme du mât (tête dessous)")
    for s in (-1, 1):
        p.trou(X_MAT, s * (PROFIL / 2 + 14), 9.5, 14, "insert à visser M6 : équerre latérale du mât")
        for dx in (-20, 16):
            p.trou(X_MOTEUR + dx, s * 38, 8.0, 13, "insert à visser M5 : support du moteur")
    p.trou(*pol(103, BUTEE_AZ_PIED), 5.0, quoi="passage des fils du capteur d'origine")
    p.lumieres.append(lumiere_arc(BUTEE_R, BUTEE_LUMIERE, BUTEE_AZ_TETE - BUTEE_COURSE / 2,
                                  BUTEE_AZ_TETE + BUTEE_COURSE / 2, -0.1, CP + 0.1))
    return p


def plateau_haut():
    """Plateau haut : porte le roulement haut, enserre le mât et sert d'appui à la barre des caméras."""
    s = boite(X_MAT - 33, 46, -100, 100, 0, CP)
    p = Plaque("plateau_haut", "cp", CP, Z_PLATEAU_HAUT, s, "Plateau haut, sous la barre")
    _trous_palier(p)
    for sg in (-1, 1):
        p.trou(X_BARRE, sg * 80, 5.5, quoi="vis M5 x 25 vers un écrou en T de la rainure du dessous de la barre")
        p.trou(X_MAT, sg * (PROFIL / 2 + 14), 6.5, quoi="boulon M6 de l'équerre du mât, sous le plateau")
    p.lumieres.append(boite(X_MAT - 15.2, X_MAT + 15.2, -15.2, 15.2, -0.1, CP + 0.1))      # le mât passe au travers
    return p


def plateau_appat():
    """Plateau d'appât : coiffe le mât, porte le portique et l'appât."""
    p = Plaque("plateau_appat", "cp", CP, Z_APPAT - CP, W().circle(PLATEAU_APPAT_D / 2).extrude(CP), "Plateau d'appât")
    p.trou(X_MAT, 0, 8.5, quoi="vis M8 à tête fraisée dans l'âme du mât (fraiser le dessus)")
    p.trou(X_MAT + PROFIL / 2 + 14, 0, 6.5, quoi="vis M6 fraisée : équerre avant sous le plateau")
    for s in (-1, 1):
        p.trou(X_MAT, s * (PROFIL / 2 + 14), 6.5, quoi="vis M6 fraisée : équerre latérale sous le plateau")
        p.trou(0, s * Y_POTEAU, 8.5, quoi="vis M8 dans l'âme du poteau (tête dessous)")
        for sx in (-1, 1):
            p.trou(sx * (PROFIL / 2 + 14), s * Y_POTEAU, 9.5, 14, "insert à visser M6 : équerre du poteau")
    for az in (0, 120, 240):
        p.trou(*pol(COLONNE_R, az), 5.5, quoi="vis M5 x 110 d'une colonne du disque d'appât")
    return p


def disque_appat():
    """Disque sur lequel se pose la coupelle d'appât ; la jupe de la cage s'y referme."""
    p = Plaque("disque_appat", "cp", CP, Z_PLAN_APPAT - CP, W().circle(DISQUE_APPAT_D / 2).extrude(CP), "Disque d'appât")
    for az in (0, 120, 240):
        p.trou(*pol(COLONNE_R, az), 5.5, quoi="vis M5 x 110 fraisée (fraiser le dessus)")
    for s in (-1, 1):
        p.trou(0, s * TIGE_Y, TIGE_D + 0.1, quoi="pied d'une tige de guidage de la jupe")
    return p


def casquette():
    """Pare-soleil du boîtier d'électronique."""
    x0 = X_BOITIER + 6
    s = boite(x0, x0 + CASQUETTE[0], -CASQUETTE[1] / 2, CASQUETTE[1] / 2, 0, CP)
    p = Plaque("casquette", "cp", CP, Z_CASQUETTE, s, "Casquette du boîtier, à peindre en blanc")
    for x in (x0 + 12, x0 + 72):
        for y in (-20, 20):
            p.trou(x, y, 4.5, quoi="vis M4 vers la fourche du support de casquette")
    return p


def plafond_cage():
    """Plafond transparent de la cage : la caméra d'appât regarde au travers."""
    p = Plaque("plafond_cage", "pc", PC, PLAFOND_Z, W().circle(PLAFOND_D / 2).extrude(PC), "Polycarbonate 3 mm")
    for s in (-1, 1):
        p.trou(0, s * TIRANT_Y, 5.3, quoi="tige filetée M5 (un écrou dessus, un dessous)")
    return p


PLAQUES = [pied, renfort_pied, plateau_tete, plateau_haut, plateau_appat, disque_appat, casquette, plafond_cage]

# ====================================================================================================================
#  Pièces imprimées
# ====================================================================================================================


def poulie_fixe():
    """Poulie fixe de 80 dents, enfilée sur le tube : elle repose sur la bague basse et se bloque par deux vis pointeau."""
    points, r_ext = contour_gt2(DENTS_FIXE)
    z0 = Z_TETE_DESSOUS + ROULEMENT[2]                      # dessus de la bague basse
    zd = Z_COURROIE - 6.25                                  # bas de la denture, large de 12,5 (courroie de 6 ou de 10)
    s = (cyl(48, z0, zd - 1.5).union(cyl(2 * r_ext + 5, zd - 1.5, zd))
         .union(W().polyline(points).close().extrude(12.5).translate((0, 0, zd)))
         .union(cyl(58, zd + 12.5, zd + 24.5)))
    s = s.cut(cyl(ALESAGE_TUBE, z0 - 1, zd + 26))
    for az in (135, 225):                                   # deux inserts M4 pour les vis pointeau, côté mât
        s = s.cut(tourne(cyl_x(5.6, ALESAGE_TUBE / 2 + 1.5, 30, 0, zd + 18.5), az))
        s = s.cut(tourne(cyl_x(4.2, ALESAGE_TUBE / 2 - 1, 30, 0, zd + 18.5), az))
    return s


def bague_basse():
    """Bague basse : posée sur le bossage de la bride, elle porte le roulement bas et, par lui, le poids de la tête."""
    s = cyl(56, Z_BOSSAGE, Z_TETE_DESSOUS).union(cyl(ROULEMENT[0], Z_TETE_DESSOUS, Z_TETE_DESSOUS + ROULEMENT[2]))
    return s.cut(cyl(ALESAGE_TUBE, Z_BOSSAGE - 1, Z_TETE_DESSOUS + ROULEMENT[2] + 1))


def bague_haute():
    """Bague haute : collée sur le tube, elle centre le roulement haut."""
    return cyl(ROULEMENT[0], Z_PLATEAU_HAUT - 2, Z_PLATEAU_HAUT + 9).cut(cyl(ALESAGE_TUBE, Z_PLATEAU_HAUT - 3, Z_PLATEAU_HAUT + 10))


def cage_palier():
    """Cage d'un roulement (repère propre : z = 0 sous le plateau) : collerette vissée sous le plateau, corps dans son trou."""
    d, de, b = ROULEMENT
    s = cyl(92, -4, 0).cut(boite(-60, -39, -60, 60, -5, 1))                     # méplat du côté du mât
    s = s.union(cyl(TROU_TETE - 0.2, 0, b + 2))
    s = s.cut(cyl(de + 0.1, -4.1, b)).cut(cyl(de - 4, b - 0.1, b + 2.1))        # siège du roulement, puis lèvre de 2 mm
    for sx in (-1, 1):
        for sy in (-1, 1):
            s = s.cut(cyl(4.5, -4.1, 0.1, sx * 29, sy * 29))
    return s


def support_moteur():
    """Table du motoréducteur (arbre vers le bas) ; ses lumières tendent la courroie."""
    x, zt, zf = X_MOTEUR, Z_TETE_DESSUS, Z_FACE_REDUCTEUR
    s = boite(x - 30, x + 26, -31, 31, zf - 6, zf)
    for sg in (-1, 1):
        s = s.union(boite(x - 30, x + 26, sg * 25, sg * 31, zt, zf - 6))
        s = s.union(boite(x - 30, x + 26, sg * 31, sg * 47, zt, zt + 5))
        for dx in (-20, 16):
            s = s.cut(boite(x + dx - 4.5, x + dx + 4.5, sg * 38 - 2.75, sg * 38 + 2.75, zt - 1, zt + 6))
            for bout in (-4.5, 4.5):
                s = s.cut(cyl(5.5, zt - 1, zt + 6, x + dx + bout, sg * 38))
    s = s.cut(cyl(REDUCTEUR_CENTRAGE_D + 1, zf - 7, zf + 1, x, 0))
    for i in range(4):
        px, py = pol(REDUCTEUR_ENTRAXE_VIS / 2, 45 + 90 * i)
        s = s.cut(cyl(3.4, zf - 7, zf + 1, x + px, py)).cut(cyl(6.2, zf - 7, zf - 3, x + px, py))
    return s


def butee_poteau():
    """Poteau fixe sur le pied : son doigt arrête le coulisseau de la tête ; son socle porte l'aimant d'origine."""
    z0, haut, socle = Z_PIED_DESSUS, Z_TETE_DESSUS + 18, Z_TETE_DESSOUS - 7.5
    s = (boite(-15, 15, -150, -124, z0, haut)
         .union(boite(-7, 7, -124, -106, haut - 12, haut))
         .union(boite(-12, 12, -124, -104, z0, socle))
         .union(boite(-45, 45, -150, -126, z0, z0 + 6)))
    s = s.cut(cyl(6.2, socle - 2.1, socle + 0.1, 0, -CAPTEUR_R))
    for t in (-32, 32):
        s = s.cut(cyl(5.5, z0 - 1, z0 + 7, t, -138))
    return tourne(s, BUTEE_AZ_PIED - 270)


def butee_coulisseau():
    """Coulisseau de butée : glisse dans la lumière du plateau de tête ; c'est lui qui donne plus d'un tour de course."""
    zt = Z_TETE_DESSUS
    s = boite(-10, 10, BUTEE_R - 7, BUTEE_R + 10, zt + 0.5, zt + 18)
    s = s.union(cyl(BUTEE_LUMIERE - 0.4, Z_TETE_DESSOUS - 0.4, zt + 0.5, 0, BUTEE_R))
    s = s.cut(cyl(5.3, Z_TETE_DESSOUS - 1, zt + 19, 0, BUTEE_R)).cut(cyl(9.6, zt + 12, zt + 19, 0, BUTEE_R))
    return tourne(s, BUTEE_AZ_TETE - 90)


def porte_capteur():
    """Porte-capteur d'origine (effet Hall), vissé sous le bord du plateau de tête."""
    zb = Z_TETE_DESSOUS
    s = boite(-12, 12, -(CAPTEUR_R + 8), -(CAPTEUR_R - 6), zb - 6, zb)
    s = s.cut(boite(-2.2, 2.2, -(CAPTEUR_R + 2), -(CAPTEUR_R - 1.5), zb - 6.1, zb - 4.2))
    s = s.cut(boite(-1.5, 1.5, -(CAPTEUR_R - 1.5), -(CAPTEUR_R - 6.1), zb - 5, zb - 2))
    for t in (-8, 8):
        s = s.cut(cyl(3.2, zb - 7, zb + 1, t, -(CAPTEUR_R + 2)))
    return tourne(s, BUTEE_AZ_PIED - 270)


# ---------- nacelles des quatre caméras de la barre (repère propre : x vers l'avant, origine sur l'axe de basculement)

def nacelle_corps():
    """Corps de nacelle : reçoit la carte de 40 x 40 mm ; la nappe sort par le dessous, derrière la carte."""
    px, py, pz = NACELLE[0] / 2, NACELLE[1] / 2, NACELLE[2] / 2
    s = boite(-px, px, -py, py, -pz, pz).cut(boite(-px + 3, px + 0.1, -py + 3, py - 3, -pz + 3, pz - 3))
    e = CARTE_ENTRAXE / 2
    for y in (-e, e):
        for z in (-e, e):
            s = s.union(cyl_x(5.0, -px + 3, -px + 8, y, z)).cut(cyl_x(1.7, -px + 2.5, -px + 8.1, y, z))
    s = s.cut(boite(-px + 5, -px + 7, -12.5, 12.5, -pz - 0.1, -pz + 3.1))            # sortie de la nappe
    for sg in (-1, 1):
        for z in (0, -18):                                                          # pivot et blocage du basculement
            s = s.union(cyl_y(12, sg * py, sg * (py + 3), 0, z) if sg > 0 else cyl_y(12, -(py + 3), -py, 0, z))
            s = s.cut(cyl_y(5.6, py - 2.5, py + 3.1, 0, z) if sg > 0 else cyl_y(5.6, -(py + 3.1), -(py - 2.5), 0, z))
    for sz in (-1, 1):                                                              # oreilles de fixation du capot
        s = s.union(boite(px - 6, px, -5, 5, sz * pz, sz * (pz + 7))).cut(cyl_x(2.6, px - 7, px + 1, 0, sz * (pz + 3.5)))
    return s.cut(cyl(2.0, -pz - 1, -pz + 4, px - 4, 0))                             # trou d'égouttage


def _capot(rallonge, visiere, tube):
    px, py, pz = NACELLE[0] / 2, NACELLE[1] / 2, NACELLE[2] / 2
    xf = px + rallonge
    s = boite(xf, xf + 4, -py, py, -pz, pz)
    if rallonge > 0:
        s = s.union(boite(px, xf, -py, py, -pz, pz).cut(boite(px - 0.1, xf + 0.1, -py + 3, py - 3, -pz + 3, pz - 3)))
        s = s.union(boite(px, px + 2, -py + 2.5, py - 2.5, -pz + 2.5, pz - 2.5).cut(boite(px - 0.1, px + 2.1, -py + 5, py - 5, -pz + 5, pz - 5)))
    s = s.union(boite(px - 2, px, -py + 3.2, py - 3.2, -pz + 3.2, pz - 3.2).cut(boite(px - 2.1, px + 0.1, -py + 5, py - 5, -pz + 5, pz - 5)))
    for sz in (-1, 1):
        s = s.union(boite(px, px + 4, -5, 5, sz * pz, sz * (pz + 7))).cut(cyl_x(3.4, px - 1, px + 5, 0, sz * (pz + 3.5)))
    s = s.cut(cyl_x(VITRE_D - 4, xf - 1, xf + 5)).cut(cyl_x(VITRE_D + 0.4, xf - 0.1, xf + VITRE_E + 0.3))
    if tube:
        v = cyl_x(40, xf + 4, xf + 4 + visiere).cut(cyl_x(36, xf + 3.9, xf + 4.1 + visiere))
        v = v.cut(boite(xf + 4, xf + 5 + visiere, -1.5, 1.5, -21, -17))            # fente d'égouttage
    else:
        v = cyl_x(58, xf + 4, xf + 4 + visiere).cut(cyl_x(54, xf + 3.9, xf + 4.1 + visiere))
        v = v.cut(boite(xf + 3, xf + 5 + visiere, -30, 30, -30, 0))                # demi-visière : seulement au-dessus
    return s.union(v)


def nacelle_capot_g():
    """Capot des caméras grand champ : vitre de Ø 30 collée, demi-visière courte qui ne mord pas sur le champ."""
    return _capot(0.0, VISIERE_G, False)


def nacelle_capot_t():
    """Capot des longues focales : rallonge pour l'objectif de 12 mm, visière tubulaire de 50 mm."""
    return _capot(PROF_CAPOT_T, VISIERE_T, True)


def nacelle_chape():
    """Chape : se serre dans la rainure du dessus de la barre ; règle le site (0 à 40°) et, de quelques degrés, l'azimut."""
    xs = X_BARRE - X_NACELLE                 # position de la rainure dans le repère de la nacelle (-13,5)
    zb = -H_PIVOT                            # dessus de la barre
    s = boite(xs - 8.5, -2, -47, 47, zb, zb + 6)
    s = s.cut(boite(xs + 3.3, -1.9, -47.1, 47.1, zb - 0.1, zb + 1.5))               # tunnel des nappes qui passent dessous
    s = s.cut(boite(xs - 3.0, -1.9, -14, 14, zb - 0.1, zb + 6.1))                   # passage de la nappe de cette caméra
    for sg in (-1, 1):
        s = s.union(boite(xs - 8.5, 13, sg * 27.3, sg * 33, zb + 6, 9))
        s = s.union(boite(xs - 8.5, 13, sg * 27.3, sg * 33, zb, zb + 6))
        s = s.cut(cyl(5.5, zb - 1, zb + 7, xs - 1.2, sg * 40)).cut(cyl(5.5, zb - 1, zb + 7, xs + 1.2, sg * 40))
        s = s.cut(boite(xs - 1.2, xs + 1.2, sg * 40 - 2.75, sg * 40 + 2.75, zb - 1, zb + 7))
        s = s.cut(cyl_y(4.3, 26, 34, 0, 0) if sg > 0 else cyl_y(4.3, -34, -26, 0, 0))
        arc = lumiere_arc(18, 4.4, 270 - 8, 270 + 43, 26, 34)                       # tracé dans le plan XY puis relevé
        arc = tourne(arc, 90, (1, 0, 0))                                            # y -> z, z -> -y
        s = s.cut(arc if sg < 0 else arc.translate((0, 60, 0)))
    return s


# ---------- boîtier d'électronique

def passe_cables_a():
    """Demi-plaque arrière du passe-câbles (dans le boîtier) : quatre fentes pour les nappes des caméras."""
    z0 = Z_BOITIER + 3
    s = boite(X_BOITIER + 4, -4, -70, 70, z0, z0 + 4)
    xn = X_NACELLE - NACELLE[0] / 2 + 6                                             # plan de descente des nappes
    for y in (-45, -20, 20, 45):
        s = s.cut(boite(xn - 0.5, xn + 12.5, y - 0.7, y + 0.7, z0 - 0.1, z0 + 4.1))
    return _encoches(s, z0)


def passe_cables_b():
    """Demi-plaque avant du passe-câbles : avec l'autre, elle serre les câbles ronds dans huit encoches."""
    z0 = Z_BOITIER + 3
    return _encoches(boite(-4, 14, -70, 70, z0, z0 + 4), z0)


ENCOCHES = [(-56, 7.0, "moteur"), (-40, 6.0, "12 V"), (-24, 5.0, "capteur d'origine"), (-8, 5.0, "servomoteur"),
            (8, 5.0, "contacts de la cage et bouton"), (24, 5.0, "caméra d'appât"), (40, 5.0, "caméra de veille"),
            (56, 4.5, "alimentation du récepteur")]


def _encoches(s, z0):
    for y, d, _ in ENCOCHES:
        s = s.cut(cyl(d, z0 - 0.1, z0 + 4.1, -4, y))
    for y in (-64, 64):
        for x in ((X_BOITIER + 9,) if s.val().BoundingBox().xmin < -10 else (9,)):
            s = s.cut(cyl(3.4, z0 - 0.1, z0 + 4.1, x, y))
    return s


def support_casquette():
    """Support de la casquette : une patte dans la rainure avant du mât, une fourche sur laquelle se visse la casquette."""
    z0 = Z_CASQUETTE + CP
    x0 = X_BOITIER
    s = boite(x0, x0 + 6, -14, 14, z0, z0 + 60).union(boite(x0 + 6, x0 + 90, -30, 30, z0, z0 + 6))
    for y in (-14, 10):
        nervure = W("XZ").polyline([(x0 + 6, z0 + 6), (x0 + 66, z0 + 6), (x0 + 6, z0 + 50)]).close().extrude(-4)
        s = s.union(nervure.translate((0, y, 0)))
    for z in (z0 + 27, z0 + 47):
        s = s.cut(cyl_x(5.5, x0 - 1, x0 + 7, 0, z))
    for x in (x0 + 18, x0 + 78):
        for y in (-20, 20):
            s = s.cut(cyl(4.5, z0 - 1, z0 + 7, x, y))
    return s


def platine_electronique():
    """Platine du boîtier : plots du Raspberry Pi 5 et du modem, grille au pas de 10 mm pour les petits modules."""
    x0 = X_BOITIER + 3
    z0 = Z_BOITIER + 9
    s = boite(x0, x0 + 4, -93, 93, z0, z0 + 136)
    plots = [(-46.5 + dy, z0 + 8.5 + dz) for dy in (0, 58) for dz in (0, 49)]       # Raspberry Pi 5 : 58 x 49
    plots += [(-86.5 + dy, z0 + 76.5 + dz) for dy in (0, 58) for dz in (0, 23)]     # modem au format Pi Zero : 58 x 23
    for y, z in plots:
        s = s.union(cyl_x(6.0, x0 + 4, x0 + 9, y, z)).cut(cyl_x(2.1, x0 - 0.1, x0 + 9.1, y, z))
    grille = [(y, z) for y in range(-10, 91, 10) for z in range(int(z0) + 77, int(z0) + 130, 10)]
    grille += [(y, z) for y in range(50, 91, 10) for z in range(int(z0) + 7, int(z0) + 70, 10)]
    for y, z in grille:
        s = s.cut(cyl_x(2.1, x0 - 0.1, x0 + 4.1, y, z))
    for z in (Z_BOITIER + 40, Z_BOITIER + 110):                                     # accès aux deux vis qui tiennent le boîtier au mât
        s = s.cut(cyl_x(12.0, x0 - 0.1, x0 + 4.1, 0, z))
    for y in (-88, 88):
        for z in (z0 + 5, z0 + 131):
            s = s.cut(boite(x0 - 0.1, x0 + 4.1, y - 2.25, y + 2.25, z - 3, z + 3))
    return s


# ---------- plateau d'appât

def colonne_appat():
    """Colonne du disque d'appât (repère propre, base en z = 0)."""
    h = H_APPAT - CP
    return cyl(16, 0, h).cut(cyl(5.4, -0.1, h + 0.1))


def cale_distributeur():
    """Cale qui centre le distributeur sur le plateau (repère propre : le distributeur est du côté des x négatifs)."""
    s = boite(0, 12, -15, 15, 0, 14).cut(boite(-0.1, 3, -15.1, 15.1, 8, 14.1))
    return s.cut(cyl(4.2, -0.1, 14.1, 7.5, 0)).cut(cyl(8.5, 5, 14.1, 7.5, 0))


def chariot_camera():
    """Couvercle du boîtier de la caméra d'appât : se serre dans la rainure du dessous de la traverse et coulisse."""
    z1 = Z_TRAVERSE_DESSOUS
    s = boite(-22, 22, -54, 28, z1 - 6, z1)
    for y in (-35, 10):
        s = s.cut(cyl(5.5, z1 - 7, z1 + 1, 0, y))
    for y in (-51, 25):
        s = s.cut(cyl(2.6, z1 - 7, z1 + 1, 0, y))
    return s


def boitier_camera():
    """Cuvette de la caméra d'appât : vitre de Ø 30 collée par dessous, quatre plots pour la caméra, place pour la carte d'adaptation."""
    z1 = Z_TRAVERSE_DESSOUS - 6
    z0 = z1 - 26
    s = boite(-22, 22, -48, 22, z0, z1).cut(boite(-19.5, 19.5, -45.5, 19.5, z0 + 4, z1 + 0.1))
    for y0, y1 in ((-54, -47), (21, 28)):
        s = s.union(boite(-6, 6, y0, y1, z1 - 6, z1))
    for y in (-51, 25):
        s = s.cut(cyl(3.4, z1 - 7, z1 + 1, 0, y))
    s = s.cut(cyl(15.0, z0 - 0.1, z0 + 4.1)).cut(cyl(VITRE_D + 0.4, z0 - 0.1, z0 + VITRE_E + 0.3))
    for x in (-10.5, 10.5):
        for y in (0, 12.5):                                                         # caméra : trous de 21 x 12,5 mm
            s = s.union(cyl(4.5, z0 + 3.9, z0 + 17.5, x, y)).cut(cyl(1.7, z0 + 9, z0 + 17.6, x, y))
    return s.cut(boite(-22.1, -19.4, -38, -33, z1 - 5, z1 + 0.1))                   # sortie du câble vers l'arrière


def pince_tige(cote=1):
    """Pince d'une tige de guidage, sous la traverse (cote = +1 à gauche, -1 à droite)."""
    z1 = Z_TRAVERSE_DESSOUS
    s = boite(-12, 12, TIGE_Y - 12, TIGE_Y + 32, z1 - 20, z1)
    s = s.cut(cyl(TIGE_D + 0.1, z1 - 21, z1 + 1, 0, TIGE_Y))
    s = s.cut(boite(-0.6, 0.6, TIGE_Y - 12.1, TIGE_Y, z1 - 21, z1 + 1))             # fente de serrage
    s = s.cut(cyl_x(3.4, -13, 13, TIGE_Y - 7, z1 - 10))
    s = s.cut(cyl(5.5, z1 - 21, z1 + 1, 0, TIGE_Y + 20)).cut(cyl(9.6, z1 - 21, z1 - 14, 0, TIGE_Y + 20))
    return s if cote > 0 else s.mirror("XZ")


LIEN_X, LIEN_Y = -84.0, 58.0          # face d'appui de la biellette sur la patte de la jupe ; l'axe du servomoteur est au même Y


def jupe_cage():
    """Jupe de la cage, d'une seule pièce : trois anneaux, 106 barreaux, quatre paliers (repère propre, base en z = 0)."""
    re, ri, h = CAGE_D / 2, CAGE_D_INT / 2, CAGE_H

    def anneau(z0, z1):
        return cyl(CAGE_D, z0, z1).cut(cyl(CAGE_D_INT, z0 - 0.1, z1 + 0.1))

    s = anneau(0, 8).union(anneau(50, 53)).union(anneau(h - 8, h))
    s = s.union(W().polarArray((re + ri) / 2 + 0.25, 0, 360, BARREAUX).rect(2.5, 1.6).extrude(h - 16).translate((0, 0, 8)))
    for sg in (-1, 1):
        for z0, z1 in ((0, 12), (h - 12, h)):
            palier = cyl(14, z0, z1, 0, sg * TIGE_Y).union(boite(-5, 5, sg * (re - 1), sg * TIGE_Y, z0, z1))
            s = s.union(palier).cut(cyl(TIGE_D + 0.4, z0 - 0.1, z1 + 0.1, 0, sg * TIGE_Y))
    s = s.union(boite(LIEN_X, -62, LIEN_Y - 7, LIEN_Y + 7, h - 12, h + 2))                  # patte de la biellette
    return s.cut(cyl_x(2.6, LIEN_X - 0.1, LIEN_X + 16, LIEN_Y, h - 4)).cut(cyl(CAGE_D_INT, -1, h + 3))


SERVO_FOND_X = -33.5                  # fond du servomoteur (son arbre pointe vers l'arrière)


def support_servo():
    """Support du servomoteur de la cage, dans la rainure arrière de la traverse."""
    xa = -PROFIL / 2                                                               # face arrière de la traverse
    yc, zc = LIEN_Y + 10, Z_AXE_SERVO                                               # centre du corps du servomoteur
    xo = SERVO_FOND_X - 28                                                          # plan des oreilles
    s = boite(xa - 5, xa, yc - 38, yc + 38, Z_TRAVERSE_DESSOUS, Z_TRAVERSE_DESSUS)
    for sg in (-1, 1):
        s = s.union(boite(xo, xa - 5, yc + sg * 24, yc + sg * 28, zc - 14.5, zc + 14.5))
        s = s.cut(cyl_x(5.5, xa - 6, xa + 1, yc + sg * 33, Z_TRAVERSE))
    s = s.union(boite(xo, xo + 4, yc - 28, yc + 28, zc - 14.5, zc + 14.5))
    s = s.cut(boite(xo - 0.1, xo + 4.1, yc - 20.5, yc + 20.5, zc - 10.5, zc + 10.5))
    for dy in (-24.75, 24.75):
        for dz in (-5, 5):
            s = s.cut(cyl_x(2.6, xo - 0.1, xo + 4.1, yc + dy, zc + dz))
    return s


def manivelle():
    """Manivelle de 48,5 mm, à visser sur le bras métallique livré avec le servomoteur (repère propre, dans le plan YZ)."""
    r = BRAS_SERVO
    s = cyl_x(18, 0, 5).union(boite(0, 5, -6, 6, 0, r)).union(cyl_x(12, 0, 5, 0, r))
    s = s.cut(cyl_x(8.2, -0.1, 5.1)).cut(cyl_x(3.2, -0.1, 5.1, 0, r))
    return s.cut(boite(-0.1, 5.1, -1.6, 1.6, 12, 32))


def biellette():
    """Biellette de 100 mm entre la manivelle et la jupe (repère propre, dans le plan YZ)."""
    s = boite(0, 5, -5, 5, 0, BIELLETTE).union(cyl_x(10, 0, 5)).union(cyl_x(10, 0, 5, 0, BIELLETTE))
    return s.cut(cyl_x(3.2, -0.1, 5.1)).cut(cyl_x(3.2, -0.1, 5.1, 0, BIELLETTE))


# ---------- haut du portique

Z_POTELET = Z_TRAVERSE_DESSUS         # le potelet d'antenne est posé sur la traverse


def platine_antenne():
    """Platine d'adaptation entre le potelet et l'équerre orientable livrée avec l'antenne."""
    z0 = Z_POTELET + 4
    s = boite(PROFIL / 2, PROFIL / 2 + 5, -40, 40, z0, z0 + 56)
    for z in (z0 + 13, z0 + 43):
        s = s.cut(cyl_x(5.5, PROFIL / 2 - 0.1, PROFIL / 2 + 5.1, 0, z))
    for y in (-30, 30):
        for z in (z0 + 8, z0 + 48):
            s = s.cut(cyl_x(4.5, PROFIL / 2 - 0.1, PROFIL / 2 + 5.1, y, z))
    return s


def boitier_veille():
    """Boîtier de la caméra de veille : s'emmanche sur le potelet, la carte de 38 x 38 mm regarde le ciel sous un dôme."""
    z0 = Z_POTELET + L_POTELET
    s = boite(-19, 19, -19, 19, z0 - 20, z0).cut(boite(-15.25, 15.25, -15.25, 15.25, z0 - 20.1, z0 + 0.1))
    s = s.union(cyl(70, z0, z0 + 28)).cut(cyl(54, z0 + 3, z0 + 28.1))
    for x in (-17, 17):
        for y in (-17, 17):
            s = s.union(cyl(5.0, z0 + 3, z0 + 9, x, y)).cut(cyl(1.7, z0 + 4, z0 + 9.1, x, y))
    s = s.cut(cyl(6.0, z0 - 0.1, z0 + 3.1, -23, 0)).cut(cyl_x(4.5, -19.1, -15, 0, z0 - 10))
    for i in range(4):
        s = s.cut(cyl(2.6, z0 + 16, z0 + 28.1, *pol(31.5, 45 + 90 * i)))
    return s


def bague_dome():
    """Bague qui serre la collerette du dôme sur le boîtier de veille."""
    z0 = Z_POTELET + L_POTELET + 29.5
    s = cyl(70, z0, z0 + 3).cut(cyl(51, z0 - 0.1, z0 + 3.1))
    for i in range(4):
        s = s.cut(cyl(3.4, z0 - 0.1, z0 + 3.1, *pol(31.5, 45 + 90 * i)))
    return s


def attache_cable():
    """Attache de câble pour les rainures : une vis M4 et son écrou en T, un collier passe dans les deux fentes."""
    s = boite(-10, 10, -6, 6, 0, 6).cut(cyl(4.5, -0.1, 6.1)).cut(cyl(8.5, 3.5, 6.1))
    for x in (-7.5, 7.5):
        s = s.cut(boite(x - 1, x + 1, -6.1, 6.1, -0.1, 2.2))
    return s


def boitier_bouton():
    """Boîtier du bouton « fait » (poussoir étanche de Ø 16), à visser dans la rainure d'un poteau."""
    s = boite(0, 30, -17, 17, 0, 34).cut(boite(2.5, 27.5, -14.5, 14.5, -0.1, 31.5))
    s = s.cut(cyl_x(16.2, 27, 30.1, 0, 17)).cut(cyl_x(4.5, -0.1, 2.6, 0, 17))
    return s


def gousset_portique(cote=1):
    """Gousset plat d'un angle du portique, sur les faces avant : empêche la traverse de tourner sur ses deux vis en bout."""
    x0 = PROFIL / 2
    y1 = Y_POTEAU + 14
    s = boite(x0, x0 + 5, y1 - 28, y1, Z_TRAVERSE_DESSUS - 90, Z_TRAVERSE_DESSUS)
    s = s.union(boite(x0, x0 + 5, y1 - 84, y1, Z_TRAVERSE - 14, Z_TRAVERSE + 14))
    for z in (Z_TRAVERSE_DESSUS - 75, Z_TRAVERSE_DESSUS - 45):
        s = s.cut(cyl_x(5.5, x0 - 0.1, x0 + 5.1, Y_POTEAU, z))
    for y in (y1 - 70, y1 - 45):
        s = s.cut(cyl_x(5.5, x0 - 0.1, x0 + 5.1, y, Z_TRAVERSE))
    return s if cote > 0 else s.mirror("XZ")


IMPRIMEES = [poulie_fixe, bague_basse, bague_haute, cage_palier, gousset_portique, support_moteur, butee_poteau, butee_coulisseau, porte_capteur, nacelle_corps, nacelle_capot_g,
             nacelle_capot_t, nacelle_chape, passe_cables_a, passe_cables_b, support_casquette, platine_electronique,
             colonne_appat, cale_distributeur, chariot_camera, boitier_camera, pince_tige, jupe_cage, support_servo,
             manivelle, biellette, platine_antenne, boitier_veille, bague_dome, attache_cable, boitier_bouton]
