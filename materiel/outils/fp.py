"""Empreintes partagees (reprises du recepteur portatif V2) pour les cartes de l'unite de toit."""
from shapely.geometry import box, Point
from types import SimpleNamespace


def make(p):
    PARTS = p.parts
    T = p.trace_
    def TB(net, pts, w=None): p.trace_(net, pts, w, layer="bot")
    def V(net, x, y): p.via(net, x, y)
    def gnd(x, y): p.via("GND", x, y)
    def v33(x, y): p.via("3V3", x, y)

    def r0805(ref, n1, n2, x, y, rot=0):
        d, pw, ph = 0.95, 1.0, 1.3
        for net, s in ((n1, -1), (n2, 1)):
            px, py = (x + s * d, y) if rot == 0 else (x, y + s * d)
            w, h = (pw, ph) if rot == 0 else (ph, pw)
            p.pad(net, px, py, w, h)
        PARTS.append((ref, x, y, rot, "top"))
        g = box(x - 1.75, y - 1.0, x + 1.75, y + 1.0) if rot == 0 else box(x - 1.0, y - 1.75, x + 1.0, y + 1.75)
        p.silk(g.exterior.buffer(0.08))

    def r0603(ref, n1, n2, x, y, rot=0):
        d, pw, ph = 0.8, 0.9, 1.0
        for net, s in ((n1, -1), (n2, 1)):
            px, py = (x + s * d, y) if rot == 0 else (x, y + s * d)
            w, h = (pw, ph) if rot == 0 else (ph, pw)
            p.pad(net, px, py, w, h)
        PARTS.append((ref, x, y, rot, "top"))
        g = box(x - 1.4, y - 0.7, x + 1.4, y + 0.7) if rot == 0 else box(x - 0.7, y - 1.4, x + 0.7, y + 1.4)
        p.silk(g.exterior.buffer(0.08))

    def r0402(ref, n1, n2, x, y, rot=0):
        d, pw, ph = 0.5, 0.5, 0.6
        for net, sg in ((n1, -1), (n2, 1)):
            px, py = (x + sg * d, y) if rot == 0 else (x, y + sg * d)
            w, h = (pw, ph) if rot == 0 else (ph, pw)
            p.pad(net, px, py, w, h)
        PARTS.append((ref, x, y, rot, "top"))

    def sot23(ref, n1, n2, n3, x, y):
        P = {1: (x - 0.95, y - 1.05), 2: (x + 0.95, y - 1.05), 3: (x, y + 1.05)}
        for k, net in ((1, n1), (2, n2), (3, n3)): p.pad(net, *P[k], 0.8, 1.0)
        PARTS.append((ref, x, y, 0, "top")); p.silk(box(x - 0.8, y - 0.7, x + 0.8, y + 0.7).exterior.buffer(0.08)); return P

    def sot235(ref, nets, x, y):
        """SOT-23-5 : 1,2,3 en bas (G->D), 4,5 en haut (D->G)"""
        P = {1: (x - 0.95, y - 1.3), 2: (x, y - 1.3), 3: (x + 0.95, y - 1.3), 4: (x + 0.95, y + 1.3), 5: (x - 0.95, y + 1.3)}
        for k, net in nets.items(): p.pad(net, *P[k], 0.55, 1.1)
        PARTS.append((ref, x, y, 0, "top")); p.silk(box(x - 1.5, y - 0.75, x + 1.5, y + 0.75).exterior.buffer(0.08)); p.silk(Point(x - 0.95, y - 2.2).buffer(0.15)); return P

    def sot236(ref, nets, x, y, rot=0):
        """SOT-23-6 ; rot 0 : pins 1-3 en bas (G->D), 4-6 en haut (D->G)."""
        P = {}
        for k in range(3):
            d = -0.95 + 0.95 * k
            if rot == 0: P[k + 1] = (x + d, y - 1.3); P[6 - k] = (x + d, y + 1.3)
            else:        P[k + 1] = (x - 1.3, y - d); P[6 - k] = (x + 1.3, y - d)
        pw, ph = (0.55, 1.1) if rot == 0 else (1.1, 0.55)
        for k, net in nets.items(): p.pad(net, *P[k], pw, ph)
        PARTS.append((ref, x, y, rot, "top"))
        g = box(x - 1.5, y - 0.75, x + 1.5, y + 0.75) if rot == 0 else box(x - 0.75, y - 1.5, x + 0.75, y + 1.5)
        p.silk(g.exterior.buffer(0.08)); p.silk(Point(P[1][0] - (0.9 if rot else 0.0), P[1][1] - (0.0 if rot else 0.9)).buffer(0.15)); return P

    def tssop8(ref, nets, x, y):
        """TSSOP-8 (0,65) : 1-4 en bas G->D a y-2.85 ; 5-8 en haut D->G (FS8205A : 1 D, 2-3 S1, 4 G1, 5 G2, 6-7 S2, 8 D)"""
        P = {}
        for k in range(4): P[1 + k] = (x - 0.975 + 0.65 * k, y - 2.85); P[8 - k] = (x - 0.975 + 0.65 * k, y + 2.85)
        for k, net in nets.items(): p.pad(net, *P[k], 0.45, 1.4)
        PARTS.append((ref, x, y, 0, "top")); p.silk(box(x - 1.6, y - 2.0, x + 1.6, y + 2.0).exterior.buffer(0.08)); p.silk(Point(x - 1.9, y - 2.6).buffer(0.2)); return P

    def soic8(ref, nets, x, y):
        """SOIC-8 / SOP-8 (1,27) : 1-4 en bas G->D a y-2.7 ; 5-8 en haut D->G"""
        P = {}
        for k in range(4):
            px = x - 1.905 + 1.27 * k; P[k + 1] = (px, y - 2.7); P[8 - k] = (px, y + 2.7)
        for k, net in nets.items(): p.pad(net, *P[k], 0.6, 1.6)
        PARTS.append((ref, x, y, 0, "top")); p.silk(box(x - 2.5, y - 1.8, x + 2.5, y + 1.8).exterior.buffer(0.08)); p.silk(Point(x - 2.9, y - 2.2).buffer(0.25)); return P

    def hdr(ref, nets, x, y, vertical=True, pad=1.6):
        for i, net in enumerate(nets):
            px, py = (x, y + i * 2.54) if vertical else (x + i * 2.54, y)
            p.thtpad(net, px, py, 1.0, pad, square=(i == 0))
        n = len(nets); PARTS.append((ref, x if vertical else x + (n - 1) * 1.27, y + (n - 1) * 1.27 if vertical else y, 90 if vertical else 0, "top"))
        g = box(x - 1.27, y - 1.27, x + 1.27, y + (n - 1) * 2.54 + 1.27) if vertical else box(x - 1.27, y - 1.27, x + (n - 1) * 2.54 + 1.27, y + 1.27)
        p.silk(g.exterior.buffer(0.08))

    def e73(ref, MX, MY, NET):
        """E73-2G4M08S1CX (13 x 18, IPEX en haut). Colonne gauche 1 (haut) .. 10 (bas) ; colonne droite 26 (bas) .. 43 (haut) ;
        rangee basse : castellations 11..25 impaires, interieur 12..24 paires ; interieur droit 28..42."""
        def mp(x, y): return (MX + 13.0 - x, MY + 18.0 - y)
        E = {}
        for k in range(8):  E[11 + 2 * k] = (13 - (2.06 + 1.27 * k), 17.6, 0.65, 0.8)
        for k in range(7):  E[12 + 2 * k] = (13 - (2.69 + 1.27 * k), 15.9, 0.8, 0.8)
        for k in range(10): E[[26, 27, 29, 31, 33, 35, 37, 39, 41, 43][k]] = (0.4, 18 - (2.60 + 1.27 * k), 0.8, 0.65)
        for k in range(8):  E[28 + 2 * k] = (2.1, 18 - (4.505 + 1.27 * k), 0.8, 0.8)
        for k in range(10): E[10 - k] = (12.6, 18 - (2.60 + 1.27 * k), 0.8, 0.65)
        MP = {}
        for n, (x, y, w, h) in E.items():
            MP[n] = mp(x, y); p.pad(NET.get(n, f"NC_{ref}_{n}"), *MP[n], w, h)
        PARTS.append((ref, MX + 6.5, MY + 9.0, 180, "top"))
        p.silk(box(MX, MY, MX + 13, MY + 18).exterior.buffer(0.1)); p.text("IPEX", MX + 6.5, MY + 15.5, 0.6)
        p.silk(Point(MP[1][0] - 1.0, MP[1][1] + 0.9).buffer(0.3))
        return MP

    def e22(ref, CX, CY, NET, rot=0):
        """E22-900M22S (Ebyte, LCSC C411293), 14 x 20 mm, 22 demi-trous au pas de 1,27 sur les 2 grands cotes.
        Repris de l'empreinte EasyEDA/LCSC (verifiee contre une 2e empreinte independante et la photo du manuel v1.3).
        rot 0 (vue de dessus, y vers le haut) : cote DROIT 1 (bas) .. 11 (haut), groupe 1-3 isole en bas ;
        cote GAUCHE 12 (haut) .. 22 (bas), groupe 20-22 (GND ANT GND) isole en bas ; IPEX du module en bas a gauche.
        Pastilles 1,8 x 0,9 centrees sur le bord du module (x = +-7). rot 180 : tourne d'un demi-tour."""
        Y = {1: -9.0, 2: -7.73, 3: -6.46, 4: -0.89, 5: 0.38, 6: 1.65, 7: 2.92, 8: 4.19, 9: 5.46, 10: 6.73, 11: 8.0}
        OFF = {n: (7.0, y) for n, y in Y.items()}
        OFF.update({23 - n: (-7.0, y) for n, y in Y.items()})   # 22 en face de 1, 12 en face de 11
        s = 1 if rot == 0 else -1
        MP = {}
        for n, (dx, dy) in OFF.items():
            MP[n] = (CX + s * dx, CY + s * dy); p.pad(NET.get(n, f"NC_{ref}_{n}"), *MP[n], 1.8, 0.9)
        PARTS.append((ref, CX, CY, rot, "top"))
        p.silk(box(CX - 7.0, CY - 10.0, CX + 7.0, CY + 10.0).exterior.buffer(0.1))
        p.silk(Point(CX + s * 8.4, CY + s * -9.0).buffer(0.3))                    # repere broche 1
        p.text("IPEX 868", CX - s * 4.6, CY - s * 6.0, 0.5)
        return MP

    def ufl(ref, net, cx, cy, rot=90):
        """U.FL-R-SMT : rot 90 -> signal a droite ; rot 0 -> signal en haut ; rot 270 -> signal a gauche"""
        if rot == 0:
            p.pad(net, cx, cy + 1.525, 1.0, 1.05); p.pad("GND", cx - 1.475, cy, 1.05, 2.2); p.pad("GND", cx + 1.475, cy, 1.05, 2.2)
            sig = (cx, cy + 1.525)
        else:
            s = 1 if rot == 90 else -1
            p.pad(net, cx + s * 1.525, cy, 1.05, 1.0); p.pad("GND", cx, cy - 1.475, 2.2, 1.05); p.pad("GND", cx, cy + 1.475, 2.2, 1.05)
            sig = (cx + s * 1.525, cy)
        PARTS.append((ref, cx, cy, rot, "top")); p.silk(box(cx - 1.3, cy - 1.3, cx + 1.3, cy + 1.3).exterior.buffer(0.08))
        return sig

    def sma_edge_top(ref, net, x, yedge):
        """SMA femelle bord de carte (SMA-KWE901), bord HAUT de la carte a y = yedge ; pattes de masse dessus + dessous"""
        yc = yedge - 1.8
        p.pad(net, x, yc, 1.6, 2.8)
        for dx in (-3.0, 3.0):
            p.pad("GND", x + dx, yc, 2.0, 2.8); p.pad("GND", x + dx, yc, 2.0, 2.8, layer="bot")
            gnd(x + dx, yc - 1.0); gnd(x + dx, yc + 0.4)
        PARTS.append((ref, x, yc, 0, "top"))
        return (x, yc - 1.4)

    def ph6_bottom(ref, nets, xc, yedge=0.0):
        """JST PH 2,0 mm 6 broches CMS entree laterale (S6B-PH-SM4-TB, C265405), ouverture vers le bord BAS (y = yedge).
        nets[0] = broche 1 (a droite, x = xc + 5) ... nets[5] = broche 6 (a gauche, x = xc - 5)."""
        yc = yedge + 4.6
        P = {}
        for i, net in enumerate(nets):
            P[i + 1] = (xc + 5 - 2 * i, yc + 2.85); p.pad(net, *P[i + 1], 1.0, 3.5)
        for s in (-1, 1): p.pad("GND", xc + s * 7.35, yc - 2.9, 1.5, 3.4)
        PARTS.append((ref, xc, yc, 180, "top")); p.silk(box(xc - 7.95, yc - 4.4, xc + 7.95, yc + 3.2).exterior.buffer(0.08))
        return P

    def ph6_top(ref, nets, xc, yedge):
        """Meme connecteur, ouverture vers le bord HAUT (y = yedge). nets[0] = broche 1 (a gauche, x = xc - 5)."""
        yc = yedge - 4.6
        P = {}
        for i, net in enumerate(nets):
            P[i + 1] = (xc - 5 + 2 * i, yc - 2.85); p.pad(net, *P[i + 1], 1.0, 3.5)
        for s in (-1, 1): p.pad("GND", xc + s * 7.35, yc + 2.9, 1.5, 3.4)
        PARTS.append((ref, xc, yc, 0, "top")); p.silk(box(xc - 7.95, yc - 3.2, xc + 7.95, yc + 4.4).exterior.buffer(0.08))
        return P

    def lna_sky65405(ref, LX, LY):
        """SKY65405-21 (DFN-6 1,5) tourne 180 : droite haut->bas = RF_IN(3), GND(2), VEN(1) ; gauche haut->bas = RF_OUT(4), GND(5), VCC(6)"""
        LP = {3: (LX + 0.7, LY + 0.5), 2: (LX + 0.7, LY), 1: (LX + 0.7, LY - 0.5), 4: (LX - 0.7, LY + 0.5), 5: (LX - 0.7, LY), 6: (LX - 0.7, LY - 0.5)}
        LN = {1: "LNA_VEN", 2: "GND", 3: "RF_IN", 4: "RF_OUT", 5: "GND", 6: "LNA_VCC"}
        for k, (x, y) in LP.items(): p.pad(LN[k], x, y, 0.55, 0.25)
        p.pad("GND", LX, LY, 0.5, 1.0); gnd(LX, LY); T("GND", [LP[2], (LX + 0.25, LY)], 0.15); T("GND", [LP[5], (LX - 0.25, LY)], 0.15)
        PARTS.append((ref, LX, LY, 180, "top")); p.silk(box(LX - 0.85, LY - 0.85, LX + 0.85, LY + 0.85).exterior.buffer(0.08)); p.silk(Point(LX + 1.2, LY - 0.9).buffer(0.12))
        return LP

    return SimpleNamespace(**{k: v for k, v in locals().items() if callable(v)})
