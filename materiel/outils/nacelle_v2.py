# Nacelle V1 -> V1.1 : mesure de la LiPo (pont 1 M / 1 M + 100 nF sous la carte) vers P0.05 (AIN3)
import sys, shutil, glob, os, csv
sys.path.insert(0, '/home/claude/fab/outils')
from gbr import couche, regions
from ecrire import *
from shapely.geometry import Point
from shapely.ops import unary_union
SRC = '/home/claude/fab/z/nacelle_drone_original_files/nacelle_drone_original_files'
DST = '/home/claude/fab/nac_v2/nacelle_drone_v11'
os.makedirs(DST + '/gerber', exist_ok=True)
for f in glob.glob(SRC + '/gerber/*'): shutil.copy(f, DST + '/gerber/')
G = DST + '/gerber/nacelle_drone'
W, ISO, VIA, DRILL = 0.25, 0.3, 0.55, 0.2
V1, V2 = (67.5, 5.0), (52.6, 24.3)
P005 = (52.6, 28.4)
pad = lambda cx, cy: rect(cx, cy, 0.9, 0.95)
# --- composants (dessous)
RA, RB, CC = (57.0, 5.0), (51.0, 8.0), (51.0, 10.5)
pads_b = {'R4.1': pad(RA[0] - 0.775, RA[1]), 'R4.2': pad(RA[0] + 0.775, RA[1]),
          'R5.1': pad(RB[0] - 0.775, RB[1]), 'R5.2': pad(RB[0] + 0.775, RB[1]),
          'C5.1': pad(CC[0] - 0.775, CC[1]), 'C5.2': pad(CC[0] + 0.775, CC[1])}
bat_b = unary_union([rond(*V1, VIA), piste([V1, (RA[0] + 0.775, 5.0)], W), pads_b['R4.2']])
noeud_b = unary_union([pads_b['R4.1'], pads_b['R5.2'], pads_b['C5.2'], rond(*V2, VIA),
                       piste([(RA[0] - 0.775, 5.0), (52.6, 5.0), V2], W),
                       piste([(RB[0] + 0.775, RB[1]), (52.6, RB[1])], W), piste([(CC[0] + 0.775, CC[1]), (52.6, CC[1])], W)])
gnd_b = unary_union([pads_b['R5.1'], pads_b['C5.1']])
noeud_f = unary_union([rond(*V2, VIA), piste([V2, P005], W)])
bat_f = rond(*V1, VIA)

def retouche(path, fonction, isoles, masse, plan_pt):
    iles = couche(path)
    plan = [p for p in iles if p.buffer(1e-4).contains(Point(*plan_pt))][0]
    autres = [p for p in iles if p is not plan]
    nouv = unary_union(isoles)
    plan = plan.difference(nouv.buffer(ISO, join_style=1))
    g = unary_union([plan] + autres + isoles + [masse])
    ecrire_gerber(path, g, fonction)
    return g
retouche(G + '-B_Cu.gbl', 'Copper,L2,Bot', [bat_b, noeud_b], gnd_b, (60, 48))
retouche(G + '-F_Cu.gtl', 'Copper,L1,Top', [noeud_f, bat_f], Point(0, 0).buffer(0), (30, 45))
# masque et pate du dessous
def ajoute_regions(path, fonction, ajout):
    g = unary_union(couche(path) + ajout)
    ecrire_gerber(path, g, fonction)
ajoute_regions(G + '-B_Mask.gbs', 'Soldermask,Bot', [p.buffer(0.05, join_style=2) for p in pads_b.values()])
ajoute_regions(G + '-B_Paste.gbp', 'Paste,Bot', list(pads_b.values()))
# serigraphie du dessous : cadres des composants
cadre = lambda cx, cy: rect(cx, cy, 2.9, 1.5).difference(rect(cx, cy, 2.6, 1.2))
ajoute_regions(G + '-B_Silkscreen.gbo', 'Legend,Bot', [cadre(*RA), cadre(*RB), cadre(*CC)])
# percages : deux vias avec l'outil T1 (0,2 mm)
d = open(G + '-PTH.drl').read()
d = d.replace('T1\n', 'T1\n' + ''.join(f'X{x:.3f}Y{y:.3f}\n' for x, y in (V1, V2)), 1)
open(G + '-PTH.drl', 'w').write(d)
print('ok')
