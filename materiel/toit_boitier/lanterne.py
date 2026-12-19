#!/usr/bin/env python3
"""Lanterne du toit : coque imprimée qui abrite la carte chef, son accu 18650, les 4 cartes voie et leurs 4 antennes
directives 2,4 GHz (panneau 87 × 56 × 7 mm sur rotule, prise SMA mâle), posée sur le toit de la voiture par 4 aimants.

Pièces :
- socle : plaque de base, 4 voies à plat en moulinet (prise SMA vers l'extérieur), rails qui tiennent chaque antenne
  par ses deux chants (la prise SMA ne porte rien), 4 colonnes de la carte chef, rebord de la cloche, bossages des
  vis, passages des 4 aimants en pot (goujon M5), trous d'écoulement ;
- cloche : 4 parois et dessus, posée sur le socle et tenue par 8 vis M3 horizontales ; trou de la LED et guide du
  poussoir du bouton du chef ;
- poussoir : tige qui transmet l'appui du dessus de la cloche au bouton SW1 du chef.

Chaque antenne se visse sur sa voie, rotule pliée à 90° vers le haut, face marquée d'un rectangle vers l'extérieur.
La carte chef est en haut, sous le dessus de la cloche (antenne GPS vers le ciel), au-dessus des voies.

Repère : centre de la lanterne, Z = 0 sous le socle ; AV vers +Y, DR vers +X, AR vers -Y, GA vers -X.

    python3 lanterne.py            # contrôles, STL, STEP, vues
    python3 lanterne.py --verifier # contrôles seuls

SMA_ROTULE : distance entre le bord de la carte voie et l'axe de la rotule, antenne vissée à fond, mesurée à 36 mm
environ le 19 décembre (29,8 mm calculés avant mesure).
"""
import itertools
import math
import os
import sys

import cadquery as cq
from shapely.geometry import Point, box as sbox
from shapely import affinity

ICI = os.path.dirname(os.path.abspath(__file__))

# ---------------------------------------------------------------- cotes mesurées ou relevées
VOIE = (34.0, 53.0)                       # carte voie ; SMA J1 au milieu du bord Y = 53, à X = 20
VOIE_TROUS = [(3.5, 3.5), (30.5, 3.5), (3.5, 49.5), (30.5, 49.5)]   # NPTH Ø 3,2
VOIE_SMA_X = 20.0
VOIE_DESSOUS, VOIE_DESSUS = 3.0, 10.0     # broches des barrettes dessous ; barrettes + cavaliers dessus
CHEF = (112.0, 84.0)
CHEF_TROUS = [(3.5, 3.5), (108.5, 3.5), (3.5, 80.5), (108.5, 80.5)]
CHEF_SW1, CHEF_LED = (24.0, 41.0, 4.5), (35.0, 37.4)   # bouton (hauteur 4,5 mm), LED
CHEF_DESSUS = 21.5                        # support 18650 garni
EP = 1.6
ANT = dict(H=87.0, L=56.0, e=7.0, A=29.0, B=10.0, C=13.0, D=5.0)    # mesures du 19 décembre
SMA_ROTULE = 37.8                         # bord de la carte voie → axe de la rotule, antenne vissée : 36 mesurés le
                                          # 19 déc. ; 37,8 à l'essai du socle imprimé (trous des voies 1,8 mm trop vers l'antenne)

# ---------------------------------------------------------------- choix
FOND, PLOT_VOIE = 4.0, 5.0
MOULINET = (-33.5, 64.5)                  # voie AV : X de son bord gauche, Y de son bord SMA ; la fiche JST de chaque
                                          # voie (10 mm sous son bord intérieur) doit passer devant la voie voisine
FICHE_JST = (10.0, 24.0, 10.0)            # emprise de la fiche branchée sur J3 : X de la carte, longueur sous le bord
D_COL_CHEF = 8.0
JEU_ANT, RAIL = 1.2, (3.0, 1.6)           # jeu autour de l'antenne dans le rail ; profondeur de prise du chant, paroi
H_RAIL = 40.0                             # hauteur tenue de l'antenne
PAROI, PLAFOND, R_COIN = 2.4, 3.0, 12.0
JEU_CLOCHE, H_REBORD, EP_REBORD = 0.3, 10.0, 3.0
DETROMPEUR = (60.0, 5.0, 2.0)            # nervure de la cloche, côté AV seulement : X, largeur, saillie ; encoche du rebord
USB = (-62.0, 45.0, 20.4, 28.0, 25.0)   # traversée USB-C étanche (IP68, filetage M20) sur la paroi AR :
                                          # X, Z du centre, Ø du perçage, Ø de la collerette, profondeur intérieure
