"""Panneau PCBWay du tag V4.2 : reprend le panneau V4.1 (contour, languettes, cadre, mires, trous)
et remplace les 9 tags par la V4.2 (empreinte U1 corrigee).

python3 panneau.py  ->  gerber/, tag_v42_panel_BOM.csv, tag_v42_panel_centroid.csv, tag_v42_panel_pcbway.zip
"""
import sys, os, csv, shutil, zipfile, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "outils"); sys.path.insert(0, OUT)
from gbr import couche, percages
from shapely.geometry import box, Polygon
from shapely.ops import unary_union
from shapely import affinity

V41 = os.path.join(HERE, "..", "tag_v41", "gerber", "tag_v41_panel_pcbway")
NOM = "tag_v42_panel_pcbway"
TW, TH = 15.6, 8.0
OFFS = [(8.1 + 18.6 * i, 15.0 + 11.0 * j) for j in range(3) for i in range(3)]   # tag k = 1 + i + 3 j

def tag():
    import importlib.util
    spec = importlib.util.spec_from_file_location("tag_v42", os.path.join(HERE, "tag_v42.py"))
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    p = m.p
    p.finalize(bot_pour_net="GND", top_pour_net="GND", pour_clr=0.2)
    errs = p.drc(); bad = {k: v for k, v in p.connectivity().items() if v != 1 and not k.startswith("NC")}
    if errs or bad: sys.exit(f"tag V4.2 : DRC {errs} connectivite {bad}")
    return p

def ecrire(path, geom, func):
    fmt = lambda v: str(int(round(v * 1e6)))
    def region(r):
        c = list(r.coords)
        return "G36*\n" + f"X{fmt(c[0][0])}Y{fmt(c[0][1])}D02*\n" + "\n".join(f"X{fmt(x)}Y{fmt(y)}D01*" for x, y in c[1:]) + "\nG37*\n"
    polys = [q for q in getattr(geom, "geoms", [geom]) if not q.is_empty and q.geom_type == "Polygon"]
    polys.sort(key=lambda q: -q.area)
    s = "\n".join(["%FSLAX46Y46*%", "%MOMM*%", f"%TF.FileFunction,{func}*%", "%LPD*%", "G01*"]) + "\n"
    for q in polys:
        s += "%LPD*%\n" + region(q.exterior)
        for h in q.interiors: s += "%LPC*%\n" + region(h)
    open(path, "w").write(s + "%LPD*%\nM02*\n")

def main():
    p = tag()
    tmp = tempfile.mkdtemp()
    p.export(tmp + "/g", "t")
    gdir = os.path.join(HERE, "gerber"); shutil.rmtree(gdir, ignore_errors=True); os.makedirs(gdir)
    zone = unary_union([box(x - 0.05, y - 0.05, x + TW + 0.05, y + TH + 0.05) for x, y in OFFS])
    COUCHES = [("F_Cu.gtl", "Copper,L1,Top"), ("B_Cu.gbl", "Copper,L2,Bot"), ("F_Mask.gts", "Soldermask,Top"),
               ("B_Mask.gbs", "Soldermask,Bot"), ("F_Paste.gtp", "Paste,Top"), ("F_Silkscreen.gto", "Legend,Top"),
               ("B_Silkscreen.gbo", "Legend,Bot")]
    for f, func in COUCHES:
        cadre = [q for q in couche(f"{V41}-{f}") if not q.within(zone)]
        if f == "F_Silkscreen.gto":                       # titre du cadre : V4.1 -> V4.2
            cadre = [q for q in cadre if not (7.5 < q.centroid.y < 9.5)]
            p.silk_t = []; p.text("TAG V4.2 x9 FR4 0.2mm", 34.5, 8.5, 0.95)
            cadre += list(getattr(unary_union(p.silk_t), "geoms", [unary_union(p.silk_t)]))
        src = f"{tmp}/g/t-{f}"
        un = couche(src) if os.path.exists(src) else []
        tags = [affinity.translate(q, x, y) for x, y in OFFS for q in un]
        ecrire(f"{gdir}/{NOM}-{f}", unary_union(cadre + tags), func)
    shutil.copy(f"{V41}-Edge_Cuts.gm1", f"{gdir}/{NOM}-Edge_Cuts.gm1")
    shutil.copy(f"{V41}-NPTH.drl", f"{gdir}/{NOM}-NPTH.drl")
    trous = [(x + ox, y + oy, p.via_d) for ox, oy in OFFS for x, y, n in p.vias]
    s = ["M48", "; PLATED", "FMAT,2", "METRIC", f"T1C{p.via_d:.3f}", "%", "T1"] + [f"X{x:.3f}Y{y:.3f}" for x, y, d in trous] + ["M30"]
    open(f"{gdir}/{NOM}-PTH.drl", "w").write("\n".join(s) + "\n")

    # placement (origine = coin bas gauche du contour du panneau, mm)
    with open(os.path.join(HERE, "tag_v42_panel_centroid.csv"), "w", newline="") as fo:
        w = csv.writer(fo); w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
        for k, (ox, oy) in enumerate(OFFS, 1):
            for ref, x, y, rot, lay in p.parts:
                w.writerow([f"{ref}_{k}", f"{x + ox:.3f}mm", f"{y + oy:.3f}mm", "Top", rot])
    # nomenclature : celle de la V4.1 (memes composants), notes de pose mises a jour
    rows = list(csv.reader(open(os.path.join(HERE, "..", "tag_v41", "tag_v41_panel_BOM.csv"))))
    refs = {r for r, *_ in p.parts}
    for r in rows[1:]:
        base = {d.split("_")[0] for d in r[2].split(",")}
        if not base <= refs | {"BT1", "ANT"}: sys.exit(f"BOM : {base - refs} absent du tag V4.2")
        if r[4] == "nRF52820-CFAA-D-R7":
            r[9] = ("Rotation 270 in the CPL: ball A1 at the top right corner of the footprint, next to the silkscreen dot. "
                    "Footprint corrected in V4.2 (V4.1 was mirrored).")
    with open(os.path.join(HERE, "tag_v42_panel_BOM.csv"), "w", newline="") as fo:
        csv.writer(fo).writerows(rows)
    zf = os.path.join(HERE, NOM + ".zip")
    with zipfile.ZipFile(zf, "w", zipfile.ZIP_DEFLATED) as z:
        for f in sorted(os.listdir(gdir)): z.write(f"{gdir}/{f}", f"gerber/{f}")
        for f in ("tag_v42_panel_BOM.csv", "tag_v42_panel_centroid.csv", "README.txt"):
            if os.path.exists(os.path.join(HERE, f)): z.write(os.path.join(HERE, f), f)
    shutil.rmtree(tmp)
    print("ok", zf)

if __name__ == "__main__":
    main()
