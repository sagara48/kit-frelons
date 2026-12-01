# Chargeur 6 places rev2 -> rev2.1 : separe les pistes de mesure des places 5 et 6 (court-circuit PA1/PA2 sous la carte)
import sys, shutil, glob, os
sys.path.insert(0, '/home/claude/fab/outils')
from gbr import couche
from ecrire import ecrire_gerber, piste, rond
from shapely.geometry import Polygon, Point
from shapely.ops import unary_union
SRC = '/home/claude/fab/z/W1173826AS3FR19_chargeur6v3_gerber_rev2'
DST = '/home/claude/fab/chg_v2/chargeur6v3_gerber_rev2.1'
os.makedirs(DST, exist_ok=True)
for f in glob.glob(SRC + '/*'): shutil.copy(f, DST)
P = DST + '/chargeur6v3-B_Cu.gbl'
g = couche(P)
old = [i for i in g if i.buffer(1e-3).contains(Point(59.6, 42.5)) or i.buffer(1e-3).contains(Point(60.8, 42.5))]
assert len(old) == 1, len(old)
old = old[0]
pour = max(g, key=lambda q: q.area)
# le couloir degage autour des anciennes pistes reste vide (il est partage avec les autres places)
W, ISO, VIA = 0.3, 0.4, 0.8
p5 = [(59.6, 42.5), (59.6, 35.0), (65.5, 35.0), (65.5, 24.4)]     # place 5
p6 = [(60.8, 42.5), (60.8, 36.6), (76.5, 36.6), (76.5, 24.4)]     # place 6
n5 = unary_union([piste(p5, W), rond(*p5[0], VIA), rond(*p5[-1], VIA)])
n6 = unary_union([piste(p6, W), rond(*p6[0], VIA), rond(*p6[-1], VIA)])
assert n5.distance(n6) > 0.3, n5.distance(n6)
autres = [i for i in g if i is not old and i is not max(g, key=lambda q: q.area)]
pour = pour.difference(unary_union([n5, n6]).buffer(ISO, join_style=1))
for a in autres: assert a.distance(n5) > 0.2 and a.distance(n6) > 0.2, ('trop pres', a.bounds)
ecrire_gerber(P, unary_union([pour] + autres + [n5, n6]), 'Copper,L2,Bot')
print('ok, ecart entre places 5 et 6 :', round(n5.distance(n6), 2), 'mm')
# ecart de 0,10 mm entre le cuivre du dessous et une pastille de J3 : porte a 0,25 mm
g = couche(P)
modif = True
while modif:
    modif = False
    for a in g:
        for b in g:
            if a is not b and a.area >= b.area and 0 < a.distance(b) < 0.12:
                print('ecart elargi pres de', tuple(round(v, 1) for v in b.bounds))
                g = [q for q in g if q is not a] + [a.difference(b.buffer(0.25))]
                modif = True; break
        if modif: break
ecrire_gerber(P, unary_union(g), 'Copper,L2,Bot')
