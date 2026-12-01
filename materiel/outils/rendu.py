import sys, glob; sys.path.insert(0, '/home/claude/fab/outils')
from gbr import *
from PIL import Image, ImageDraw
def dessiner(base, out, s=16, couches=(('F_Cu.gtl',(200,120,40)),('F_Silkscreen.gto',(255,255,255))), box=None, miroir=False):
    edge = couche(glob.glob(base + '-F_Mask.gts')[0])
    W = H = 0
    allp = []
    for L, c in couches:
        f = glob.glob(base + '-' + L)[0]
        geo = couche(f) if 'Cu' in L or 'Silk' in L else regions(f)
        allp.append((geo, c))
    xs = [b for g, c in allp for p in g for b in (p.bounds[0], p.bounds[2])]; ys = [b for g, c in allp for p in g for b in (p.bounds[1], p.bounds[3])]
    x0, y0, x1, y1 = box or (min(xs), min(ys), max(xs), max(ys))
    im = Image.new('RGB', (int((x1 - x0) * s), int((y1 - y0) * s)), (10, 30, 10)); d = ImageDraw.Draw(im)
    T = lambda x, y: (((x1 - x) if miroir else (x - x0)) * s, (y1 - y) * s)
    for g, c in allp:
        for p in g:
            d.polygon([T(*q) for q in p.exterior.coords], fill=c)
            for h in p.interiors: d.polygon([T(*q) for q in h.coords], fill=(10, 30, 10))
    im.save(out)
if __name__ == '__main__':
    pass
