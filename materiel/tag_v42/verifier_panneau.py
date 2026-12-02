"""Relit les Gerber du panneau V4.2 et verifie, pour les 9 tags, que les pastilles sont reliees exactement
comme dans le schema du generateur (memes equipotentielles, aucune fusion entre signaux)."""
import sys, os, importlib.util
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, "..", "outils"))
import nets
from shapely.geometry import Point
sys.path.insert(0, HERE)
from panneau import tag, OFFS
p = tag()                                    # regles d'espacement et continuite du generateur (sortie si erreur)
pads = []
for g in p.mask_t:
    c = g.representative_point()
    net = [n for n, geo in p.top.items() if any(q.contains(c) for q in geo)]
    pads.append((c.x, c.y, net[0]))
L, ile, uf, holes = nets.analyser(os.path.join(HERE, "gerber", "tag_v42_panel_pcbway"))
err = 0
for k, (ox, oy) in enumerate(OFFS, 1):
    grp = {}
    for x, y, n in pads:
        i = ile("F", x + ox, y + oy)
        if i is None: print(f"tag {k}: pastille {n} ({x:.2f},{y:.2f}) sans cuivre"); err += 1; continue
        grp.setdefault(uf.f(i), set()).add(n)
    nets_par_groupe = {}
    for gid, ns in grp.items():
        if len(ns) > 1: print(f"tag {k}: court-circuit {sorted(ns)}"); err += 1
        for n in ns: nets_par_groupe.setdefault(n, set()).add(gid)
    for n, gs in nets_par_groupe.items():
        if len(gs) > 1 and not n.startswith("NC"): print(f"tag {k}: {n} coupe en {len(gs)} morceaux"); err += 1
print(f"{len(pads)} pastilles x {len(OFFS)} tags :", "OK" if not err else f"{err} erreurs")
sys.exit(1 if err else 0)