AIMANT = (4.5, 8.5, 4.5, 30.0, 43.6, 0.8)   # Ø passage (vis M4), Ø et profondeur du lamage de la tête, retrait
                                          # des coins, Ø et profondeur du logement sous le socle (aimant Ø 43 × 5, taraudé)

Z_VOIE = FOND + PLOT_VOIE                 # dessous des voies
Z_SMA = Z_VOIE + EP + 0.4                 # axe des prises SMA
Z_ANT_BAS = Z_SMA + ANT["B"]
Z_ANT_HAUT = Z_ANT_BAS + ANT["H"]
Z_PLAF_INT = Z_ANT_HAUT + 3.0
Z_CHEF = Z_PLAF_INT - 3.0 - CHEF_DESSUS - EP   # dessous de la carte chef
Z_HAUT = Z_PLAF_INT + PLAFOND

U_ROT = MOULINET[1] + SMA_ROTULE          # axe des rotules, compté depuis le centre
U_ANT = (U_ROT - ANT["D"], U_ROT - ANT["D"] + ANT["e"])   # dos et face de l'antenne
LAT_ANT = MOULINET[0] + VOIE_SMA_X        # décalage latéral de l'antenne AV (X)
U_RAIL = (U_ANT[0] - JEU_ANT - RAIL[1], U_ANT[1] + JEU_ANT + RAIL[1])
S_INT = max(U_RAIL[1], U_ROT + ANT["C"] / 2 + 1.0) + JEU_CLOCHE   # demi-côté intérieur : rails et rotule
S_EXT = S_INT + PAROI
CHEF_ORIG = (-CHEF[0] / 2, -CHEF[1] / 2)


# ---------------------------------------------------------------- outils
def pave(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0).translate(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))


def cyl(r, z0, z1, x, y):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((x, y, z0))


def carre(s, z0, z1, r):
    return cq.Workplane("XY").box(2 * s, 2 * s, z1 - z0).edges("|Z").fillet(r).translate((0, 0, (z0 + z1) / 2))


def tourne(p, k):
    """Quart de tour k (0 AV, 1 DR, 2 AR, 3 GA) d'un point (x, y) donné pour le côté AV."""
    x, y = p
    for _ in range(k):
        x, y = y, -x
    return x, y


def tourne_solide(s, k):
    return s.rotate((0, 0, 0), (0, 0, 1), -90 * k)


def voie_xy(p):
    """Point de la carte voie (repère de la carte) → lanterne, côté AV."""
    return MOULINET[0] + p[0], MOULINET[1] - VOIE[1] + p[1]


def chef_xy(p):
    return CHEF_ORIG[0] + p[0], CHEF_ORIG[1] + p[1]


COTES = ("AV", "DR", "AR", "GA")


