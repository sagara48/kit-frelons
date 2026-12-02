"""Tag BLE rechargeable V4.2 - nRF52820 WLCSP-44 (2,531 mm, pas 0,35), pile ML414H.

Correction de la V4.1 : l'empreinte de U1 y etait en miroir (rangee A a droite ET colonne 1 en bas),
la puce ne pouvait pas etre posee. Ici l'empreinte est la vue de dessus de la fiche Nordic
(nRF52820 PS v1.5, figure 150 : A1 en haut a gauche, colonnes 1..7 vers la droite, rangees A..G
vers le bas) tournee de 90 degres dans le sens horaire : rangee A a droite, colonne 1 en haut,
bille A1 en haut a droite (point de serigraphie). Rotation de pose U1 = 270.

Partie gauche identique a la V4.1 (pile, R2, C20, pastilles du chargeur et du programmateur aux memes
positions). Billes C7 = P0.00 (phototransistor) et D7 = P0.01 (contact chargeur), comme le firmware
(firmware/boards/frelons/frelons_tag).
Tous les composants face avant ; face arriere = plan de masse. Passifs RF en 0201, autres en 0402.
"""
import sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "outils"))
from pcblib import PCB
from shapely.geometry import box, Point

W, H = 15.6, 8.0
p = PCB(W, H, clr=0.127, trace=0.10, via_d=0.2, via_p=0.45, radius=0.8)
T = p.trace_

# ---------------- U1 : billes (table Nordic, vue de dessus) ----------------
NORDIC = {  # bille -> fonction (nRF52820-CFAA, PS v1.5 section 7.1.2)
    "A1": "XC1", "A2": "XC2", "A3": "VDD", "A4": "VSS", "A5": "DEC4", "A6": "DCC", "A7": "DEC1",
    "B3": "P0.08", "B4": "P0.30", "B5": "P0.03", "B6": "P0.02", "B7": "VDD",
    "C1": "VSS_PA", "C2": "DEC6", "C4": "P0.29", "C5": "P0.28", "C6": "P0.04", "C7": "P0.00",
    "D3": "VSS", "D4": "VSS", "D5": "VSS", "D6": "P0.05", "D7": "P0.01",
    "E1": "ANT", "E2": "P0.17", "E3": "P0.16", "E4": "VSS", "E5": "VSS", "E6": "P0.06", "E7": "VDD",
    "F1": "DEC5", "F2": "P0.20", "F3": "P0.15", "F4": "P0.14", "F5": "VSS", "F6": "P0.07", "F7": "VDDH",
    "G1": "SWDIO", "G2": "SWDCLK", "G3": "P0.18", "G4": "D-", "G5": "D+", "G6": "DECUSB", "G7": "VBUS"}
NET = {"XC1": "XC1", "XC2": "XC2", "VDD": "VDD", "VDDH": "VDD", "VSS": "GND", "VSS_PA": "GND",
       "D-": "GND", "D+": "GND", "DEC4": "DEC46", "DEC6": "DEC46", "DEC1": "DEC1", "ANT": "ANT",
       "SWDIO": "SWDIO", "SWDCLK": "SWDCLK", "P0.00": "LUM", "P0.01": "DET"}
CX, CY, PAS = 9.15, 3.70, 0.35
ROWS = "ABCDEFG"
def bille_xy(name):
    r, c = ROWS.index(name[0]) + 1, int(name[1])
    return (round(CX + (4 - r) * PAS, 4), round(CY + (4 - c) * PAS, 4))
B = {}
for name, fn in NORDIC.items():
    B[name] = bille_xy(name)
    p.pad_round(NET.get(fn, "NC" + name), *B[name], 0.2)
p.parts.append(("U1", CX, CY, 270, "top"))
p.silk(box(CX - 1.42, CY - 1.42, CX + 1.42, CY + 1.42).exterior.buffer(0.05))
p.silk(Point(B["A1"][0] + 0.55, B["A1"][1] + 0.55).buffer(0.13))          # bille A1

