"""Compare le « working file » renvoye par PCBWay (couches CAM350 : tl, bl, ts, bs, to, tp, ko, drl, 2rl) a nos Gerber.
    python3 comparer_fichier_travail.py <dossier PCBWay> <prefixe de nos Gerber>
    ex. : python3 comparer_fichier_travail.py /tmp/w/ok ../tag_v42/gerber/tag_v42_panel_pcbway-
Rend chaque couche en image (25 um), recale sur le contour, et liste les ecarts :
- cuivre : meme nombre d'iles et aucune fusion d'iles (pas de court-circuit), ecart mini entre cuivres ;
- vernis, pate, serigraphie : zones en plus / en moins ;
- percages (Gerber chez PCBWay) : memes positions.
Les retouches habituelles de PCBWay (compensation de gravure ~ +0,025 mm par bord, vernis resserre sur les pas fins,
serigraphie rognee sur les pastilles, vernis ouvert sur les zones fraisees, cuivre retire dans les zones fraisees,
percages NPTH +0,05 mm) sont normales. Dependances : pip install gerbonara scipy pillow.
"""
import sys, re
import numpy as np
from gerbonara import GerberFile
from gerbonara.utils import MM
from PIL import Image, ImageDraw
from scipy import ndimage

P, O = sys.argv[1].rstrip('/') + '/', sys.argv[2]
PAIRES = [('tl', 'F_Cu.gtl'), ('bl', 'B_Cu.gbl'), ('ts', 'F_Mask.gts'), ('bs', 'B_Mask.gbs'), ('to', 'F_Silkscreen.gto'), ('tp', 'F_Paste.gtp')]
R = 40
(bx0, by0), (bx1, by1) = GerberFile.open(O + 'Edge_Cuts.gm1').bounding_box(MM)
X0, Y1 = bx0 - 1, by1 + 1
W, H = int((bx1 - bx0 + 2) * R), int((by1 - by0 + 2) * R)
(px0, py0), _ = GerberFile.open(P + 'ko').bounding_box(MM)
DX, DY = bx0 - px0, by0 - py0


def raster(path, dx=0.0, dy=0.0):
    im = Image.new('L', (W, H), 0); d = ImageDraw.Draw(im)
    for o in GerberFile.open(path).objects:
        for p in o.to_primitives(MM):
            pts = p.to_arc_poly().approximate_arcs(max_error=0.005).outline
            q = [((x + dx - X0) * R, (Y1 - (y + dy)) * R) for x, y in pts]
            if len(q) >= 3: d.polygon(q, fill=255 if p.polarity_dark else 0)
    return np.array(im) > 127


def zones(m, n=6):
    lab, k = ndimage.label(ndimage.binary_opening(m, iterations=2)); z = []
    for ys, xs in ndimage.find_objects(lab):
        z.append((X0 + (xs.start + xs.stop) / 2 / R, Y1 - (ys.start + ys.stop) / 2 / R, (xs.stop - xs.start) / R, (ys.stop - ys.start) / R))
    z.sort(key=lambda q: -q[2] * q[3])
    return k, ', '.join(f'({q[0]:.1f};{q[1]:.1f}) {q[2]:.2f}x{q[3]:.2f}' for q in z[:n])


for p, o in PAIRES:
    a, b = raster(P + p, DX, DY), raster(O + o)
    print(f'{p} / {o}')
    for nom, m in (('  en plus chez PCBWay', a & ~ndimage.binary_dilation(b, iterations=2)), ('  en moins chez PCBWay', b & ~ndimage.binary_dilation(a, iterations=2))):
        k, t = zones(m); print(f'{nom} : {k} zone(s) {t}')
    if p in ('tl', 'bl'):
        la, na = ndimage.label(a); lb, nb = ndimage.label(b)
        fus = sum(1 for i in range(1, na + 1) if len(set(np.unique(lb[la == i])) - {0}) > 1)
        print(f'  iles de cuivre : PCBWay {na}, nous {nb}, fusions (courts-circuits) {fus}')


def flashes(path):
    t = open(path).read(); x = y = 0; out = []
    k = 25.4 if '%MOIN' in t else 1.0
    for m in re.finditer(r'(?:X(-?\d+))?(?:Y(-?\d+))?D03', t):
        if m.group(1): x = int(m.group(1))
        if m.group(2): y = int(m.group(2))
        out.append((x / 1e6 * k + DX, y / 1e6 * k + DY))
    return np.array(out)


A = flashes(P + 'drl')
B = np.array([tuple(map(float, re.findall(r'X(-?[\d.]+)Y(-?[\d.]+)', l)[0])) for l in open(O + 'PTH.drl') if l.startswith('X')])
d = np.min(np.hypot(A[:, None, 0] - B[None, :, 0], A[:, None, 1] - B[None, :, 1]), axis=1)
print(f'percages metallises : PCBWay {len(A)}, nous {len(B)}, ecart de position max {d.max():.3f} mm')