# ---------------------------------------------------------------- pièces
def socle():
    s = carre(S_EXT, 0, FOND, R_COIN + PAROI)
    rebord = carre(S_INT - JEU_CLOCHE, FOND - 0.01, FOND + H_REBORD, R_COIN).cut(
        carre(S_INT - JEU_CLOCHE - EP_REBORD, FOND - 1, FOND + H_REBORD + 1, R_COIN - EP_REBORD))
    for k in range(4):   # le rebord s'ouvre devant chaque rotule
        rebord = rebord.cut(tourne_solide(pave(LAT_ANT - 10, LAT_ANT + 10, U_ROT - 10, S_EXT + 1, FOND, FOND + H_REBORD + 1), k))
    xd, ld, pd = DETROMPEUR
    rebord = rebord.cut(pave(xd - ld / 2 - 0.4, xd + ld / 2 + 0.4, S_INT - pd - 4, S_INT + 1, FOND, FOND + H_REBORD + 1))
    s = s.union(rebord)
    # repère AV sur le fond, visible cloche retirée
    s = s.cut(texte("AV", 10, (60.0, S_INT - 16, FOND - 0.6), 0.6))
    for k in range(4):
        el = None
        for p in VOIE_TROUS:
            x, y = tourne(voie_xy(p), k)
            c = cyl(3.2, FOND - 0.01, Z_VOIE, x, y).cut(cyl(1.25, 1.0, Z_VOIE + 1, x, y))
            el = c if el is None else el.union(c)
        s = s.union(el)
        # rails : chaque chant de l'antenne glisse dans une rainure
        for bord, sens in ((LAT_ANT - ANT["L"] / 2, -1), (LAT_ANT + ANT["L"] / 2, 1)):
            xa, xb = sorted((bord - sens * RAIL[0], bord + sens * (JEU_ANT / 2 + RAIL[1] + 2.0)))
            rail = pave(xa, xb, U_RAIL[0], U_RAIL[1], FOND - 0.01, Z_ANT_BAS + H_RAIL)
            fente = pave(*sorted((bord - sens * (RAIL[0] + 0.3), bord + sens * JEU_ANT / 2)),
                         U_ANT[0] - JEU_ANT, U_ANT[1] + JEU_ANT, Z_ANT_BAS - 0.5, Z_ANT_BAS + H_RAIL + 1)
            s = s.union(tourne_solide(rail.cut(fente), k))
        # bossages des vis de la cloche
        for v in vis_lat():
            x, y = tourne((v, S_INT), k)
            b = tourne_solide(pave(v - 5, v + 5, S_INT - JEU_CLOCHE - 9, S_INT - JEU_CLOCHE, FOND - 0.01, FOND + H_REBORD), k)
            s = s.union(b)
    for k in range(4):
        for v in vis_lat():
            trou = (cq.Workplane("XZ").circle(1.25).extrude(-12)
                    .translate((v, S_INT - 10, FOND + H_REBORD / 2)))
            s = s.cut(tourne_solide(trou, k))
    for p in CHEF_TROUS:
        x, y = chef_xy(p)
        s = s.union(cyl(D_COL_CHEF / 2, FOND - 0.01, Z_CHEF, x, y)).cut(cyl(1.25, Z_CHEF - 12, Z_CHEF + 1, x, y))
    for sx, sy in itertools.product((-1, 1), repeat=2):
        x, y = sx * (S_EXT - AIMANT[3]), sy * (S_EXT - AIMANT[3])
        s = s.union(cyl(8.0, FOND - 0.01, FOND + AIMANT[2], x, y))
        s = s.cut(cyl(AIMANT[0] / 2, -1, FOND + AIMANT[2] + 1, x, y))
        s = s.cut(cyl(AIMANT[1] / 2, FOND + AIMANT[2] - 3.5, FOND + AIMANT[2] + 1, x, y))   # tête de vis, dessus
        s = s.cut(cyl(AIMANT[4] / 2, -1, AIMANT[5], x, y))                                  # centrage de l'aimant
        xe, ye = sx * (S_EXT - 14), sy * (S_EXT - AIMANT[3] - 14)
        s = s.cut(cyl(1.5, -1, FOND + 1, xe, ye))           # écoulement
    return s


def texte(t, h, pos, ep):
    """Texte en creux à plat (lisible de dessus, avant vers +Y), posé à pos (centre, Z du bas)."""
    return cq.Workplane("XY").text(t, h, ep + 0.01, kind="bold", halign="center", valign="center").translate(pos)


def texte_paroi(t, h=16.0, ep=0.8, z=78.0):
    """Texte en creux sur la paroi AV, lisible de l'extérieur ; tourné ensuite vers les autres côtés."""
    s = cq.Workplane("XY").text(t, h, ep + 0.2, kind="bold", halign="center", valign="center")
    s = s.rotate((0, 0, 0), (1, 0, 0), 90).rotate((0, 0, 0), (0, 0, 1), 180)
    return s.translate((0, S_EXT - ep, z))


def vis_lat():
    """Positions latérales des vis de chaque paroi, loin de l'antenne et des coins."""
    return (LAT_ANT - ANT["L"] / 2 - 26, LAT_ANT + ANT["L"] / 2 + 22)


