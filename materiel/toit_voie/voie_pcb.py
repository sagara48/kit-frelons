"""Unite de toit - carte VOIE (x4, identiques) : E73-2G4M08S1CX + LNA SKY65405 (toujours actif) + SMA vers panneau patch.
Bus vers la carte chef (JST PH 6) : 1 VSYS, 2 RST, 3 GND, 4 SCL, 5 SDA, 6 SYNC. Adresse I2C = 0x30 + ID (cavaliers JP1..JP3).
4 couches : In1 = GND, In2 = 3V3."""
import sys; sys.path.insert(0, "/home/claude/tag_v1"); sys.path.insert(0, "/home/claude/toit")
from pcblib import PCB
from shapely.geometry import box, Point
import fp as FP

W, H = 34.0, 53.0
p = PCB(W, H, clr=0.15, trace=0.25, via_d=0.3, via_p=0.5, radius=2.0, planes={"in1": "GND", "in2": "3V3"})
F = FP.make(p); T, TB, V, gnd, v33 = F.T, F.TB, F.V, F.gnd, F.v33
LW, RFW = 0.15, 0.35

# ================= module =================
MX, MY = 10.5, 16.0
NET = {1: "ID0", 2: "ID1", 3: "SYNC", 4: "ID2", 5: "GND", 8: "LED",
       18: "SDA", 20: "SCL", 19: "3V3", 21: "GND", 23: "3V3", 24: "GND", 25: "3V3",
       26: "RST", 37: "SWDIO", 39: "SWDCLK"}
M = F.e73("U1", MX, MY, NET)
p.text("U1 E73-2G4M08S1CX", MX + 6.5, MY + 9.0, 0.55)

# ================= connecteur bus (bas) =================
J = F.ph6_bottom("J3", ["VSYS", "RST", "GND", "SCL", "SDA", "SYNC"], 17.0, 0.0)   # x : 22 VSYS, 20 RST, 18 GND, 16 SCL, 14 SDA, 12 SYNC
YP = J[1][1] + 1.75           # haut des pastilles (9,2)
p.text("1", 23.4, 10.0, 0.5); p.text("J3 BUS", 17.0, 3.0, 0.6)

# alimentations du module : castellations 19/23/25 (3V3) et 21 (GND) -> vias juste dessous ; 24 (GND interieur) descend entre 23 et 25
for n, net in ((19, "3V3"), (21, "GND"), (23, "3V3"), (25, "3V3")):
    x, y = M[n]; V(net, x, y - 1.2); T(net, [M[n], (x, y - 1.2)], 0.3)
x24, y24 = M[24]; T("GND", [M[24], (x24, MY - 1.6)], LW); gnd(x24, MY - 1.6)
x5, y5 = M[5]; T("GND", [M[5], (x5 - 1.3, y5)], 0.3); gnd(x5 - 1.3, y5)

# I2C : interieurs 18 (SDA) / 20 (SCL) -> descente entre les castellations -> pastilles 14 / 16
xs, ys = M[18]; T("SDA", [M[18], (xs, 13.6), (14.0, 13.6), (14.0, YP - 0.3)], LW)
xc_, yc_ = M[20]; T("SCL", [M[20], (xc_, 12.6), (16.0, 12.6), (16.0, YP - 0.3)], LW)
# GND du connecteur
gnd(18.0, 10.4); T("GND", [(18.0, YP - 0.3), (18.0, 10.4)], 0.3)
# RST (broche 26, colonne droite en bas) -> via -> dessous -> via -> pastille 20
xr, yr = M[26]; T("RST", [M[26], (24.6, yr)], LW); V("RST", 24.6, yr)
TB("RST", [(24.6, yr), (24.6, 11.4), (20.0, 11.4)]); V("RST", 20.0, 11.4); T("RST", [(20.0, 11.4), (20.0, YP - 0.3)], LW)
# SYNC (broche 3, colonne gauche) -> via -> dessous a gauche (x 4) -> via -> pastille 12
x3, y3 = M[3]; T("SYNC", [M[3], (8.6, y3)], LW); V("SYNC", 8.6, y3)
TB("SYNC", [(8.6, y3), (4.0, y3), (4.0, 10.4), (12.0, 10.4)]); V("SYNC", 12.0, 10.4); T("SYNC", [(12.0, 10.4), (12.0, YP - 0.3)], LW)

