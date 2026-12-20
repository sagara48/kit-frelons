#!/usr/bin/env python3
"""Boîtier imprimé de la nacelle du drone (carte nacelle_drone V1.1, 92 × 52 mm), à sangler sous le Phantom 4.

Deux pièces, serrées par trois vis M2,5 × 16 autotaraudeuses (tête cylindrique) qui traversent le couvercle, ses
colonnes, la carte (trous de fixation Ø 2,7) et se vissent dans les plots du fond :
- fond : la carte repose sur trois plots aux trous de fixation et sur un appui près de l'USB-C, 4 mm au-dessus du
  fond : l'antenne Bluetooth gravée sous la carte (X 3 à 41, Y 11 à 41) ne touche rien et regarde vers le sol ;
  ouverture de l'USB-C (charge) au bout X = 92, encoche de l'antenne LoRa (ressort sur câble gris) au bout X = 0 ;
- couvercle : trois colonnes qui pincent la carte, trou du bouton SW1 (son poussoir de 9,5 mm arrive au ras du
  dessus), trou de la LED, logement de l'antenne GPS active 25 × 25 mm avec la fente de son câble vers J2.
Les sangles passent dans deux gorges (22 mm de large) qui font le tour du boîtier, de part et d'autre du logement GPS.

Repère : celui des Gerber de la carte (mm, origine au coin bas gauche vue de dessus), Z = 0 sous le fond.

    python3 boitier.py            # contrôles, STL, STEP et vues dans ce dossier
    python3 boitier.py --verifier # contrôles seuls

À mesurer avant d'imprimer : épaisseur de la carte (1,6 supposé), largeur des sangles (20 mm supposé), diamètre du
ressort de l'antenne LoRa (moins de 6 mm supposé), épaisseur de l'antenne GPS.
"""
import os
import sys

import cadquery as cq

ICI = os.path.dirname(os.path.abspath(__file__))

# ---------------------------------------------------------------- cotes
CARTE = (92.0, 52.0, 3.0)        # longueur, largeur, rayon des coins (Edge_Cuts)
EP_CARTE = 1.6
JEU = 0.5                        # entre la carte et les parois
PAROI, FOND, PLAFOND = 2.0, 2.0, 2.4
SOUS_CARTE = 4.0                 # antenne gravée dessous, pastilles SWD (fils éventuels), 0603 du dessous
SUR_CARTE = 11.5                 # batterie 503035 posée sur les modules E73 et E22 (mousse 2 mm, 5 mm), câbles dessous
TROUS = [(3.5, 3.5), (3.5, 48.5), (88.5, 48.5)]   # NPTH Ø 2,7
APPUI = (89.5, 3.0, 1.5)         # appui sans vis près de l'USB-C (pas de 4e trou)
D_PASSAGE, D_AVANT_TROU, D_PLOT = 2.8, 2.1, 6.0
D_COL, D_TETE, L_VIS = 7.6, 5.0, 12.0   # colonnes du couvercle, lamage de la tête, vis M2,5 × 12
BATTERIE = (47.5, 82.5, 22.0, 52.0, 2.6 + 2.0, 5.0)   # X, Y, dessous au-dessus de la carte (modules + mousse), épaisseur
SW1 = (44.0, 47.0, 4.6, 9.5)     # centre, guide du poussoir imprimé, hauteur du bouton au-dessus de la carte
POUSSOIR = (2.1, 3.5, 1.2, 2.6)  # rayon de la tige, rayon du collet, épaisseur du collet, dépassement au-dessus
CAPOT = (1.6, 10.0, 1.4, 1.6)     # capot de dessus : épaisseur, hauteur libre au-dessus du couvercle sous le dôme GPS (antenne 7 mm + double face, 10 mm environ, dont 1,2 dans le logement),
                                 # toit et parois du dôme
