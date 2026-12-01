# Platine de programmation rev2 -> rev2.1 : les pastilles GND (3, 5, 9) du connecteur Cortex J2 ne touchaient leurs vias
# de masse que par un point (bord de pastille tangent au cercle de la via) : ajout d'un pont de cuivre de 0,5 mm.
import sys, shutil, glob, os
sys.path.insert(0, '/home/claude/fab/outils')
from gbr import couche
from ecrire import ecrire_gerber, rect
from shapely.ops import unary_union
SRC = '/home/claude/fab/z/W1173826AS3FR17_prog_gerber_rev2'
DST = '/home/claude/fab/prog_v2/prog_gerber_rev2.1'
os.makedirs(DST, exist_ok=True)
for f in glob.glob(SRC + '/*'): shutil.copy(f, DST)
P = DST + '/prog-F_Cu.gtl'
ponts = [rect(x, 24.95, 0.5, 0.6) for x in (32.73, 34.0, 36.54)]
ecrire_gerber(P, unary_union(couche(P) + ponts), 'Copper,L1,Top')
print('ok')
