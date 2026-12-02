Board: "toit_voie" - Roof unit - receiver channel board (x4 identical)
Order W1173826AS3 - customer Nicolas

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Board: 34 x 53 mm, 4 layers, 1.6 mm, Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  toit_voie-B_Cu.gbl                   bottom copper
  toit_voie-B_Mask.gbs                 bottom solder mask
  toit_voie-B_Paste.gbp                bottom paste (stencil)
  toit_voie-B_Silkscreen.gbo           bottom silkscreen
  toit_voie-Edge_Cuts.gm1              board outline
  toit_voie-F_Cu.gtl                   L1 top copper
  toit_voie-F_Mask.gts                 top solder mask
  toit_voie-F_Paste.gtp                top paste (stencil)
  toit_voie-F_Silkscreen.gto           top silkscreen
  toit_voie-In1_Cu.g2                  L2 inner copper (GND plane)
  toit_voie-In2_Cu.g3                  L3 inner copper (power / signals)
  toit_voie-NPTH.drl                   non-plated drill (Excellon)
  toit_voie-PTH.drl                    plated drill (Excellon)
toit_voie_BOM.csv           bill of materials (manufacturer part numbers; LCSC numbers are only a sourcing hint)
toit_voie_centroid.csv      pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- 50 ohm single-ended impedance control REQUIRED on the 2.4 GHz RF traces drawn 0.35 mm wide:
  nets RF_IN, RF_OUT, RF_MOD, RF_L4, RF_LNAC, RF_ANT (L1 over the L2 GND plane, up to the edge SMA J1).
  The width was computed for a 0.21 mm L1-L2 prepreg: please adjust the width (or the stackup) to get 50 ohm
  with your 4-layer stackup, only on these nets. All other traces: no control.
- Please use your standard 4-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