def strip(a, b, w=0.2):
    (x1, y1), (x2, y2) = B[a], B[b]
    p._add("top", "GND", box(min(x1, x2) - w / 2, min(y1, y2) - w / 2, max(x1, x2) + w / 2, max(y1, y2) + w / 2))
# masses internes reunies (D3-D4-D5, E4-E5, F5, G4-G5 = D-/D+), sortie par la gauche
for a, b in (("D3", "D5"), ("E4", "E5"), ("D4", "E4"), ("F5", "E5"), ("G5", "F5"), ("G4", "G5")):
    strip(a, b)
T("GND", [B["G4"], (6.95, B["G4"][1])], w=0.2); p.via("GND", 6.85, B["G4"][1])

# ---------------- Partie gauche (identique V4.1) ----------------
p.pad("VBAT", 3.05, 7.2, 2.45, 1.0)
p.pad("GND", 2.6, 0.8, 1.4, 1.0); p.via("GND", 2.3, 0.8)
p.silk(Point(2.9, 4.0).buffer(2.4).exterior.buffer(0.05)); p.text("BT1", 1.2, 4.0, 0.45)
p.parts.append(("BT1", 2.9, 4.0, 90, "top"))                 # soude a la main apres refusion
p.text("+", 1.15, 7.2, 0.6); p.text("-", 1.1, 0.8, 0.6)
p.r0402("R2", "VBAT", "VDD", 4.6, 7.2)                  # 0 ohm
p.r0603("C20", "VDD", "GND", 6.6, 7.2)                  # 47 uF : (5.85) VDD, (7.35) GND
T("VDD", [(5.1, 7.2), (5.85, 7.2)], w=0.4)
p.via("GND", 8.0, 7.35); T("GND", [(7.35, 7.2), (8.0, 7.35)], w=0.3)
for net, x in (("VDD", 3.9), ("GND", 5.65), ("DET", 7.4)):
    p.pad_round(net, x, 0.7, 0.9)
p.pad_round("SWDCLK", 5.65, 2.45, 0.9); p.pad_round("SWDIO", 7.4, 2.45, 0.9)
p.text("CLK", 5.65, 3.2, 0.28); p.text("DIO", 6.55, 1.95, 0.28)

# ---------------- VDD ----------------
RY = 1.55                                                # rail VDD sous la puce
T("VDD", [(3.9, 0.7), (4.4, 1.2), (4.75, RY), (B["F7"][0], RY), B["F7"]])
T("VDD", [(4.95, RY), (4.95, 6.9)])                      # vers R2 / C20 (sous la pile, comme la V4.1)
p.r0402("C7", "VDD", "GND", 6.0, 6.0)                   # 100 nF
T("VDD", [(4.95, 6.0), (5.5, 6.0)])
strip_vdd = box(B["F7"][0] - 0.1, B["F7"][1] - 0.1, B["E7"][0] + 0.1, B["E7"][1] + 0.1); p._add("top", "VDD", strip_vdd)
p.via("VDD", 6.5, RY)                                    # rail -> face arriere -> groupe de droite
# groupe de droite : B7, A3, C6 ; relie par la face arriere
VB7 = (10.0, 2.05)
T("VDD", [B["B7"], VB7]); p.via("VDD", *VB7)
T("VDD", [(6.5, RY), (7.0, 1.95), (9.6, 1.95), VB7], layer="bot")

# ---------------- DET (P0.01, D7) et LUM (P0.00, C7) ----------------
T("DET", [B["D7"], (B["D7"][0], 1.2), (7.75, 1.2), (7.4, 0.9)])
T("LUM", [B["C7"], (B["C7"][0], 1.2), (12.6, 1.2)])