VIS_CAPOT = [(3.5, 28.0), (88.5, 26.0), (88.5, 3.0)]   # 3 vis M2,5 × 12 dans des bossages sous le couvercle
D_BOSSAGE, Z_BOSSAGE = 6.0, 11.0  # Ø des bossages, Z de leur bas (au-dessus de l'antenne LoRa et de l'USB-C)
LED = (42.4, 40.76, 2.5)
USB = (12.0, 13.0, 7.0)          # J4 : centre Y, ouverture (fiche surmoulée), au bout X = 92
ANT_LORA = (20.0, 7.0)           # encoche au bout X = 0 : centre Y, largeur ; fond 0,5 mm au-dessus de la carte
GPS = (34.0, 60.0, 2.0, 28.0, 1.2)   # logement de l'antenne 25 × 25 : X, Y, profondeur
FENTE_GPS = (55.5, 59.5, 10.2, 15.2)  # passage du câble et de la fiche U.FL vers J2 (61,6 ; 12,7)
SANGLES = [(8.0, 30.0), (63.0, 85.0)]  # gorges en X ; profondeur :
P_GORGE = 0.8
LEVRE = (1.2, 1.5, 0.15)
# Patins sous le fond : gorge en V à 90° (flancs à 45°, imprimables sans support) qui se pose sur le tube du patin du
# drone (Ø 8 à 13 mm) et l'empêche de rouler ; un tunnel par patin pour un collier de serrage de sécurité (3,6 mm).
PATINS = [(-2.5, 7.5), (38.5, 54.5), (86.5, 94.5)]   # en X, hors des gorges des sangles
Y_TUBE, L_PATIN, H_PATIN = 26.0, 30.0, 9.0
V_OUVERTURE = 13.0               # largeur de la gorge en bas ; sommet à H_PATIN - 6,5 sous le fond
TUNNEL = (4.6, 2.0)              # largeur (X), hauteur ; juste sous le fond, au-dessus du sommet du V         # lèvre du couvercle dans le fond : épaisseur, hauteur, jeu

Z_CARTE = FOND + SOUS_CARTE
Z_DESSUS = Z_CARTE + EP_CARTE
Z_JOINT = Z_DESSUS + SUR_CARTE
Z_HAUT = Z_JOINT + PLAFOND
Z_TETE = 1.0 + L_VIS              # dessous de la tête : pointe à 1 mm du dessous du fond (avant-trou dès 0,8)

X0, X1 = -JEU, CARTE[0] + JEU
Y0, Y1 = -JEU, CARTE[1] + JEU
R_INT = CARTE[2] + JEU

# composants du dessus (emprise prudente) et du dessous, pour les contrôles
DESSUS = {"U1 E73": (54.5, 37.0, 18, 18), "U7 E22": (73.0, 37.0, 20, 20), "U5 GPS": (53.5, 16.0, 10.5, 10.5),
          "J4 USB-C": (86.45, 12.0, 9.0, 7.5), "SW1": (44.0, 47.0, 6.5, 6.5), "J1": (22.0, 19.6, 3.2, 3.2),
          "J2": (61.6, 12.7, 3.2, 3.2), "U2": (75.0, 12.0, 5.5, 6.5), "U6": (63.0, 20.6, 3.2, 3.2),
          "Q2": (45.2, 8.0, 3.2, 3.2), "LED1+R9": (43.9, 40.76, 5.0, 1.6)}
DESSOUS = {"C10": (81.4, 44.6, 1.8, 1.0), "C11": (79.5, 23.0, 1.8, 1.0), "R4": (57.0, 5.0, 1.8, 1.0),
           "R5": (51.0, 8.0, 1.8, 1.0), "C5": (51.0, 10.5, 1.8, 1.0)}


def arrondi(x0, x1, y0, y1, z0, z1, r):
    return (cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0).edges("|Z").fillet(r)
            .translate(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)))


def pave(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0).translate(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))


def cyl(r, z0, z1, x, y):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((x, y, z0))


def exterieur(z0, z1):
    return arrondi(X0 - PAROI, X1 + PAROI, Y0 - PAROI, Y1 + PAROI, z0, z1, R_INT + PAROI)


def gorges(z0, z1, dessus):
    """Gorges des sangles : sur le dessus ou le dessous, et sur les deux grands côtés."""
    g = None
    for xa, xb in SANGLES:
        if dessus:
            p = pave(xa, xb, Y0 - PAROI - 1, Y1 + PAROI + 1, Z_HAUT - P_GORGE, Z_HAUT + 1)
        else:
            p = pave(xa, xb, Y0 - PAROI - 1, Y1 + PAROI + 1, -1, P_GORGE)
        for ya, yb in ((Y0 - PAROI - 1, Y0 - PAROI + P_GORGE), (Y1 + PAROI - P_GORGE, Y1 + PAROI + 1)):
            p = p.union(pave(xa, xb, ya, yb, z0, z1))
        g = p if g is None else g.union(p)
    return g


