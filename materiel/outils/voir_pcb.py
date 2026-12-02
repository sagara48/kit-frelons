"""Rendu de controle d'un PCB pcblib (cuivre dessus / dessous, nets etiquetes)."""
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon as MP
import numpy as np
def voir(p, out, zone=None, errs=()):
    fig, axs = plt.subplots(1, 2, figsize=(24, 13))
    cols = plt.cm.tab20(np.linspace(0, 1, 20))
    for ax, (nom, nets) in zip(axs, (("dessus", p.top_nets), ("dessous", p.bot_nets))):
        for i, (n, g) in enumerate(sorted(nets.items())):
            c = (0.85, 0.85, 0.85, 1) if n == "GND" else cols[i % 20]
            for q in getattr(g, "geoms", [g]):
                if q.is_empty or q.geom_type != "Polygon": continue
                ax.add_patch(MP(list(q.exterior.coords), fc=c, ec="k", lw=0.3))
                for h in q.interiors: ax.add_patch(MP(list(h.coords), fc="w", ec="k", lw=0.3))
                if n != "GND" and q.area > 0.02:
                    pt = q.representative_point(); ax.text(pt.x, pt.y, n, fontsize=6, ha="center", va="center")
        for x, y, n in p.vias: ax.add_patch(plt.Circle((x, y), p.via_d / 2, fc="k"))
        ax.plot(*p.edge.exterior.xy, "k-", lw=1)
        for e in errs:
            if len(e) >= 6: ax.plot([e[4][0], e[5][0]], [e[4][1], e[5][1]], "r-", lw=3); ax.plot(*e[4], "ro", ms=10, mfc="none")
        x0, y0, x1, y1 = zone or (0, 0, p.w, p.h)
        ax.set_xlim(x0, x1); ax.set_ylim(y0, y1); ax.set_aspect("equal"); ax.grid(True, lw=0.3); ax.set_title(nom)
        ax.set_xticks(np.arange(x0, x1, 0.5)); ax.set_yticks(np.arange(y0, y1, 0.5)); ax.tick_params(labelsize=6)
    plt.tight_layout(); plt.savefig(out, dpi=100); plt.close()
