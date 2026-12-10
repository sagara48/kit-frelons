import sys, glob, csv, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # le gbr.py du depot, pas une copie d'ailleurs
from gbr import *
from shapely.geometry import Point
from shapely.strtree import STRtree

class UF:
    def __init__(s): s.p = {}
    def f(s, a):
        s.p.setdefault(a, a)
        while s.p[a] != a: s.p[a] = s.p[s.p[a]]; a = s.p[a]
        return a
    def u(s, a, b): s.p[s.f(a)] = s.f(b)

def analyser(base):
    L = {k: couche(glob.glob(base + '-' + f)[0]) for k, f in [('F', 'F_Cu.gtl'), ('I1', 'In1_Cu.g2'), ('I2', 'In2_Cu.g3'), ('B', 'B_Cu.gbl')] if glob.glob(base + '-' + f)}
    trees = {k: STRtree(v) for k, v in L.items()}
    uf = UF()
    def ile(k, x, y):
        pt = Point(x, y)
        for i in trees[k].query(pt):
            if L[k][i].buffer(1e-4).contains(pt): return (k, int(i))
        return None
    holes = percages(base + '-PTH.drl')
    for x, y, d in holes:
        ids = [ile(k, x, y) for k in L]
        ids = [i for i in ids if i]
        for a in ids[1:]: uf.u(ids[0], a)
        for a in ids: uf.f(a)
    for k in L:
        for i in range(len(L[k])): uf.f((k, i))
    return L, ile, uf, holes

def pads(base):
    out = []
    for p in regions(glob.glob(base + '-F_Paste.gtp')[0]):
        c = p.centroid; out.append((round(c.x, 3), round(c.y, 3), p))
    return out

def centroides(path):
    r = {}
    for row in csv.DictReader(open(path)):
        r[row['Designator']] = (float(row['Mid X'].replace('mm', '')), float(row['Mid Y'].replace('mm', '')), row['Layer'], float(row['Rotation']))
    return r