def patins():
    """Patins sous le fond (Z négatif) : gorge en V le long de X et tunnel transversal pour un collier."""
    p = None
    for xa, xb in PATINS:
        b = pave(xa, xb, Y_TUBE - L_PATIN / 2, Y_TUBE + L_PATIN / 2, -H_PATIN, 0.01)
        demi = V_OUVERTURE / 2
        v = (cq.Workplane("YZ").polyline([(Y_TUBE - demi - 2, -H_PATIN - 2), (Y_TUBE + demi + 2, -H_PATIN - 2),
                                          (Y_TUBE, -H_PATIN + demi)]).close()
             .extrude(xb - xa + 2).translate((xa - 1, 0, 0)))
        b = b.cut(v)
        xm = (xa + xb) / 2
        b = b.cut(pave(xm - TUNNEL[0] / 2, xm + TUNNEL[0] / 2, Y_TUBE - L_PATIN, Y_TUBE + L_PATIN,
                       -0.3 - TUNNEL[1], -0.3))
        p = b if p is None else p.union(b)
    return p


def encoche_antenne():
    ya, yb = ANT_LORA[0] - ANT_LORA[1] / 2, ANT_LORA[0] + ANT_LORA[1] / 2
    zb = Z_DESSUS + 0.5 + ANT_LORA[1] / 2
    fond_rond = cq.Workplane("YZ").circle(ANT_LORA[1] / 2).extrude(PAROI + 6).translate((X0 - PAROI - 3, ANT_LORA[0], zb))
    return pave(X0 - PAROI - 3, X0 + 3, ya, yb, zb, Z_HAUT + 1).union(fond_rond)


def fond():
    f = exterieur(0, Z_JOINT)
    f = f.cut(arrondi(X0, X1, Y0, Y1, FOND, Z_JOINT + 1, R_INT))
    for x, y in TROUS:
        f = f.union(cyl(D_PLOT / 2, FOND - 0.01, Z_CARTE, x, y)).cut(cyl(D_AVANT_TROU / 2, 0.8, Z_CARTE + 1, x, y))
    f = f.union(cyl(APPUI[2], FOND - 0.01, Z_CARTE, APPUI[0], APPUI[1]))
    # USB-C : fiche surmoulée centrée sur la prise (hauteur de la prise 3,2 mm, axe à 1,6 mm au-dessus de la carte)
    zu = Z_DESSUS + 1.6
    usb = (cq.Workplane("YZ").rect(USB[1], USB[2]).extrude(PAROI + 4).edges("|X").fillet(2.0)
           .translate((X1 - 1, USB[0], zu)))
    f = f.cut(usb)
    f = f.cut(encoche_antenne())
    f = f.cut(gorges(-1, Z_JOINT + 1, dessus=False))
    f = f.union(patins())
    return f


def couvercle():
    c = exterieur(Z_JOINT, Z_HAUT)
    e, h, j = LEVRE
    levre = (arrondi(X0 + j, X1 - j, Y0 + j, Y1 - j, Z_JOINT - h, Z_JOINT + 0.01, R_INT - j)
             .cut(arrondi(X0 + j + e, X1 - j - e, Y0 + j + e, Y1 - j - e, Z_JOINT - h - 1, Z_JOINT + 1, R_INT - j - e)))
    levre = levre.cut(pave(X0 - 1, X0 + 6, ANT_LORA[0] - ANT_LORA[1] / 2 - 0.5, ANT_LORA[0] + ANT_LORA[1] / 2 + 0.5,
                           Z_JOINT - h - 1, Z_JOINT + 1))
    c = c.union(levre)
    for x, y in TROUS:
        c = c.union(cyl(D_COL / 2, Z_DESSUS, Z_JOINT + 0.01, x, y)).cut(cyl(D_PASSAGE / 2, Z_DESSUS - 1, Z_HAUT + 1, x, y))
        c = c.cut(cyl(D_TETE / 2, Z_TETE, Z_HAUT + 1, x, y))      # tête de vis enfoncée : vis de 12 mm
    for x, y in VIS_CAPOT:
        c = c.union(cyl(D_BOSSAGE / 2, Z_BOSSAGE, Z_JOINT + 0.01, x, y)).cut(cyl(D_AVANT_TROU / 2, Z_BOSSAGE - 1, Z_HAUT + 1, x, y))
    c = c.cut(cyl(SW1[2] / 2, Z_JOINT - 1, Z_HAUT + 1, SW1[0], SW1[1]))
    c = c.cut(cyl(LED[2] / 2, Z_JOINT - 1, Z_HAUT + 1, LED[0], LED[1]))
    gx0, gx1, gy0, gy1, gp = GPS
    c = c.cut(pave(gx0, gx1, gy0, gy1, Z_HAUT - gp, Z_HAUT + 1))
    fx0, fx1, fy0, fy1 = FENTE_GPS
    c = c.cut(pave(fx0, fx1, fy0, fy1, Z_JOINT - 1, Z_HAUT + 1))
    c = c.cut(gorges(Z_JOINT - 1, Z_HAUT + 1, dessus=True))
    return c


