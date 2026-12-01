Board: "recepteur_v21" - Handheld receiver V2.1 - BOM rev B (boost converter not mounted: U9, L1, D3, C6, R14, R15 removed from BOM and CPL)
Order W1173826AS3 - customer Nicolas

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Board: 72 x 140 mm, 4 layers, 1.6 mm, Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  recepteur_v21-B_Cu.gbl               bottom copper
  recepteur_v21-B_Mask.gbs             bottom solder mask
  recepteur_v21-B_Silkscreen.gbo       bottom silkscreen
  recepteur_v21-Edge_Cuts.gm1          board outline
  recepteur_v21-F_Cu.gtl               L1 top copper
  recepteur_v21-F_Mask.gts             top solder mask
  recepteur_v21-F_Paste.gtp            top paste (stencil)
  recepteur_v21-F_Silkscreen.gto       top silkscreen
  recepteur_v21-In1_Cu.g2              L2 inner copper (GND plane)
  recepteur_v21-In2_Cu.g3              L3 inner copper (power / signals)
  recepteur_v21-NPTH.drl               non-plated drill (Excellon)
  recepteur_v21-PTH.drl                plated drill (Excellon)
recepteur_v21_BOM.csv           bill of materials (manufacturer part numbers; LCSC numbers are only a sourcing hint)
recepteur_v21_centroid.csv      pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- 50 ohm single-ended impedance control REQUIRED on the RF traces drawn 0.35 mm wide:
  nets RF_IN, RF_OUT, RF_MOD, RF_L4, RF_LNAIN, RF_LNAOUT, RF_LNAC, RF_BYP, RF_ANT (2.4 GHz, L1 over L2 GND plane)
  and GPS_RF, GPS_ANT1, GPS_ANT2 (1.575 GHz, mostly L1 over L2; GPS_ANT1 also runs on the bottom layer).
  The width was computed for a 0.21 mm L1-L2 prepreg: please adjust the width (or the stackup) to get 50 ohm
  with your 4-layer stackup, only on these nets. All other traces: no control.
- Please use your standard 4-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