def cloche():
    c = carre(S_EXT, FOND, Z_HAUT, R_COIN + PAROI).cut(carre(S_INT, FOND - 1, Z_PLAF_INT, R_COIN))
    for k in range(4):
        for v in vis_lat():
            trou = cq.Workplane("XZ").circle(1.7).extrude(6).translate((v, S_EXT + 1, FOND + H_REBORD / 2))
            c = c.cut(tourne_solide(trou, k))
    x, y = chef_xy(CHEF_SW1[:2])
    c = c.union(cyl(5.0, Z_PLAF_INT - 6, Z_PLAF_INT + 0.01, x, y)).cut(cyl(2.6, Z_PLAF_INT - 7, Z_HAUT + 1, x, y))
    xl, yl = chef_xy(CHEF_LED)
    c = c.cut(cyl(1.5, Z_PLAF_INT - 1, Z_HAUT + 1, xl, yl))
    trav = cq.Workplane("XZ").circle(USB[2] / 2).extrude(-(PAROI + 2)).translate((USB[0], -S_EXT - 1, USB[1]))
    c = c.cut(trav)
    xd, ld, pd = DETROMPEUR
    c = c.union(pave(xd - ld / 2, xd + ld / 2, S_INT - pd, S_INT + 0.01, FOND, FOND + H_REBORD))
    for k, nom in enumerate(COTES):
        c = c.cut(tourne_solide(texte_paroi(nom), k))
    c = c.cut(texte("AVANT", 12, (0.0, S_INT - 45, Z_HAUT - 1.0), 1.0))
    # repère AV en creux sur le dessus
    fl = (cq.Workplane("XY").polyline([(-10, S_INT - 30), (10, S_INT - 30), (0, S_INT - 12)]).close()
          .extrude(1.0).translate((0, 0, Z_HAUT - 1.0)))
    return c.cut(fl)


def poussoir():
    x, y = chef_xy(CHEF_SW1[:2])
    z_bas = Z_CHEF + EP + CHEF_SW1[2]
    tige = cyl(2.3, z_bas, Z_HAUT + 1.0, x, y)
    collet = cyl(4.0, z_bas, z_bas + 1.5, x, y)
    return tige.union(collet)


# ---------------------------------------------------------------- contrôles
def empreintes():
    voies = [affinity.rotate(sbox(*voie_xy((0, 0)), *voie_xy(VOIE)), -90 * k, origin=(0, 0)) for k in range(4)]
    ants = [affinity.rotate(sbox(LAT_ANT - ANT["L"] / 2, U_ANT[0], LAT_ANT + ANT["L"] / 2, U_ANT[1]), -90 * k,
                            origin=(0, 0)) for k in range(4)]
    chef = sbox(*chef_xy((0, 0)), *chef_xy(CHEF))
    cols = [Point(*chef_xy(p)).buffer(D_COL_CHEF / 2) for p in CHEF_TROUS]
    return voies, ants, chef, cols