# ---------------- Droite : DEC1, DEC4/6, VSS, VDD, quartz ----------------
p.r0402("C5", "DEC1", "GND", 11.2, 2.0)                  # 100 nF : (10.7) DEC1, (11.7) GND
T("DEC1", [B["A7"], (10.45, 2.4), (10.7, 2.15)])
VSS = (B["A4"][0] + 0.35, B["A4"][1])
T("GND", [B["A4"], VSS]); p.via("GND", *VSS)
VD4 = (10.8, 2.95)
T("DEC46", [B["A5"], (10.35, 3.25), (10.6, 3.15), VD4]); p.via("DEC46", *VD4)
p.r0402("C12", "DEC46", "GND", 11.85, 2.85)              # 1 uF
T("DEC46", [VD4, (11.35, 2.85)])
VD6 = (B["B1"][0] if "B1" in B else 9.85, 5.45)
VD6 = (9.85, 5.45)
T("DEC46", [B["C2"], (9.85, B["C2"][1]), (9.85, 4.75), VD6]); p.via("DEC46", *VD6)
T("DEC46", [VD6, (11.0, 4.6), (11.0, 3.4), VD4], layer="bot")
p.r0402("C6", "VDD", "GND", 11.85, 3.65)                 # 4,7 uF : (11.35) VDD, (12.35) GND
T("VDD", [B["A3"], (10.35, 4.12), (11.1, 4.12), (11.35, 3.87)])
VC6 = (11.6, 3.65); p.via("VDD", *VC6)
T("VDD", [VC6, (11.6, 2.7), (11.0, 2.1), (10.3, 2.1), VB7], layer="bot")

# Quartz 32 MHz (2016, 4 pastilles) : bornes du cristal sur la diagonale bas-gauche / haut-droite comme en V4.1
# (un quartz ne se pose qu'en rotation) ; broche 1 = XC1 en haut a droite -> rotation 180.
QX, QY = 12.75, 5.7
Q = {"HG": (QX - 0.6, QY + 0.7), "HD": (QX + 0.6, QY + 0.7), "BD": (QX + 0.6, QY - 0.7), "BG": (QX - 0.6, QY - 0.7)}
for k, net in (("HD", "XC1"), ("BG", "XC2"), ("HG", "GND"), ("BD", "GND")):
    p.pad(net, Q[k][0], Q[k][1], 0.8, 0.6)
p.parts.append(("X1", QX, QY, 180, "top")); p.silk(box(QX - 0.9, QY - 1.1, QX + 0.9, QY + 1.1).exterior.buffer(0.05))
p.silk(Point(QX + 1.15, QY + 1.2).buffer(0.1))                       # broche 1
p.r0402("C1", "GND", "XC1", 11.25, 6.05, rot=90)         # 12 pF : (5.55) GND, (6.55) XC1
T("XC1", [B["A1"], (10.5, B["A1"][1]), (10.65, 4.9), (10.65, 6.3), (11.25, 6.3)])
T("XC1", [(11.25, 6.55), (11.4, 6.88), (Q["HD"][0], 6.88), Q["HD"]])
p.r0402("C2", "XC2", "GND", 14.25, 5.0, rot=90)          # 12 pF : (4.5) XC2, (5.5) GND
T("XC2", [B["A2"], (14.25, B["A2"][1]), (14.25, 4.5)])
T("XC2", [(Q["BG"][0], B["A2"][1]), Q["BG"]])

# ---------------- Haut : ANT, VSS_PA, chaine RF (0201) ----------------
def r0201(ref, n1, n2, x, y, rot=0):
    for net, s in ((n1, -1), (n2, 1)):
        if rot == 0: p.pad(net, x + s * 0.3, y, 0.3, 0.35)
        else: p.pad(net, x, y + s * 0.3, 0.35, 0.3)
    p.parts.append((ref, x, y, rot, "top"))
