"""Petits outils de dessin communs à toutes les pièces (CadQuery)."""
from math import cos, sin, radians, degrees, pi

import cadquery as cq

from parametres import PAS_GT2, PROFIL, RAINURE


def W(plan="XY"):
    return cq.Workplane(plan)


def boite(x0, x1, y0, y1, z0, z1):
    """Pavé donné par ses six faces."""
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    z0, z1 = min(z0, z1), max(z0, z1)
    return W().box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(d, z0, z1, x=0.0, y=0.0):
    """Cylindre vertical."""
    return W().circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def cyl_x(d, x0, x1, y=0.0, z=0.0):
    """Cylindre d'axe X."""
    return W("YZ").circle(d / 2).extrude(x1 - x0).translate((x0, y, z))


def cyl_y(d, y0, y1, x=0.0, z=0.0):
    """Cylindre d'axe Y."""
    return W("XZ").circle(d / 2).extrude(-(y1 - y0)).translate((x, y0, z))


def tourne(s, angle, axe=(0, 0, 1), centre=(0, 0, 0)):
    c = cq.Vector(*centre)
    return s.rotate(c, c + cq.Vector(*axe), angle)


def pol(r, az):
    """Point du plan donné par son rayon et son azimut en degrés."""
    return (r * cos(radians(az)), r * sin(radians(az)))


def lumiere_arc(rayon, largeur, az0, az1, z0, z1):
    """Lumière en arc de cercle (bouts arrondis), pour un pion qui tourne autour de l'axe."""
    am, da = (az0 + az1) / 2, degrees((largeur / 2) / rayon)
    ri, re = rayon - largeur / 2, rayon + largeur / 2
    s = (W().moveTo(*pol(ri, az0)).threePointArc(pol(ri, am), pol(ri, az1))
         .threePointArc(pol(rayon, az1 + da), pol(re, az1))
         .threePointArc(pol(re, am), pol(re, az0))
         .threePointArc(pol(rayon, az0 - da), pol(ri, az0)).close().extrude(z1 - z0))
    return s.translate((0, 0, z0))


# Demi-profil d'un creux de poulie GT2 au pas de 2 mm : (demi-largeur, profondeur) depuis le diamètre extérieur.
GT2_DEMI = [(0.747183, 0.0), (0.647876, 0.037218), (0.598311, 0.130528), (0.578556, 0.238423), (0.547158, 0.343077),
            (0.504649, 0.443762), (0.451556, 0.53975), (0.358229, 0.636924), (0.2484, 0.707276), (0.127259, 0.750044),
            (0.0, 0.76447)]


def contour_gt2(dents, jeu=0.05):
    """Contour d'une poulie GT2 (liste de points) et son rayon extérieur. `jeu` élargit les creux pour l'impression."""
    r_ext = dents * PAS_GT2 / (2 * pi) - 0.254
    k = (GT2_DEMI[-1][1] + jeu) / GT2_DEMI[-1][1]
    profil = ([(-(x + jeu), y * k) for x, y in GT2_DEMI[:-1]] + [(0.0, GT2_DEMI[-1][1] * k)]
              + [(x + jeu, y * k) for x, y in reversed(GT2_DEMI[:-1])])
    points = []
    for i in range(dents):
        a = 2 * pi * i / dents
        for x, y in profil:
            r = r_ext - y
            points.append((r * cos(a) - x * sin(a), r * sin(a) + x * cos(a)))
    return points, r_ext


def profil(longueur):
    """Profilé 30 x 30 à rainures de 6 mm, dressé le long de Z, base en z = 0 (forme simplifiée)."""
    s = W().rect(PROFIL, PROFIL).extrude(longueur)
    for a in (0, 90, 180, 270):
        rainure = boite(PROFIL / 2 - 8.0, PROFIL / 2 + 0.1, -RAINURE / 2 - 0.1, RAINURE / 2 + 0.1, -0.1, longueur + 0.1)
        s = s.cut(tourne(rainure, a))
    return s.cut(cyl(6.8, -0.1, longueur + 0.1))


def profil_y(longueur, x, z):
    """Profilé couché le long de Y, centré sur (x, z), de -longueur/2 à +longueur/2."""
    return tourne(profil(longueur), -90, (1, 0, 0)).translate((x, -longueur / 2, z))


def equerre():
    """Équerre de série 30 (forme simplifiée) : angle sur l'axe Y, une aile vers +X, l'autre vers +Z."""
    s = boite(0, 28, -14, 14, 0, 4).union(boite(0, 4, -14, 14, 0, 28))
    gousset = W("XZ").polyline([(4, 4), (22, 4), (4, 22)]).close().extrude(3).translate((0, 1.5, 0))
    return s.union(gousset)
