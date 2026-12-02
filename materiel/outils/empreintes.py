"""Empreintes corrigees pour les prochaines revisions des cartes (complete fp.py, qui reste tel qu'utilise jusqu'ici).

Corrections tirees du controle du 2 decembre 2026 (voir materiel/BROCHAGE.md) :
- USB-C HRO TYPE-C-31-M-12 (C165948) : ordre reel des petites pastilles ; les deux D+ et les deux D- reunis
  (jamais D+ avec D-) ; une resistance par CC (CC1 et CC2 separes) ; SBU laisses libres.
- LED 0603 et diodes (SOD-323, SMA) : trait de cathode en serigraphie.
- Bouton 6 x 6 CMS (TS-1102S) : signaux sur deux pastilles en DIAGONALE. Le bouton marche alors quel que soit le
  sens des liaisons internes (pattes d'un meme cote ou pattes face a face reliees) ; les deux autres pastilles ne
  servent qu'a tenir le bouton. Ecartement des pastilles : a confirmer sur la fiche et la reponse de PCBWay.

Utilisation :
    import fp, empreintes
    F = fp.make(p); E = empreintes.make(p)
    E.usb_c("J1", x, y, ouverture="gauche", cc1="CC1", cc2="CC2", dp="USB_DP", dm="USB_DM")
    E.led0603("LED1", "LEDA", "GND", x, y, rot=90)
Lancer ce fichier seul fait les controles de l'ordre des pastilles dans les 4 orientations.
"""
import math
from shapely.geometry import box, Point, Polygon, LineString

# ---------------------------------------------------------------- geometrie commune
# Repere local : ouverture (ou anode, ou broche 1) vers le BAS (-y), x vers la droite, vue de dessus.
ORIENT = {"bas": 0, "droite": 90, "haut": 180, "gauche": 270}   # vers ou pointe l'ouverture -> rotation (sens direct)


def _rot(u, v, deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a)
    return (round(u * c - v * s, 6), round(u * s + v * c, 6))


def _place(cx, cy, deg, u, v):
    du, dv = _rot(u, v, deg); return (cx + du, cy + dv)


def _wh(w, h, deg):
    return (w, h) if deg % 180 == 0 else (h, w)


# ---------------------------------------------------------------- USB-C 16 broches (HRO TYPE-C-31-M-12)
# Vue de dessus, ouverture vers le bas : de gauche a droite
#   GND(A1/B12) VBUS(A4/B9) SBU2(B8) CC1(A5) D-(B7) D+(A6) D-(A7) D+(B6) SBU1(A8) CC2(B5) VBUS(B4/A9) GND(B1/A12)
USBC_ORDRE = ["GND", "VBUS", "SBU2", "CC1", "DM", "DP", "DM", "DP", "SBU1", "CC2", "VBUS", "GND"]
USBC_X = [-3.25, -2.45, -1.75, -1.25, -0.75, -0.25, 0.25, 0.75, 1.25, 1.75, 2.45, 3.25]
USBC_PAD_V = 6.655          # rang de pastilles, compte depuis le bord de carte cote ouverture (comme sur le toit chef)


