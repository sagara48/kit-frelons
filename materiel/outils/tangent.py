# iles de cuivre qui se touchent par un point ou presque (< 0,05 mm) : liaison douteuse ou court-circuit douteux
import sys, glob; sys.path.insert(0, '/home/claude/fab/outils')
from gbr import couche
from shapely.strtree import STRtree
def tangents(base, seuil=0.05):
    out = []
    for f in sorted(glob.glob(base + '-*_Cu.g*')):
        g = couche(f); t = STRtree(g)
        for i, p in enumerate(g):
            for j in t.query(p.buffer(seuil)):
                j = int(j)
                if j > i and p.distance(g[j]) < seuil:
                    from shapely.ops import nearest_points
                    a, b = nearest_points(p, g[j])
                    out.append((f.split('-')[-1], round(a.x, 2), round(a.y, 2), round(p.distance(g[j]), 3)))
    return out
if __name__ == '__main__':
    for b in sys.argv[1:]:
        r = tangents(b); print(b.split('/')[-1], len(r)); [print('   ', x) for x in r[:20]]