def capot():
    """Plaque vissée sur le couvercle (3 vis M2,5 × 12) : dôme qui protège l'antenne GPS, trous du poussoir et de la LED,
    mêmes gorges de sangles ; elle cache les vis du couvercle. S'imprime à plat, toit du dôme en pont."""
    ep, h, toit, par = CAPOT
    z0 = Z_HAUT
    gx0, gx1, gy0, gy1, _ = GPS
    c = arrondi(X0 - PAROI, X1 + PAROI, Y0 - PAROI, Y1 + PAROI, z0, z0 + ep, R_INT + PAROI)
    dome = arrondi(gx0 - par, gx1 + par, gy0 - par, gy1 + par, z0, z0 + h + toit, 2.0)
    c = c.union(dome).cut(pave(gx0, gx1, gy0, gy1, z0 - 1, z0 + h))
    c = c.cut(cyl(3.0, z0 - 1, z0 + ep + 1, SW1[0], SW1[1])).cut(cyl(LED[2] / 2 + 0.5, z0 - 1, z0 + ep + 1, LED[0], LED[1]))
    for x, y in VIS_CAPOT:
        c = c.cut(cyl(D_PASSAGE / 2, z0 - 1, z0 + ep + 1, x, y))
    for xa, xb in SANGLES:
        c = c.cut(pave(xa, xb, Y0 - PAROI - 1, Y1 + PAROI + 1, z0 + ep - 0.6, z0 + ep + 1))
    return c


def poussoir():
    """Tige qui transmet l'appui du dessus au bouton SW1, retenue par son collet sous le couvercle."""
    r, rc, ec, dep = POUSSOIR
    z0 = Z_DESSUS + SW1[3]
    return cyl(r, z0, Z_HAUT + dep, SW1[0], SW1[1]).union(cyl(rc, z0, z0 + ec, SW1[0], SW1[1]))


# ---------------------------------------------------------------- contrôles
def _dans(x, y, b, marge):
    cx, cy, w, h = b
    return abs(x - cx) < w / 2 + marge and abs(y - cy) < h / 2 + marge


