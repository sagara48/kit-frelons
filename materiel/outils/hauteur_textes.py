#!/usr/bin/env python3
"""Hauteur des textes d'une serigraphie ecrite en surfaces (cartes dessinees par script), a comparer au minimum du
fabricant. Question de PCBWay du 10 decembre 2026 sur le portatif : « all the silkscreen characters in your design
are too small in height to be printed ».

Un texte = des caracteres voisins poses sur la meme ligne de base ; sa hauteur = celle de son plus grand caractere
(majuscule ou chiffre) ; l'epaisseur d'un trait = deux fois la plus grande erosion qui laisse quelque chose.

    python3 hauteur_textes.py                       # cartes en fabrication et platine de programmation deja livree
    python3 hauteur_textes.py fichier.gto [...]     # autres fichiers
"""
import sys, os
H = os.path.dirname(os.path.abspath(__file__)); M = os.path.join(H, "..")
sys.path.insert(0, H)
import gbr

MINI = 0.8          # hauteur minimale d'un caractere lisible chez PCBWay (mm), trait de 0,15 mm
CARTES = [("portatif V2.1.3", "portatif/gerber_v213/recepteur_v213-F_Silkscreen.gto"),
          ("toit chef V1.1", "toit_chef/gerber_v11/toit_chef_v11-F_Silkscreen.gto"),
          ("toit voie", "toit_voie/gerber/toit_voie-F_Silkscreen.gto"),
          ("dos de l'ecran V1.1", "dos_ecran/gerber_v11/dos_ecran_v11-F_Silkscreen.gto"),
          ("platine de programmation rev2 (livree)", "programmation/gerber_rev2/prog-F_Silkscreen.gto")]


def epaisseur(p, pas=0.005):
    lo, hi = 0.0, 1.0
    while hi - lo > pas / 2:
        m = (lo + hi) / 2
        if p.buffer(-m).is_empty: hi = m
        else: lo = m
    return 2 * lo


def textes(path):
    """liste de textes : dict(x0, x1, y0, hauteur, n, trait)"""
    G = [p for p in gbr.couche(path) if 0.2 < p.bounds[3] - p.bounds[1] <= 1.5 and p.bounds[2] - p.bounds[0] <= 1.5]   # ni tirets ni contours
    lignes = []
    for p in sorted(G, key=lambda p: p.bounds[0]):
        b = p.bounds
        for r in lignes:
            if abs(r["y0"] - b[1]) < 0.13 and -0.2 <= b[0] - r["x1"] < 0.9:
                r["x1"] = max(r["x1"], b[2]); r["g"].append(p); break
        else:
            lignes.append(dict(y0=b[1], x0=b[0], x1=b[2], g=[p]))
    out = []
    for r in lignes:
        if len(r["g"]) < 2: continue
        h = [p.bounds[3] - p.bounds[1] for p in r["g"]]
        grand = r["g"][h.index(max(h))]
        out.append(dict(x0=r["x0"], x1=r["x1"], y0=r["y0"], hauteur=max(h), n=len(r["g"]), trait=epaisseur(grand)))
    return out


if __name__ == "__main__":
    fichiers = [(os.path.basename(f), f) for f in sys.argv[1:]] or [(n, os.path.join(M, f)) for n, f in CARTES]
    for nom, f in fichiers:
        T = textes(f)
        if not T: print(f"{nom} : aucun texte"); continue
        hs = sorted(t["hauteur"] for t in T); tr = sorted(t["trait"] for t in T)
        petits = sum(1 for h in hs if h < MINI - 1e-9)
        print(f"{nom} : {len(T)} textes, hauteur de {hs[0]:.2f} a {hs[-1]:.2f} mm (mediane {hs[len(hs) // 2]:.2f}), "
              f"trait median {tr[len(tr) // 2]:.2f} mm ; {petits} sous {MINI} mm")
        for lo, hi in ((0, 0.35), (0.35, 0.5), (0.5, 0.8), (0.8, 9)):
            k = sum(1 for h in hs if lo <= h < hi)
            if k: print(f"      de {lo:.2f} a {hi:.2f} mm : {k}" if hi < 9 else f"      {lo:.2f} mm et plus : {k}")