def make(p):
    PARTS = p.parts

    def usb_c(ref, x, y, ouverture="bas", cc1="CC1", cc2="CC2", dp="USB_DP", dm="USB_DM", vbus="VBUS", gnd="GND",
              sbu1=None, sbu2=None):
        """(x, y) = milieu du bord de carte sous l'ouverture. cc1/cc2 : deux signaux DISTINCTS, une resistance chacun
        (5,1 kOhm vers la masse pour recevoir le 5 V). dp/dm : D+ et D- (None = pastilles libres).
        Renvoie {nom: [(x, y), ...]} des pastilles (cles GND, VBUS, CC1, CC2, DP, DM, SBU1, SBU2)."""
        if cc1 == cc2: raise ValueError("USB-C : CC1 et CC2 doivent avoir chacun leur resistance (signaux distincts)")
        deg = ORIENT[ouverture]
        net = {"GND": gnd, "VBUS": vbus, "CC1": cc1, "CC2": cc2, "DP": dp or f"NC_{ref}_DP", "DM": dm or f"NC_{ref}_DM",
               "SBU1": sbu1 or f"NC_{ref}_SBU1", "SBU2": sbu2 or f"NC_{ref}_SBU2"}
        P = {}
        for nom, u in zip(USBC_ORDRE, USBC_X):
            w = 0.6 if nom in ("GND", "VBUS") else 0.3
            pt = _place(x, y, deg, u, USBC_PAD_V)
            p.pad(net[nom], *pt, *_wh(w, 1.45, deg)); P.setdefault(nom, []).append(pt)
        # pattes du blindage (fentes metallisees, a la masse) et ergots
        for u in (-4.32, 4.32):
            for v, l in ((5.74, 1.7), (1.57, 1.2)):
                pt = _place(x, y, deg, u, v)
                if hasattr(p, "slot"):
                    p.slot(gnd, *pt, *_wh(0.6, l, deg), pad=0.4)      # meme appel que le toit chef (pcb.py)
                else:   # pcblib sans fentes : trou rond metallise (a remplacer par une fente avant fabrication)
                    p.thtpad(gnd, *pt, 0.6, 1.4)
        for u in (-2.89, 2.89): p.hole(*_place(x, y, deg, u, 5.21), 0.65)
        c = _place(x, y, deg, 0, 3.65)
        PARTS.append((ref, *c, (deg + 180) % 360, "top"))
        bw, bh = _wh(8.94, 7.3, deg); p.silk(box(c[0] - bw / 2, c[1] - bh / 2, c[0] + bw / 2, c[1] + bh / 2).exterior.buffer(0.08))
        return P

    def _cathode(x, y, deg, u_cath, demi_larg):
        """trait de cathode en serigraphie, en dehors des pastilles, du cote u_cath"""
        a = _place(x, y, deg, u_cath, -demi_larg); b = _place(x, y, deg, u_cath, demi_larg)
        p.silk(LineString([a, b]).buffer(0.12, cap_style=2))

    def _dipole(ref, anode, cathode, x, y, rot, d, pw, ph, cadre, marque):
        """composant a 2 pastilles : anode a gauche (u = -d), cathode a droite (u = +d) en rot 0"""
        P = {"A": _place(x, y, rot, -d, 0), "K": _place(x, y, rot, d, 0)}
        p.pad(anode, *P["A"], *_wh(pw, ph, rot)); p.pad(cathode, *P["K"], *_wh(pw, ph, rot))
        PARTS.append((ref, x, y, rot, "top"))
        bw, bh = _wh(cadre[0], cadre[1], rot)
        p.silk(box(x - bw / 2, y - bh / 2, x + bw / 2, y + bh / 2).exterior.buffer(0.08))
        _cathode(x, y, rot, marque, cadre[1] / 2)
        return P

    def led0603(ref, anode, cathode, x, y, rot=0):
        """LED 0603 : anode a gauche, cathode a droite (rot 0) ; trait de cathode. Le CPL suit le sens LCSC
        (cathode = broche 1 sur la plupart des LED 0603 : verifier la photo de pose)."""
        return _dipole(ref, anode, cathode, x, y, rot, 0.8, 0.9, 1.0, (2.8, 1.4), 1.6)

    def led0805(ref, anode, cathode, x, y, rot=0):
        return _dipole(ref, anode, cathode, x, y, rot, 0.95, 1.0, 1.3, (3.5, 2.0), 1.95)

    def sod323(ref, anode, cathode, x, y, rot=0):
        """1N4148WS, BAT54WS... (SOD-323) : cathode a droite (rot 0), trait de cathode"""
        return _dipole(ref, anode, cathode, x, y, rot, 1.15, 0.8, 0.6, (3.2, 1.6), 1.85)

    def sma_diode(ref, anode, cathode, x, y, rot=0):
        """SS34 (DO-214AC / SMA) : cathode a droite (rot 0), trait de cathode"""
        return _dipole(ref, anode, cathode, x, y, rot, 2.0, 2.5, 1.7, (6.6, 3.0), 3.6)

    # ecartement du TS-1102S : a confirmer (fiche + reponse PCBWay). Pattes : 8,6 mm hors tout.
    TACT_X, TACT_Y, TACT_PW, TACT_PH = 3.85, 2.25, 1.5, 1.2

    def bouton6x6(ref, net_a, net_b, x, y, rot=0):
        """Bouton 6 x 6 CMS a 4 pattes. net_a en haut a gauche, net_b en bas a droite (diagonale) : marche quel que
        soit le sens des liaisons internes. Les 2 autres pastilles sont libres (tenue mecanique)."""
        coins = {"HG": (-TACT_X, TACT_Y), "HD": (TACT_X, TACT_Y), "BG": (-TACT_X, -TACT_Y), "BD": (TACT_X, -TACT_Y)}
        net = {"HG": net_a, "BD": net_b, "HD": f"NC_{ref}_HD", "BG": f"NC_{ref}_BG"}
        P = {}
        for k, (u, v) in coins.items():
            P[k] = _place(x, y, rot, u, v); p.pad(net[k], *P[k], *_wh(TACT_PW, TACT_PH, rot))
        PARTS.append((ref, x, y, rot, "top"))
        p.silk(box(x - 3.1, y - 3.1, x + 3.1, y + 3.1).exterior.buffer(0.08)); p.silk(Point(x, y).buffer(1.8).exterior.buffer(0.08))
        return P

    return type("Empreintes", (), {k: staticmethod(v) for k, v in locals().items() if callable(v) and not k.startswith("_")})