def verifier(so, cl, po):
    ok = True

    def dire(bon, t):
        nonlocal ok
        ok &= bool(bon)
        print(("  ok   " if bon else "  FAUX ") + t)

    print("Contrôles")
    voies, ants, chef, cols = empreintes()
    dire(min(a.distance(b) for a, b in itertools.combinations(voies, 2)) >= 3, "voies écartées d'au moins 3 mm")
    dire(min(c.distance(v) for c in cols for v in voies) >= 0.5, "colonnes du chef hors des voies")
    fiches = [affinity.rotate(sbox(*voie_xy((FICHE_JST[0], -FICHE_JST[2])), *voie_xy((FICHE_JST[1], 0))), -90 * k,
                              origin=(0, 0)) for k in range(4)]
    d_f = min(f.distance(v) for i, f in enumerate(fiches) for j, v in enumerate(voies) if i != j)
    dire(d_f >= 1.0, f"fiches JST branchées libres des voies voisines ({d_f:.1f} mm)")
    dire(min(f.distance(c) for f in fiches for c in cols) >= 1.0, "fiches JST libres des colonnes du chef")
    dire(min(a.distance(b) for a, b in itertools.combinations(ants, 2)) >= 3, "antennes sans contact entre elles")
    dire(min(a.distance(chef) for a in ants) >= 3, "chef loin des antennes (dans le plan)")
    dire(min(c.distance(a) for c in cols for a in ants) >= 3, "colonnes loin des antennes")
    dire(Z_CHEF > Z_VOIE + EP + VOIE_DESSUS + 3, f"chef au-dessus des voies ({Z_CHEF:.1f} mm)")
    dire(Z_CHEF + EP + CHEF_DESSUS <= Z_PLAF_INT - 2, "accu 18650 sous le plafond")
    v_cl = so.intersect(cl).val().Volume()
    dire(v_cl < 1e-3, f"socle et cloche sans chevauchement ({v_cl:.4f} mm³)")
    v_po = po.intersect(cl).val().Volume()
    dire(v_po < 1e-3, f"poussoir libre dans son guide ({v_po:.4f} mm³)")
    ant3d = None
    for k in range(4):
        a = tourne_solide(pave(LAT_ANT - ANT["L"] / 2, LAT_ANT + ANT["L"] / 2, U_ANT[0], U_ANT[1], Z_ANT_BAS, Z_ANT_HAUT), k)
        ant3d = a if ant3d is None else ant3d.union(a)
    v_a = ant3d.intersect(so).val().Volume() + ant3d.intersect(cl).val().Volume()
    dire(v_a < 1e-3, f"antennes logées sans toucher socle ni cloche ({v_a:.4f} mm³)")
    v3 = None
    for k in range(4):
        x0, y0 = voie_xy((0, 0))
        b = tourne_solide(pave(x0, x0 + VOIE[0], y0, y0 + VOIE[1], Z_VOIE - VOIE_DESSOUS, Z_VOIE + EP + VOIE_DESSUS), k)
        v3 = b if v3 is None else v3.union(b)
    for x, y in [tourne(voie_xy(p), k) for k in range(4) for p in VOIE_TROUS]:
        v3 = v3.cut(cyl(3.3, Z_VOIE - VOIE_DESSOUS - 1, Z_VOIE + 0.01, x, y))
    v_v = v3.intersect(so).val().Volume()
    dire(v_v < 1e-3, f"voies (et leurs broches) sans contact avec le socle hors des plots ({v_v:.4f} mm³)")
    for k in range(4):
        rot = tourne_solide(cq.Workplane("YZ").circle(ANT["C"] / 2 + 0.5).extrude(ANT["C"] + 1)
                            .translate((LAT_ANT - ANT["C"] / 2 - 0.5, U_ROT, Z_SMA)), k)
        v_r = rot.intersect(so).val().Volume() + rot.intersect(cl).val().Volume()
        dire(v_r < 1e-3, f"rotule {COTES[k]} libre ({v_r:.4f} mm³)")
    corps = cq.Workplane("XZ").circle(USB[3] / 2 + 1).extrude(-USB[4]).translate((USB[0], -S_INT, USB[1]))
    v_u = corps.intersect(so).val().Volume() + corps.intersect(ant3d).val().Volume()
    dire(v_u < 1e-3, f"traversée USB-C : corps et fiche intérieurs libres ({v_u:.4f} mm³)")
    dire(abs(USB[0]) + USB[3] / 2 < S_INT - R_COIN and USB[1] - USB[3] / 2 > FOND + H_REBORD,
         "collerette de la traversée sur une partie plane, au-dessus du rebord")
    dire(all(abs(-v - USB[0]) > USB[3] / 2 + 6 for v in vis_lat()), "traversée loin des vis de la paroi AR")
    dire(all(abs(v - DETROMPEUR[0]) > DETROMPEUR[1] / 2 + 6 for v in vis_lat())
         and abs(DETROMPEUR[0] - LAT_ANT) > ANT["L"] / 2 + 10, "détrompeur loin des vis et de la rotule AV")
    nerv = pave(DETROMPEUR[0] - 3, DETROMPEUR[0] + 3, S_INT - 2, S_INT, FOND, FOND + H_REBORD)
    autres = [tourne_solide(nerv, k).intersect(so).val().Volume() for k in (1, 2, 3)]
    dire(min(autres) > 1, "la cloche ne se pose que dans un sens (nervure bloquée sur DR, AR et GA)")
    m = (so.val().Volume() + cl.val().Volume() + po.val().Volume()) * 1.27e-3
    print(f"  info lanterne {2 * S_EXT:.0f} × {2 * S_EXT:.0f} × {Z_HAUT:.0f} mm ; masse imprimée pleine {m:.0f} g")
    print(f"  info axe des rotules à {U_ROT:.1f} mm du centre ; chef à Z {Z_CHEF:.1f} ; plafond à Z {Z_PLAF_INT:.1f}")
    print("Conforme" if ok else "NON CONFORME")
    return ok