RFY = 7.25
r0201("C3", "GND", "ANT", 9.0, RFY - 0.3, rot=90)        # 1,0 pF : (6.65) GND, (7.25) ANT
r0201("L1", "ANT", "RF2", 9.6, RFY)                      # 4,7 nH
r0201("C4", "GND", "RF2", 10.2, RFY - 0.3, rot=90)       # 1,2 pF
r0201("L2", "RF2", "RF3", 10.8, RFY)                     # 2,2 nH
T("ANT", [B["E1"], (B["E1"][0], 5.0), (8.55, 5.25), (8.55, RFY), (9.0, RFY)])
T("GND", [B["C1"], (9.5, 5.1), (9.1, 5.5), (9.1, 6.5), (9.0, 6.65)])
VRF = (9.6, 6.35); p.via("GND", *VRF)
T("GND", [(9.0, 6.65), VRF, (10.2, 6.65)])
p.pad_round("RF3", 14.8, 7.2, 1.0); T("RF3", [(11.1, RFY), (14.3, RFY), (14.8, 7.2)], w=0.15)
p.text("ANT", 13.0, 7.62, 0.3)

# ---------------- SWD ----------------
T("SWDCLK", [B["G2"], (6.2, B["G2"][1]), (5.65, 3.85), (5.65, 2.9)])
VIO1, VIO2 = (7.7, 5.2), (7.4, 3.2)
T("SWDIO", [B["G1"], VIO1]); p.via("SWDIO", *VIO1)
T("SWDIO", [VIO1, (7.5, 4.6), (7.5, 3.5), VIO2], layer="bot"); p.via("SWDIO", *VIO2)
T("SWDIO", [VIO2, (7.4, 2.45)])

# ---------------- Phototransistor ALS-PT19 + 10 MOhm ----------------
LSX = 13.6
p.pad("LUM", LSX, 1.35, 1.1, 0.9); p.pad("VDD", LSX, 3.25, 1.1, 0.9)   # emetteur en bas, collecteur en haut
p.parts.append(("LS1", LSX, 2.3, 90, "top"))
p.silk(box(LSX - 0.65, 2.0, LSX + 0.65, 2.6).exterior.buffer(0.03))
p.r0402("R3", "LUM", "GND", 14.65, 1.35)                 # 10 MOhm
T("LUM", [(12.6, 1.2), (13.05, 1.2)])
VLS = (14.45, 3.25); p.via("VDD", *VLS); T("VDD", [(LSX, 3.25), VLS])
T("VDD", [VC6, (12.9, 4.0), (14.0, 4.0), VLS], layer="bot")

# ---------------- Divers ----------------
p.text("V4.2", 4.0, 3.1, 0.4)
p.text("D", 7.4, 1.55, 0.3)
for x, y in ((12.75, 5.7), (14.25, 5.95), (12.4, 2.3), (12.55, 3.1),
             (6.3, 5.2), (6.3, 3.6), (1.0, 2.0), (1.0, 6.0), (15.0, 2.6), (6.45, 0.85)):
    p.via("GND", x, y)                                   # couture du plan de masse

if __name__ == "__main__":
    p.finalize(bot_pour_net="GND", top_pour_net="GND", pour_clr=0.2)
    errs = p.drc()
    print("DRC :", "OK" if not errs else "")
    from shapely.ops import nearest_points
    for e in errs:
        if len(e) == 4:
            nets = p.top_nets if e[0] == "top" else p.bot_nets
            a, b = nearest_points(nets[e[1]], nets[e[2]]); print("   ", e, [round(v, 2) for v in a.coords[0]], [round(v, 2) for v in b.coords[0]])
        else: print("   ", e)
    conn = p.connectivity()
    bad = {k: v for k, v in conn.items() if v != 1 and not k.startswith("NC")}
    print("Connectivite :", "OK" if not bad else bad)
    for k in bad:
        for lay, nets in (("T", p.top_nets), ("B", p.bot_nets)):
            g = nets.get(k)
            if g is not None:
                for q in getattr(g, "geoms", [g]): print("  ", k, lay, [round(v, 2) for v in q.bounds])