# ---------------------------------------------------------------- controles
if __name__ == "__main__":
    class Faux:
        def __init__(s): s.parts, s.pads, s.holes = [], [], []
        def pad(s, net, x, y, w, h, **k): s.pads.append((net, round(x, 3), round(y, 3), w, h))
        def thtpad(s, net, x, y, hole, pad, square=False): s.pads.append((net, x, y, pad, pad))
        def hole(s, x, y, d): s.holes.append((x, y, d))
        def silk(s, g, layer="top"): pass

    # 1) USB-C, ouverture en bas : ordre de la fiche HRO de gauche a droite
    p = Faux(); E = make(p); P = E.usb_c("J1", 0, 0, "bas", cc1="CC1", cc2="CC2", dp="DP", dm="DM")
    rang = sorted([q for q in p.pads if q[2] == USBC_PAD_V], key=lambda q: q[1])
    noms = [q[0] for q in rang]
    attendu = ["GND", "VBUS", "NC_J1_SBU2", "CC1", "DM", "DP", "DM", "DP", "NC_J1_SBU1", "CC2", "VBUS", "GND"]
    assert noms == attendu, noms
    # 2) memes pastilles dans les 4 orientations (rotation d'un ensemble rigide)
    ref = {(n, round(x, 3), round(y, 3)) for n, x, y, *_ in p.pads}
    for o, deg in ORIENT.items():
        q = Faux(); make(q).usb_c("J1", 0, 0, o, cc1="CC1", cc2="CC2", dp="DP", dm="DM")
        tourne = {(n, *(round(c, 3) for c in _rot(x, y, -deg))) for n, x, y, *_ in q.pads}
        assert tourne == ref, o
        # chaque D+ voisin d'un D-, jamais deux D+ (ou deux D-) relies entre eux par erreur de nom
        assert sum(n == "DP" for n, *_ in q.pads) == 2 and sum(n == "DM" for n, *_ in q.pads) == 2
    try:
        make(Faux()).usb_c("J2", 0, 0, cc1="CC", cc2="CC"); raise SystemExit("ECHEC : CC communs acceptes")
    except ValueError:
        pass
    # 3) bouton : signaux en diagonale
    p = Faux(); B = make(p).bouton6x6("SW1", "GND", "BTN", 0, 0)
    assert B["HG"][0] < 0 < B["HG"][1] and B["BD"][0] > 0 > B["BD"][1]
    for rot in (0, 90, 180, 270):
        q = Faux(); make(q).bouton6x6("SW1", "GND", "BTN", 0, 0, rot)
        a = [(x, y) for n, x, y, *_ in q.pads if n == "GND"][0]; b = [(x, y) for n, x, y, *_ in q.pads if n == "BTN"][0]
        assert abs(a[0] + b[0]) < 1e-6 and abs(a[1] + b[1]) < 1e-6, rot          # opposes par le centre
    # 4) LED : cathode a droite en rot 0, en bas en rot 270
    p = Faux(); L = make(p).led0603("D1", "A", "K", 0, 0)
    assert L["K"][0] > L["A"][0]
    p = Faux(); L = make(p).led0603("D1", "A", "K", 0, 0, 270)
    assert L["K"][1] < L["A"][1]
    print("empreintes : USB-C (ordre HRO, 4 orientations), bouton en diagonale, LED/diodes : OK")