def verifier(f, c):
    ok = True

    def dire(bon, texte):
        nonlocal ok
        ok &= bon
        print(("  ok   " if bon else "  FAUX ") + texte)

    print("Contrôles")
    inter = f.intersect(c).val().Volume()
    dire(inter < 1e-3, f"fond et couvercle ne se chevauchent pas ({inter:.4f} mm³)")
    carte = arrondi(0, CARTE[0], 0, CARTE[1], Z_CARTE, Z_DESSUS, CARTE[2])
    for x, y in TROUS:
        carte = carte.cut(cyl(1.35, Z_CARTE - 1, Z_DESSUS + 1, x, y))
    vf, vc = carte.intersect(f).val().Volume(), carte.intersect(c).val().Volume()
    dire(vf < 1e-3 and vc < 1e-3, f"la carte loge sans toucher les pièces ({vf:.4f} / {vc:.4f} mm³)")
    for (x, y) in TROUS:
        for n, b in DESSUS.items():
            dire(not _dans(x, y, b, D_COL / 2), f"colonne ({x} ; {y}) loin de {n}")
        for n, b in DESSOUS.items():
            dire(not _dans(x, y, b, D_PLOT / 2), f"plot ({x} ; {y}) loin de {n} (dessous)")
    jeu = Z_JOINT - (Z_DESSUS + SW1[3])
    dire(POUSSOIR[2] + 0.2 <= jeu, f"collet du poussoir entre le bouton et le couvercle ({jeu:.1f} mm de place)")
    prise = Z_TETE - L_VIS + EP_CARTE
    dire(Z_TETE - L_VIS >= 0.8 and Z_CARTE - (Z_TETE - L_VIS) >= 4.0,
         f"vis M2,5 × {L_VIS:.0f} : {Z_CARTE - (Z_TETE - L_VIS):.1f} mm dans le plot, pointe à {Z_TETE - L_VIS:.1f} mm")
    dire(Z_TETE >= Z_DESSUS + 2.5 and (D_COL - D_TETE) / 2 >= 1.2, "lamage de la tête dans la colonne, paroi de 1,2 mm au moins")
    bx0, bx1, by0, by1, bz, be = BATTERIE
    dire(Z_DESSUS + bz + be <= Z_JOINT - 0.5, f"batterie sous le couvercle ({Z_JOINT - Z_DESSUS - bz - be:.1f} mm de jeu)")
    dire(all(not (bx0 - D_COL / 2 < x < bx1 + D_COL / 2 and by0 - D_COL / 2 < y < by1 + D_COL / 2) for x, y in TROUS),
         "batterie hors des colonnes")
    dire(not (bx0 < SW1[0] + 3.5 and SW1[0] - 3.5 < bx1 and by0 < SW1[1] + 3.5), "batterie hors du bouton SW1")
    fx0, fx1, fy0, fy1 = FENTE_GPS
    dire(fy1 < by0, "câble GPS hors de la batterie")
    sous = pave(3.3, 40.7, 11.5, 40.5, FOND + 0.01, Z_CARTE - 0.01)
    dire(sous.intersect(f).val().Volume() < 1e-3, "rien sous l'antenne gravée (X 3,3 à 40,7 ; Y 11,5 à 40,5)")
    gx0, gx1, gy0, gy1, _ = GPS
    dire(gx1 - gx0 >= 25.5 and gy1 - gy0 >= 25.5, "logement GPS d'au moins 25,5 × 25,5 mm")
    for (x, y) in TROUS:
        dire(not (gx0 - 2.5 < x < gx1 + 2.5 and gy0 - 2.5 < y < gy1 + 2.5), f"tête de vis ({x} ; {y}) hors du logement GPS")
        dire(all(not (xa - 2.5 < x < xb + 2.5) for xa, xb in SANGLES), f"tête de vis ({x} ; {y}) hors des gorges")
    dire(all(not (xa < SW1[0] < xb) and not (xa < LED[0] < xb) for xa, xb in SANGLES), "bouton et LED hors des gorges")
    dire(all(xb <= gx0 or xa >= gx1 for xa, xb in SANGLES), "gorges et logement GPS séparés")
    fx0, fx1, fy0, fy1 = FENTE_GPS
    dire(gx0 < fx0 and fx1 < gx1 and gy0 < fy0 and fy1 < gy1, "fente du câble GPS dans le logement")
    dire(all(xb <= SANGLES[0][0] or xa >= SANGLES[0][1] for xa, xb in PATINS)
         and all(xb <= SANGLES[1][0] or xa >= SANGLES[1][1] for xa, xb in PATINS), "patins hors des gorges des sangles")
    demi = V_OUVERTURE / 2
    dire(H_PATIN - demi - 0.3 - TUNNEL[1] >= -0.01, "tunnel du collier au-dessus du sommet du V")
    # tube de rayon r dans le V à 90° : contact à r/√2 au-dessus du sommet (doit rester dans la gorge) ; le bas du tube,
    # à r(1 + √2) sous le sommet, doit dépasser du bas des patins pour que le drone se pose sur son tube
    rmin, rmax = demi / (1 + 2 ** 0.5), demi * 2 ** 0.5
    print(f"  info gorge en V : tubes de Ø {2 * rmin:.1f} à {2 * rmax:.0f} mm (le tube dépasse sous les patins)")
    m = (f.val().Volume() + c.val().Volume()) * 1.27e-3
    print(f"  info masse imprimée pleine (PETG 1,27) : {m:.0f} g ; boîtier {X1 - X0 + 2 * PAROI:.0f} × "
          f"{Y1 - Y0 + 2 * PAROI:.0f} × {Z_HAUT + H_PATIN:.1f} mm avec les patins")
    print("Conforme" if ok else "NON CONFORME")
    return ok