# ================= LDO 3,3 V (VSYS 3,4..5 V) =================
L = F.sot235("U2", {1: "VSYS", 2: "GND", 3: "VSYS", 5: "3V3", 4: "NC_LDO"}, 27.5, 11.5); p.text("U2 LDO", 27.5, 14.6, 0.45)
T("VSYS", [J[1], (22.0, 8.7), (29.0, 8.7)], 0.4); T("VSYS", [(26.55, 8.7), L[1]], 0.3); T("VSYS", [(28.45, 8.7), L[3]], 0.3)
T("GND", [L[2], (27.5, 11.5)], 0.3); gnd(27.5, 11.5)
F.r0805("C1", "VSYS", "GND", 30.0, 8.7); gnd(31.6, 7.0); T("GND", [(30.95, 8.7), (30.95, 7.0), (31.6, 7.0)], 0.3); p.text("C1", 30.0, 6.9, 0.4)
T("3V3", [L[5], (26.55, 13.6), (28.2, 13.6)], 0.3); v33(26.55, 14.4)
F.r0603("C2", "3V3", "GND", 29.0, 13.6); gnd(30.5, 12.6); T("GND", [(29.8, 13.6), (30.5, 13.6), (30.5, 12.6)], 0.3); p.text("C2", 29.0, 15.0, 0.4)
F.r0603("C3", "3V3", "GND", 29.0, 17.0); v33(27.5, 17.0); T("3V3", [(28.2, 17.0), (27.5, 17.0)], 0.3); gnd(30.6, 17.9); T("GND", [(29.8, 17.0), (30.6, 17.0), (30.6, 17.9)], 0.3); p.text("C3", 29.0, 18.4, 0.4)

# ================= LED d'activite (broche 8) =================
x8, y8 = M[8]
F.r0603("R1", "LEDA", "LED", 7.6, y8); T("LED", [M[8], (8.4, y8)], LW)
F.r0603("LED1", "GND", "LEDA", 4.6, y8); gnd(2.6, y8); T("GND", [(3.8, y8), (2.6, y8)], 0.3)
p.text("LED", 4.6, y8 + 1.2, 0.4); p.silk(box(3.3, y8 - 0.7, 3.5, y8 + 0.7))

# ================= cavaliers d'identifiant (JP1..JP3 : soudure = 0) =================
for n, ref in ((1, "JP1"), (2, "JP2"), (4, "JP3")):
    x, y = M[n]; T(f"ID{ {1: 0, 2: 1, 4: 2}[n] }", [M[n], (7.3, y)], LW)
    net = f"ID{ {1: 0, 2: 1, 4: 2}[n] }"
    p.pad(net, 7.3, y, 0.9, 0.9); p.pad("GND", 6.1, y, 0.9, 0.9); gnd(4.9, y); T("GND", [(6.1, y), (4.9, y)], 0.3)
    p.text(ref, 1.4, y, 0.4, "l")
p.text("ID", 6.7, M[1][1] + 1.3, 0.45)

# ================= SWD (J4, non monte) =================
F.hdr("J4", ["GND", "3V3", "SWDIO", "SWDCLK"], 31.0, 20.92)
T("SWDIO", [M[37], (31.0, M[37][1]), (31.0, 26.0)], LW)
T("SWDCLK", [M[39], (28.0, M[39][1]), (28.0, 28.54), (31.0, 28.54)], LW)
p.text("SWD", 31.0, 31.0, 0.45)

