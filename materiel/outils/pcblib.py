"""Mini bibliotheque de CAO : geometrie shapely -> Gerber X2 + Excellon, DRC, connectivite."""
import os, math, zipfile
from shapely.geometry import Point, LineString, Polygon, box
from shapely.ops import unary_union
from shapely import affinity
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties

class PCB:
    def __init__(self, w, h, clr=0.127, trace=0.12, via_d=0.25, via_p=0.5, radius=0.8):
        self.w, self.h, self.clr, self.trace = w, h, clr, trace
        self.via_d, self.via_p = via_d, via_p
        self.top, self.bot = {}, {}       # net -> [geom]
        self.mask_t, self.mask_b = [], []
        self.paste_t = []
        self.silk_t, self.silk_b = [], []
        self.tht, self.vias, self.npth = [], [], []
        self.edge = box(0, 0, w, h).buffer(-radius, join_style=1).buffer(radius, join_style=1)
        self.parts = []                   # (ref, x, y, rot, layer) pour le CPL

    # --- primitives ---
    def _add(self, layer, net, g):
        d = self.top if layer == "top" else self.bot
        d.setdefault(net, []).append(g)

    def pad(self, net, x, y, w, h, layer="top", paste=True):
        g = box(x - w / 2, y - h / 2, x + w / 2, y + h / 2)
        self._add(layer, net, g)
        (self.mask_t if layer == "top" else self.mask_b).append(g)
        if paste and layer == "top": self.paste_t.append(g)
        return g

    def pad_round(self, net, x, y, d, layer="top"):
        g = Point(x, y).buffer(d / 2, 32)
        self._add(layer, net, g)
        (self.mask_t if layer == "top" else self.mask_b).append(g)
        return g

    def trace_(self, net, pts, w=None, layer="top"):
        w = w or self.trace
        self._add(layer, net, LineString(pts).buffer(w / 2, cap_style=1, join_style=1))

    def via(self, net, x, y):
        self.vias.append((x, y, net))
        g = Point(x, y).buffer(self.via_p / 2, 24)
        self._add("top", net, g); self._add("bot", net, g)

    def thtpad(self, net, x, y, hole, pad, square=False):
        self.tht.append((x, y, hole, pad, net))
        g = box(x - pad / 2, y - pad / 2, x + pad / 2, y + pad / 2) if square else Point(x, y).buffer(pad / 2, 32)
        self._add("top", net, g); self._add("bot", net, g)
        self.mask_t.append(g); self.mask_b.append(g)

    def hole(self, x, y, d): self.npth.append((x, y, d))

    def silk(self, g, layer="top"): (self.silk_t if layer == "top" else self.silk_b).append(g)

    def text(self, s, x, y, size=0.8, anchor="c", layer="top", mirror=False):
        tp = TextPath((0, 0), s, size=size, prop=FontProperties(family="DejaVu Sans", weight="bold"))
        g = Polygon()
        for verts in tp.to_polygons():
            if len(verts) >= 3: g = g.symmetric_difference(Polygon(verts).buffer(0))
        minx, miny, maxx, maxy = g.bounds
        dx = {"c": -(minx + maxx) / 2, "l": -minx, "r": -maxx}[anchor]
        g = affinity.translate(g, dx, -(miny + maxy) / 2)
        if mirror: g = affinity.scale(g, -1, 1, origin=(0, 0))
        self.silk(affinity.translate(g, x, y), layer)

    # --- composants ---
    def r0402(self, ref, n1, n2, x, y, rot=0, layer="top"):
        d, pw, ph = 0.5, 0.5, 0.6
        for net, s in ((n1, -1), (n2, 1)):
            px, py = (x + s * d, y) if rot == 0 else (x, y + s * d)
            w, h = (pw, ph) if rot == 0 else (ph, pw)
            self.pad(net, px, py, w, h, layer)
        self.parts.append((ref, x, y, rot, layer))
        self.silk(box(x - 0.85, y - 0.5, x + 0.85, y + 0.5).exterior.buffer(0.05) if rot == 0 else
                  box(x - 0.5, y - 0.85, x + 0.5, y + 0.85).exterior.buffer(0.05), layer)

    def r0603(self, ref, n1, n2, x, y, rot=0, layer="top"):
        d, pw, ph = 0.75, 0.9, 1.0
        for net, s in ((n1, -1), (n2, 1)):
            px, py = (x + s * d, y) if rot == 0 else (x, y + s * d)
            w, h = (pw, ph) if rot == 0 else (ph, pw)
            self.pad(net, px, py, w, h, layer)
        self.parts.append((ref, x, y, rot, layer))

    # --- couches finales ---
    def finalize(self, bot_pour_net="GND", top_pour_net=None, pour_clr=0.25):
        self.top_nets = {n: unary_union(g) for n, g in self.top.items()}
        self.bot_nets = {n: unary_union(g) for n, g in self.bot.items()}
        def pour(nets, net, extra_keep):
            p = self.edge.buffer(-0.4)
            for n, g in nets.items():
                if n != net: p = p.difference(g.buffer(pour_clr))
            for x, y, d in self.npth: p = p.difference(Point(x, y).buffer(d / 2 + 0.5))
            p = p.buffer(-0.15).buffer(0.15)             # supprime les echardes
            # ne garde que les morceaux relies au reseau
            own = nets.get(net)
            parts = [q for q in getattr(p, "geoms", [p]) if own is not None and q.intersects(own.buffer(0.01))]
            return unary_union(parts + ([own] if own is not None else []))
        self.bot_cu = pour(self.bot_nets, bot_pour_net, None)
        if bot_pour_net in self.bot_nets: self.bot_nets[bot_pour_net] = self.bot_cu
        self.bot_cu = unary_union([self.bot_cu] + [g for n, g in self.bot_nets.items() if n != bot_pour_net])
        if top_pour_net:
            tp = pour(self.top_nets, top_pour_net, None)
            self.top_nets[top_pour_net] = tp
        self.top_cu = unary_union(list(self.top_nets.values()))

    def drc(self):
        errs = []
        for name, nets in (("top", self.top_nets), ("bot", self.bot_nets)):
            keys = list(nets)
            for i in range(len(keys)):
                for j in range(i + 1, len(keys)):
                    d = nets[keys[i]].distance(nets[keys[j]])
                    if d < self.clr: errs.append((name, keys[i], keys[j], round(d, 3)))
            for n, g in nets.items():
                if not g.within(self.edge.buffer(-0.2)): errs.append((name, n, "trop pres du bord"))
                for x, y, d in self.npth:
                    if g.distance(Point(x, y)) < d / 2 + 0.3: errs.append((name, n, "trop pres du trou", x, y))
        return errs

    def connectivity(self):
        """Chaque equipotentielle doit etre d'un seul tenant (top+bottom relies par vias/THT)."""
        import networkx as nx
        report = {}
        for net in set(self.top_nets) | set(self.bot_nets):
            G = nx.Graph()
            pieces = []
            for lay, nets in (("T", self.top_nets), ("B", self.bot_nets)):
                g = nets.get(net)
                if g is None: continue
                for k, p in enumerate(getattr(g, "geoms", [g])):
                    pieces.append((f"{lay}{k}", lay, p)); G.add_node(f"{lay}{k}")
            links = [Point(x, y) for x, y, n in self.vias if n == net] + \
                    [Point(x, y) for x, y, h, p, n in self.tht if n == net]
            for a in pieces:
                for b in pieces:
                    if a[0] < b[0] and a[1] != b[1]:
                        if any(a[2].contains(l) and b[2].contains(l) for l in links): G.add_edge(a[0], b[0])
            report[net] = nx.number_connected_components(G)
        return report

    # --- export ---
    def export(self, outdir, name):
        os.makedirs(outdir, exist_ok=True)
        fmt = lambda v: str(int(round(v * 1e6)))
        def region(p):
            c = list(p.coords)
            return "G36*\n" + f"X{fmt(c[0][0])}Y{fmt(c[0][1])}D02*\n" + \
                   "\n".join(f"X{fmt(x)}Y{fmt(y)}D01*" for x, y in c[1:]) + "\nG37*\n"
        def layer(fname, geom, func):
            polys = [p for p in getattr(geom, "geoms", [geom]) if not p.is_empty and p.geom_type == "Polygon"]
            polys.sort(key=lambda p: -p.area)
            out = "\n".join(["%FSLAX46Y46*%", "%MOMM*%", f"%TF.FileFunction,{func}*%", "%LPD*%", "G01*"]) + "\n"
            for p in polys:
                out += "%LPD*%\n" + region(p.exterior)
                for h in p.interiors: out += "%LPC*%\n" + region(h)
            open(f"{outdir}/{name}-{fname}", "w").write(out + "%LPD*%\nM02*\n")
        mask_t = unary_union([g.buffer(0.04) for g in self.mask_t])
        mask_b = unary_union([g.buffer(0.04) for g in self.mask_b])
        silk_t = unary_union(self.silk_t).difference(mask_t.buffer(0.1)).intersection(self.edge.buffer(-0.2)) if self.silk_t else Polygon()
        silk_b = unary_union(self.silk_b).difference(mask_b.buffer(0.1)).intersection(self.edge.buffer(-0.2)) if self.silk_b else Polygon()
        layer("F_Cu.gtl", self.top_cu, "Copper,L1,Top")
        layer("B_Cu.gbl", self.bot_cu, "Copper,L2,Bot")
        layer("F_Mask.gts", mask_t, "Soldermask,Top")
        layer("B_Mask.gbs", mask_b, "Soldermask,Bot")
        layer("F_Silkscreen.gto", silk_t, "Legend,Top")
        layer("B_Silkscreen.gbo", silk_b, "Legend,Bot")
        layer("F_Paste.gtp", unary_union(self.paste_t) if self.paste_t else Polygon(), "Paste,Top")
        c = list(self.edge.exterior.coords)
        open(f"{outdir}/{name}-Edge_Cuts.gm1", "w").write("\n".join(
            ["%FSLAX46Y46*%", "%MOMM*%", "%TF.FileFunction,Profile,NP*%", "%ADD10C,0.100000*%", "D10*", "G01*",
             f"X{fmt(c[0][0])}Y{fmt(c[0][1])}D02*"] + [f"X{fmt(x)}Y{fmt(y)}D01*" for x, y in c[1:]] + ["M02*"]) + "\n")
        def drill(fname, holes, plated):
            tools = sorted({round(d, 2) for _, _, d in holes})
            s = ["M48", f"; {'PLATED' if plated else 'NON-PLATED'}", "FMAT,2", "METRIC"] + \
                [f"T{i+1}C{d:.3f}" for i, d in enumerate(tools)] + ["%"]
            for i, d in enumerate(tools):
                s.append(f"T{i+1}"); s += [f"X{x:.3f}Y{y:.3f}" for x, y, dd in holes if round(dd, 2) == d]
            open(f"{outdir}/{name}-{fname}", "w").write("\n".join(s + ["M30"]) + "\n")
        drill("PTH.drl", [(x, y, self.via_d) for x, y, n in self.vias] + [(x, y, h) for x, y, h, p, n in self.tht], True)
        if self.npth: drill("NPTH.drl", self.npth, False)
        zf = f"{outdir}/../{name}_gerber_JLCPCB.zip"
        with zipfile.ZipFile(zf, "w", zipfile.ZIP_DEFLATED) as z:
            for f in sorted(os.listdir(outdir)):
                if f.startswith(name + "-"): z.write(f"{outdir}/{f}", f)
        return os.path.abspath(zf)

    def cpl(self, path, mirror_bottom=True):
        with open(path, "w") as f:
            f.write("Designator,Mid X,Mid Y,Layer,Rotation\n")
            for ref, x, y, rot, layer in self.parts:
                f.write(f"{ref},{x:.3f}mm,{y:.3f}mm,{'Top' if layer=='top' else 'Bottom'},{rot}\n")