# ---------------------------------------------------------------- vues
def vues(pieces, chemin, ecart):
    import vtk
    import matplotlib.colors as mc
    ren = vtk.vtkRenderer()
    ren.SetBackground(1, 1, 1)
    for n, s, col, dz in pieces:
        fic = f"/tmp/nac_{n}.stl"
        cq.exporters.export(s.translate((0, 0, dz * ecart)), fic, tolerance=0.02, angularTolerance=0.1)
        r = vtk.vtkSTLReader()
        r.SetFileName(fic)
        nm = vtk.vtkPolyDataNormals()
        nm.SetInputConnection(r.GetOutputPort())
        nm.SetFeatureAngle(35)
        mp = vtk.vtkPolyDataMapper()
        mp.SetInputConnection(nm.GetOutputPort())
        a = vtk.vtkActor()
        a.SetMapper(mp)
        a.GetProperty().SetColor(*mc.to_rgb(col))
        a.GetProperty().SetAmbient(0.25)
        a.GetProperty().SetDiffuse(0.8)
        ren.AddActor(a)
        e = vtk.vtkFeatureEdges()
        e.SetInputConnection(nm.GetOutputPort())
        e.BoundaryEdgesOn()
        e.FeatureEdgesOn()
        e.SetFeatureAngle(35)
        e.ManifoldEdgesOff()
        e.NonManifoldEdgesOff()
        me = vtk.vtkPolyDataMapper()
        me.SetInputConnection(e.GetOutputPort())
        me.ScalarVisibilityOff()
        ae = vtk.vtkActor()
        ae.SetMapper(me)
        ae.GetProperty().SetColor(0.15, 0.15, 0.15)
        ren.AddActor(ae)
    cam = ren.GetActiveCamera()
    cam.SetFocalPoint(46, 26, 10)
    cam.SetPosition(-40, -120, float(os.environ.get("CAM_Z", 150)))
    cam.SetViewUp(0, 0, 1)
    ren.ResetCamera()
    w = vtk.vtkRenderWindow()
    w.SetOffScreenRendering(1)
    w.AddRenderer(ren)
    w.SetSize(1400, 1100)
    w.SetMultiSamples(8)
    w.Render()
    wf = vtk.vtkWindowToImageFilter()
    wf.SetInput(w)
    wf.Update()
    pw = vtk.vtkPNGWriter()
    pw.SetFileName(chemin)
    pw.SetInputConnection(wf.GetOutputPort())
    pw.Write()


def maquette():
    """Carte, modules, batterie et antennes, pour les vues seulement."""
    carte = arrondi(0, CARTE[0], 0, CARTE[1], Z_CARTE, Z_DESSUS, CARTE[2])
    for x, y in TROUS:
        carte = carte.cut(cyl(1.35, Z_CARTE - 1, Z_DESSUS + 1, x, y))
    modules = (pave(47.5, 61.5, 28, 46, Z_DESSUS, Z_DESSUS + 2.0).union(pave(66, 80, 27, 47, Z_DESSUS, Z_DESSUS + 2.6))
               .union(pave(48.5, 58.5, 11, 21, Z_DESSUS, Z_DESSUS + 2.2)).union(pave(82, 91.5, 8.4, 15.6, Z_DESSUS, Z_DESSUS + 3.2))
               .union(pave(41, 47, 44, 50, Z_DESSUS, Z_DESSUS + 3.5)).union(cyl(1.75, Z_DESSUS, Z_DESSUS + SW1[3], SW1[0], SW1[1])))
    bx0, bx1, by0, by1, bz, be = BATTERIE
    batterie = pave(bx0, bx1, by0, by1, Z_DESSUS + bz, Z_DESSUS + bz + be)
    lora = cq.Workplane("YZ").circle(2.7).extrude(48).translate((-6, ANT_LORA[0], Z_DESSUS + 3.2))
    gps = pave(GPS[0] + 0.5, GPS[1] - 0.5, GPS[2] + 0.5, GPS[3] - 0.5, Z_HAUT - GPS[4], Z_HAUT - GPS[4] + 7)
    return carte, modules, batterie, lora, gps


