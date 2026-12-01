# compare la connectivite de deux versions d'une carte : memes groupes de pastilles, sauf les ajouts attendus
import sys, glob; sys.path.insert(0, '/home/claude/fab/outils')
import nets
from gbr import regions
def groupes(base):
    L, ile, uf, holes = nets.analyser(base)
    pts = []
    for s, f in (('F', 'F_Paste.gtp'), ('B', 'B_Paste.gbp'), ('F', 'F_Mask.gts'), ('B', 'B_Mask.gbs')):
        for g in glob.glob(base + '-' + f):
            for p in regions(g):
                c = p.representative_point(); pts.append((s, round(c.x, 2), round(c.y, 2)))
    for x, y, d in holes:
        if d and d >= 0.6: pts.append(('B', round(x, 2), round(y, 2)))
    lab = {}
    for s, x, y in set(pts):
        i = ile(s, x, y); lab[(s, x, y)] = uf.f(i) if i else ('seul', s, x, y)
    return lab
def comparer(a, b):
    A, B = groupes(a), groupes(b)
    com = [k for k in A if k in B]
    pb = 0
    for i in range(len(com)):
        for j in range(i + 1, len(com)):
            ka, kb = com[i], com[j]
            if (A[ka] == A[kb]) != (B[ka] == B[kb]):
                pb += 1
                if pb < 15: print('  DIFF', ka, kb, 'avant', A[ka] == A[kb], 'apres', B[ka] == B[kb])
    print('pastilles communes', len(com), 'differences', pb)
if __name__ == '__main__': comparer(sys.argv[1], sys.argv[2])
