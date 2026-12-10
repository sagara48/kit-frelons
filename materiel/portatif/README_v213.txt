Board: "recepteur_v213" - Handheld receiver V2.1.3 - BOM rev C
Order W1173826AS3 - customer Nicolas - PCB W1173826AS3FR7, assembly T-3FR8W1173826A

These files replace all the Gerber files sent before (V2.1, V2.1.1 and V2.1.2).
The board was designed with our own scripted CAD tool (no KiCad / Altium project exists): the Gerber RS-274X and
Excellon drill files below are the source data.

V2.1.3 answers your engineering question of 9 December 2026 ("all track layers are solid copper"). Our tool wrote
every copper layer as filled regions. In V2.1.3 the four copper files are written again, with the same copper image:
- top and bottom copper: every track is a line drawn with a round aperture, every SMD pad, through-hole pad and via
  pad is a flash. Track widths: 0.15, 0.20, 0.25, 0.30, 0.35, 0.40, 0.45, 0.50, 0.60 and 0.80 mm. The copper that is
  neither a track nor a pad remains a region: on the top layer, the 24 x 24 mm copper square under the GPS antenna
  (with its round opening) and 13 small pieces; on the bottom layer, none;
- inner layers L2 and L3 are planes: one region each; the round clearances around the holes are flashes in clear
  polarity (the other clearances remain regions in clear polarity).
Nothing was moved, added or removed: the copper image differs from V2.1.2 by less than 0.001 mm (a true circle
replaces a polygon with 64 to 128 sides). Solder mask, paste, silkscreen, board outline and drill files are the files
of V2.1.2, byte for byte.

Changes from V2.1 (the first files of this order), as in V2.1.2: top copper, bottom copper and plated drill.
1. U2 (TP4056, ESOP-8): the footprint was mirrored. The pads are unchanged; the top copper traces under U2 were
   rerouted, and two ground vias under U2 removed. Placement is unchanged: U2 rotation 180, pin 1 at the top right
   corner, next to the silkscreen dot.
2. SW1 to SW4 (TS-1102S push buttons): the pads are unchanged; two short pieces of top copper trace were removed at
   each button, so that only two pads in diagonal are connected (key input on the top left pad, GND on the bottom
   right pad). The two other pads of each button are not connected to anything: this is intended.
Solder mask, paste, silkscreen, board outline, NPTH drill and the placement of all parts are identical to V2.1; the
copper image of the inner layers too.

Board: 72 x 140 mm, 4 layers, 1.6 mm, Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  recepteur_v213-B_Cu.gbl               bottom copper
  recepteur_v213-B_Mask.gbs             bottom solder mask
  recepteur_v213-B_Silkscreen.gbo       bottom silkscreen
  recepteur_v213-Edge_Cuts.gm1          board outline
  recepteur_v213-F_Cu.gtl               L1 top copper
  recepteur_v213-F_Mask.gts             top solder mask
  recepteur_v213-F_Paste.gtp            top paste (stencil)
  recepteur_v213-F_Silkscreen.gto       top silkscreen
  recepteur_v213-In1_Cu.g2              L2 inner copper (GND plane)
  recepteur_v213-In2_Cu.g3              L3 inner copper (power / signals)
  recepteur_v213-NPTH.drl               non-plated drill (Excellon)
  recepteur_v213-PTH.drl                plated drill (Excellon)
recepteur_v213_BOM_PCBWAY.csv   bill of materials rev C: same parts as PCBWay quotation T-3FR8W1173826A of 2026-12-07
                                (U3 = 8205A HXY MOSFET, LCSC C5148694; FB1 = Sunlord GZ1005D601TF, LCSC C14182).
                                The boost converter is not mounted: U9, L1, D3, C6, R14, R15 are not in the BOM.
recepteur_v213_CPL_PCBWAY.csv   pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- 50 ohm single-ended impedance control REQUIRED on the RF traces, the lines drawn with the 0.35 mm round aperture:
  nets RF_IN, RF_OUT, RF_MOD, RF_L4, RF_LNAIN, RF_LNAOUT, RF_LNAC, RF_BYP, RF_ANT (2.4 GHz, L1 over L2 GND plane)
  and GPS_RF, GPS_ANT1, GPS_ANT2 (1.575 GHz, mostly L1 over L2; GPS_ANT1 also runs on the bottom layer).
  The width was computed for a 0.21 mm L1-L2 prepreg: please adjust the width (or the stackup) to get 50 ohm
  with your 4-layer stackup, only on these nets. All other traces: no control.
- Please use your standard 4-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Polarity of the parts that have no clear mark on the silkscreen (X and Y as in the pick and place file):
    LED1: cathode = pad connected to GND, at Y = 77.55 mm (the pad away from R11).
    D1 and D2 (1N4148WS): cathode = left pad, connected to +3.3 V (D1: X = 29.85 mm, D2: X = 46.35 mm).
    LS1 (ALS-PT19): collector (marked side of the part) = left pad, connected to +3.3 V, at X = 60.55 mm.
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
