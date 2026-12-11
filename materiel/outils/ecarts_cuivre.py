#!/usr/bin/env python3
"""Ecarts de cuivre plus petits que le minimum annonce au fabricant (5 mil), avec le reseau de chaque cote.

Question de PCBWay du 11 decembre 2026 sur le toit chef (W1173826AS3FR13) : « the IC spacing is very tight and short
circuits may occur », avec la proposition de rogner une pastille de 1 mil. Il s'agit du connecteur USB-C J1 : 0,07 mm
entre la pastille d'une patte du capot et celle de la broche de masse voisine, aux deux bouts du connecteur. Les deux
pastilles sont a la masse : un pont entre elles est sans effet, et le fabricant peut rogner l'une ou l'autre.
Le meme dessin de connecteur se retrouve sur le portatif et sur le dos de l'ecran.

    python3 ecarts_cuivre.py               # les cinq cartes
    python3 ecarts_cuivre.py --verifier    # erreur si un ecart trop petit separe deux reseaux differents, ou si l'inventaire change
"""
import sys, os, math
H = os.path.dirname(os.path.abspath(__file__)); M = os.path.join(H, "..")
sys.path.insert(0, H)
import verifier_brochages as vb
from shapely.strtree import STRtree
from shapely.ops import nearest_points

MIL = 0.0254
MINI = 5 * MIL          # « min track/space 5/5 mil » dans les notices envoyees a PCBWay
# (carte, Gerber, placement, nombre d'ecarts attendus sous le minimum : tous entre deux cuivres a la masse, a un connecteur USB-C)
CARTES = [
    ("Toit chef V1.1", "toit_chef/gerber_v11/toit_chef_v11", "toit_chef/toit_chef_centroid.csv", 2),
    ("Portatif V2.1.3", "portatif/gerber_v213/recepteur_v213", "portatif/recepteur_v21_centroid.csv", 2),
    ("Dos de l'ecran V1.1", "dos_ecran/gerber_v11/dos_ecran_v11", "dos_ecran/dos_ecran_centroid.csv", 4),
    ("Nacelle", "nacelle/gerber/nacelle_drone", "nacelle/nacelle_drone_centroid.csv", 0),
    ("Toit voie", "toit_voie/gerber/toit_voie", "toit_voie/toit_voie_centroid.csv", 0),
]
COUCHES = {"F": "dessus", "I1": "L2", "I2": "L3", "B": "dessous"}


def ecarts(C, mini=MINI):
    """[(couche, ecart en mm, (x, y), reseau, reseau)] pour chaque paire d'iles de cuivre plus proches que mini"""
    out = []
    for k, G in C.L.items():
        t = STRtree(G)
        for i, g in enumerate(G):
            for j in t.query(g.buffer(mini)):
                j = int(j)
                if j <= i: continue
                d = g.distance(G[j])
                if d < mini - 1e-6:
                    p, _ = nearest_points(g, G[j])
                    out.append((k, d, (p.x, p.y), C.uf.f((k, i)), C.uf.f((k, j))))
    return sorted(out, key=lambda e: (e[0], e[2]))


def connecteur(C, k, xy, portee=6.0):
    """connecteur (repere en J) le plus proche du point, sur la face de la couche"""
    J = [(math.hypot(v[0] - xy[0], v[1] - xy[1]), r) for r, v in C.cpl.items() if r.startswith("J") and v[2] == (k == "B")]
    d, r = min(J, default=(1e9, None))
    return r if d <= portee else None


def controler(cartes=CARTES, mini=MINI):
    ok = True
    for nom, base, cpl, attendu in cartes:
        C = vb.Carte(os.path.join(M, base), os.path.join(M, cpl))
        reseau = lambda g: "masse" if g == C.GND else "3,3 V" if g == C.V33 else "autre reseau"
        E = ecarts(C, mini)
        print(f"{nom} : {len(E)} ecart(s) de cuivre sous {mini / MIL:.1f} mil ({mini:.3f} mm)")
        for k, d, (x, y), a, b in E:
            j = connecteur(C, k, (x, y))
            meme = a == b
            print(f"   {COUCHES[k]} : {d * 1000:.0f} um ({d / MIL:.2f} mil) en ({x:.2f}, {y:.2f}), entre {reseau(a)} et {reseau(b)}"
                  f"{' : meme reseau, un pont est sans effet' if meme else ' : RESEAUX DIFFERENTS'}{f' ; connecteur {j}' if j else ''}")
            if not meme or a != C.GND or j is None: ok = False
        if len(E) != attendu: ok = False; print(f"   ECART : {attendu} attendu(s)")
    return ok


if __name__ == "__main__":
    ok = controler()
    print("Aucun ecart sous le minimum ne separe deux reseaux differents : ils sont tous entre deux pastilles de masse d'un "
          "connecteur USB-C." if ok else "ECART : un espacement trop petit separe deux reseaux, ou l'inventaire a change.")
    if "--verifier" in sys.argv and not ok: sys.exit(1)