# ---------------------------------------------------------------- vues
def maquette():
    m = []
    for k in range(4):
        x0, y0 = voie_xy((0, 0))
        m.append(("voie%d" % k, tourne_solide(pave(x0, x0 + VOIE[0], y0, y0 + VOIE[1], Z_VOIE, Z_VOIE + EP), k), "#2f6b1a"))
        m.append(("ant%d" % k, tourne_solide(pave(LAT_ANT - ANT["L"] / 2, LAT_ANT + ANT["L"] / 2, U_ANT[0], U_ANT[1],
                                                 Z_ANT_BAS, Z_ANT_HAUT), k), "#2C2C2C"))
        sma = (cq.Workplane("XZ").circle(3.2).extrude(-(U_ROT - MOULINET[1])).translate((LAT_ANT, MOULINET[1], Z_SMA)))
        m.append(("sma%d" % k, tourne_solide(sma, k), "#BA7517"))
    x0, y0 = chef_xy((0, 0))
    m.append(("chef", pave(x0, x0 + CHEF[0], y0, y0 + CHEF[1], Z_CHEF, Z_CHEF + EP), "#2f6b1a"))
    m.append(("accu", pave(-35, 35, 18, 40, Z_CHEF + EP, Z_CHEF + EP + CHEF_DESSUS), "#378ADD"))
    return m


def vues(pieces, chemin, cam_z=260):
    import vtk
    import matplotlib.colors as mc
    ren = vtk.vtkRenderer()
    ren.SetBackground(1, 1, 1)
    for n, s, col in pieces:
        fic = f"/tmp/lan_{n}.stl"
        cq.exporters.export(s, fic, tolerance=0.05, angularTolerance=0.2)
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
        ren.AddActor(a)
        e = vtk.vtkFeatureEdges()
        e.SetInputConnection(nm.GetOutputPort())
        e.BoundaryEdgesOn()
        e.FeatureEdgesOn()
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
    cam.SetFocalPoint(0, 0, 50)
    cam.SetPosition(-220, -330, cam_z)
    cam.SetViewUp(0, 0, 1)
    ren.ResetCamera()
    w = vtk.vtkRenderWindow()
    w.SetOffScreenRendering(1)
    w.AddRenderer(ren)
    w.SetSize(1300, 1100)
    w.Render()
    wf = vtk.vtkWindowToImageFilter()
    wf.SetInput(w)
    wf.Update()
    pw = vtk.vtkPNGWriter()
    pw.SetFileName(chemin)
    pw.SetInputConnection(wf.GetOutputPort())
    pw.Write()


if __name__ == "__main__":
    so, cl, po = socle(), cloche(), poussoir()
    ok = verifier(so, cl, po)
    if "--verifier" in sys.argv:
        sys.exit(0 if ok else 1)
    x, y = chef_xy(CHEF_SW1[:2])
    sorties = (("socle", so), ("cloche", cl.rotate((0, 0, 0), (1, 0, 0), 180)),
               ("poussoir", po.translate((-x, -y, -(Z_CHEF + EP + CHEF_SW1[2])))))
    for nom, s in sorties:
        cq.exporters.export(s, os.path.join(ICI, f"{nom}.stl"), tolerance=0.03, angularTolerance=0.15)
        cq.exporters.export(s, os.path.join(ICI, f"{nom}.step"))
    vues([("socle", so, "#8f9aa6")] + maquette(), os.path.join(ICI, "lanterne_interieur.png"))
    vues([("socle", so, "#8f9aa6"), ("cloche", cl, "#e3dccb")], os.path.join(ICI, "lanterne_fermee.png"))
    print("STL, STEP et vues écrits dans", ICI)