if __name__ == "__main__":
    f, c, p = fond(), couvercle(), poussoir()
    ok = verifier(f, c)
    k = capot()
    v_k = k.intersect(c).val().Volume() + k.intersect(p).val().Volume()
    print(("  ok   " if v_k < 1e-3 else "  FAUX ") + f"capot posé sur le couvercle, poussoir libre ({v_k:.4f} mm³)")
    ok &= v_k < 1e-3
    for x, y in VIS_CAPOT:
        loin = all(not _dans(x, y, b, D_BOSSAGE / 2) for n, b in DESSUS.items() if n not in ("J4 USB-C",))
        bx0, bx1, by0, by1, bz, be = BATTERIE
        hors_bat = not (bx0 - 3 < x < bx1 + 3 and by0 - 3 < y < by1 + 3)
        hors_lora = abs(y - ANT_LORA[0]) > ANT_LORA[1] / 2 + D_BOSSAGE / 2 or x > 70
        hors_usb = not _dans(x, y, DESSUS["J4 USB-C"], D_BOSSAGE / 2) or Z_BOSSAGE > Z_DESSUS + 3.2 + 0.5
        bon = loin and hors_bat and hors_lora and hors_usb
        print(("  ok   " if bon else "  FAUX ") + f"bossage du capot ({x} ; {y}) libre des composants, batterie, antenne LoRa")
        ok &= bon
        g = all(not (xa - 2.5 < x < xb + 2.5) for xa, xb in SANGLES)
        print(("  ok   " if g else "  FAUX ") + f"tête de vis du capot ({x} ; {y}) hors des gorges")
        ok &= g
    prise_capot = Z_HAUT + CAPOT[0] - L_VIS
    print(("  ok   " if Z_BOSSAGE <= prise_capot <= Z_JOINT - 4 else "  FAUX ")
          + f"vis du capot : pointe à Z {prise_capot:.1f}, dans le bossage (bas à {Z_BOSSAGE:.1f})")
    ok &= Z_BOSSAGE <= prise_capot <= Z_JOINT - 4
    dep = Z_HAUT + POUSSOIR[3] - (Z_HAUT + CAPOT[0])
    print(("  ok   " if dep >= 0.8 else "  FAUX ") + f"poussoir dépassant du capot de {dep:.1f} mm")
    ok &= dep >= 0.8
    print(("  ok   " if all(xb <= GPS[0] - CAPOT[3] or xa >= GPS[1] + CAPOT[3] for xa, xb in SANGLES) else "  FAUX ")
          + "gorges des sangles hors du dôme")
    v_p = p.intersect(c).val().Volume() + p.intersect(f).val().Volume()
    print(("  ok   " if v_p < 1e-3 else "  FAUX ") + f"poussoir libre dans son guide ({v_p:.4f} mm³)")
    ok &= v_p < 1e-3
    if "--verifier" in sys.argv:
        sys.exit(0 if ok else 1)
    sorties = (("fond", f), ("couvercle", c.rotate((0, 0, 0), (1, 0, 0), 180)),
               ("poussoir", p.translate((-SW1[0], -SW1[1], -(Z_DESSUS + SW1[3])))),
               ("capot", k.translate((0, 0, -Z_HAUT))))
    for nom, s in sorties:
        cq.exporters.export(s, os.path.join(ICI, f"{nom}.stl"), tolerance=0.02, angularTolerance=0.1)
        cq.exporters.export(s, os.path.join(ICI, f"{nom}.step"))
    carte, modules, batterie, lora, gps = maquette()
    pieces = [("fond", f, "#8f9aa6", 0), ("carte", carte, "#2f6b1a", 1), ("modules", modules, "#c9ccd1", 1),
              ("batterie", batterie, "#e2c25b", 1.6), ("lora", lora, "#2C2C2C", 1.3),
              ("couvercle", c, "#e3dccb", 2.6), ("gps", gps, "#185FA5", 3.4), ("poussoir", p, "#D85A30", 2.2), ("capot", k, "#d8d2bd", 4.4)]
    vues(pieces, os.path.join(ICI, "boitier_eclate.png"), 14)
    vues(pieces, os.path.join(ICI, "boitier_monte.png"), 0)
    print("STL, STEP et vues écrits dans", ICI)
