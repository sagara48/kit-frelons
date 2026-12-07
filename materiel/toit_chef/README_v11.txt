Board: "toit_chef_v11" - Roof unit - main board V1.1 - BOM rev B
Order W1173826AS3 - customer Nicolas

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Change from the first files of this order. Only one file differs: top copper.
SW1 (TS-1102S push button): the pads are unchanged; two short pieces of top copper trace were removed, so that only
two pads in diagonal are connected (key input on the bottom right pad, GND on the top left pad). The two other pads
of SW1 are not connected to anything: this is intended.
Solder mask, paste, silkscreen, bottom copper, inner layers, drill files, board outline and the placement of all parts
are identical to the first files.

Board: 112 x 84 mm, 4 layers, 1.6 mm, Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  toit_chef_v11-B_Cu.gbl               bottom copper
  toit_chef_v11-B_Mask.gbs             bottom solder mask
  toit_chef_v11-B_Silkscreen.gbo       bottom silkscreen
  toit_chef_v11-Edge_Cuts.gm1          board outline
  toit_chef_v11-F_Cu.gtl               L1 top copper
  toit_chef_v11-F_Mask.gts             top solder mask
  toit_chef_v11-F_Paste.gtp            top paste (stencil)
  toit_chef_v11-F_Silkscreen.gto       top silkscreen
  toit_chef_v11-In1_Cu.g2              L2 inner copper (GND plane)
  toit_chef_v11-In2_Cu.g3              L3 inner copper (power / signals)
  toit_chef_v11-NPTH.drl               non-plated drill (Excellon)
  toit_chef_v11-PTH.drl                plated drill (Excellon)
toit_chef_v11_BOM_PCBWAY.csv    bill of materials rev B, same parts as the first BOM except U3: 8205A, HXY MOSFET,
                                TSSOP-8, LCSC C5148694, instead of FS8205A (discontinued), as on our boards
                                recepteur_v21 and dos_ecran of this order. Slkor DW01A accepted for U4.
toit_chef_v11_CPL_PCBWAY.csv    pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- 50 ohm single-ended impedance control REQUIRED on net GPS_RF only (1.575 GHz), drawn 0.35 mm wide,
  on L1 over the L2 GND plane and on the bottom layer to the GPS antenna pad.
  The width was computed for a 0.21 mm L1-L2 prepreg: please adjust the width (or the stackup) to get 50 ohm
  with your 4-layer stackup, only on this net. All other traces: no control.
- Please use your standard 4-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Polarity: LED1 has no polarity mark on the silkscreen. Cathode = pad connected to GND, at Y = 36.6 mm
  (the pad away from R9); anode = pad next to R9 (X and Y as in the pick and place file).
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