# ================= front-end : SMA (antenne) -> C13 -> L3 -> LNA -> L4 -> C15 -> U.FL (pigtail vers le module) =================
LX, LY = 17.0, 44.0
LP = F.lna_sky65405("U3", LX, LY); p.text("U3 LNA", LX, LY - 3.6, 0.45)
F.r0402("L3", "RF_IN", "RF_LNAC", LX + 0.7, LY + 1.4, rot=90); T("RF_IN", [LP[3], (LX + 0.7, LY + 0.9)], RFW)
F.r0402("C14", "RF_IN", "GND", LX + 1.6, LY + 0.8); gnd(LX + 2.6, LY + 0.8); T("GND", [(LX + 2.1, LY + 0.8), (LX + 2.6, LY + 0.8)], LW)
F.r0402("C13", "RF_LNAC", "RF_ANT", LX + 1.7, LY + 1.95); T("RF_LNAC", [(LX + 0.7, LY + 1.9), (LX + 1.2, LY + 1.95)], RFW)
sma = F.sma_edge_top("J1", "RF_ANT", 20.0, H)
T("RF_ANT", [(LX + 2.2, LY + 1.95), (20.0, LY + 1.95), sma], RFW)
p.text("J1 SMA -> panneau", 26.0, H - 5.4, 0.45)
# VEN : 100 ohms vers 3V3 (LNA toujours actif)
F.r0402("R2", "LNA_VEN", "3V3", LX + 1.9, LY - 0.8); T("LNA_VEN", [LP[1], (LX + 1.4, LY - 0.5), (LX + 1.4, LY - 0.8)], LW); v33(LX + 2.9, LY - 0.8); T("3V3", [(LX + 2.4, LY - 0.8), (LX + 2.9, LY - 0.8)], LW)
# VCC : perle + 100 nF
F.r0402("C16", "GND", "LNA_VCC", LX - 1.6, LY - 1.2); gnd(LX - 2.1, LY - 1.9); T("GND", [(LX - 2.1, LY - 1.2), (LX - 2.1, LY - 1.9)], LW)
T("LNA_VCC", [LP[6], (LX - 1.1, LY - 0.5), (LX - 1.1, LY - 1.2)], LW)
F.r0402("FB1", "3V3", "LNA_VCC", LX - 1.1, LY - 2.4, rot=90); T("LNA_VCC", [(LX - 1.1, LY - 1.2), (LX - 1.1, LY - 1.9)], LW); v33(LX - 1.1, LY - 3.4); T("3V3", [(LX - 1.1, LY - 2.9), (LX - 1.1, LY - 3.4)], LW)
F.r0603("C17", "3V3", "GND", LX - 3.6, LY - 3.4); T("3V3", [(LX - 2.8, LY - 3.4), (LX - 1.1, LY - 3.4)], LW); gnd(LX - 5.2, LY - 3.4); T("GND", [(LX - 4.4, LY - 3.4), (LX - 5.2, LY - 3.4)], LW)
# sortie : L4 -> C15 -> U.FL J2
F.r0402("L4", "RF_OUT", "RF_L4", LX - 1.2, LY + 1.4, rot=90); T("RF_OUT", [LP[4], (LX - 1.2, LY + 0.5), (LX - 1.2, LY + 0.9)], RFW)
F.r0402("C15", "RF_L4", "RF_MOD", LX - 1.2, LY + 3.0, rot=90); T("RF_L4", [(LX - 1.2, LY + 1.9), (LX - 1.2, LY + 2.5)], RFW)
sig = F.ufl("J2", "RF_MOD", 11.5, LY + 3.5, rot=90)
T("RF_MOD", [(LX - 1.2, LY + 3.5), sig], RFW)
for gx, gy in ((11.5, LY + 5.4), (11.5, LY + 1.6), (9.6, LY + 3.5)): gnd(gx, gy)
T("GND", [(11.5, LY + 3.5 + 1.475), (11.5, LY + 5.4)], 0.4); T("GND", [(11.5, LY + 3.5 - 1.475), (11.5, LY + 1.6)], 0.4)
p.text("J2 U.FL <- module", 11.5, LY + 7.0, 0.4)
# couture de masse autour du front-end
for gx, gy in ((14.0, 39.0), (20.0, 39.0), (23.5, 42.0), (23.5, 46.5), (14.0, 49.0), (8.0, 41.0)): gnd(gx, gy)

# ================= trous M3 + textes =================
for hx, hy in ((3.5, 3.5), (30.5, 3.5), (3.5, 49.5), (30.5, 49.5)): p.hole(hx, hy, 3.2)
p.text("VOIE TOIT V1", 17.0, 36.6, 0.6)

p.finalize(bot_pour_net=None, top_pour_net=None)
errs = p.drc(); print("DRC :", len(errs)); [print("  ", e) for e in errs[:60]]
from shapely.ops import nearest_points
for lay, nets in (("top", p.top_nets), ("bot", p.bot_nets)):
    for e in errs:
        if e[0] == lay and len(e) == 4 and e[2] in nets:
            n1, n2 = nearest_points(nets[e[1]], nets[e[2]]); print("     ", lay, e[1], e[2], [round(v, 2) for v in n1.coords[0]])
conn = p.connectivity(); bad = {k: v for k, v in conn.items() if v != 1 and not k.startswith("NC")}
print("Connectivite :", bad)
for net in bad:
    for lay, nets in (("T", p.top_nets), ("B", p.bot_nets)):
        g = nets.get(net)
        if g is None: continue
        links = [Point(x, y) for x, y, n in p.vias if n == net] + [Point(x, y) for x, y, h, pp, n in p.tht if n == net]
        for k, q in enumerate(getattr(g, "geoms", [g])):
            if not any(q.contains(l) for l in links): print("    isole", net, lay, k, [round(v, 2) for v in q.centroid.coords[0]], round(q.area, 2))
if "--export" in sys.argv:
    print(p.export("/home/claude/toit/gerber_voie", "toit_voie")); p.cpl("/home/claude/toit/toit_voie_cpl.csv")
