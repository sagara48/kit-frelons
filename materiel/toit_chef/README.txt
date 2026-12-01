Board: "toit_chef" - Roof unit - main board
Order W1173826AS3 - customer Nicolas

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Board: 112 x 84 mm, 4 layers, 1.6 mm, Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  toit_chef-B_Cu.gbl                   bottom copper
  toit_chef-B_Mask.gbs                 bottom solder mask
  toit_chef-B_Silkscreen.gbo           bottom silkscreen
  toit_chef-Edge_Cuts.gm1              board outline
  toit_chef-F_Cu.gtl                   L1 top copper
  toit_chef-F_Mask.gts                 top solder mask
  toit_chef-F_Paste.gtp                top paste (stencil)
  toit_chef-F_Silkscreen.gto           top silkscreen
  toit_chef-In1_Cu.g2                  L2 inner copper (GND plane)
  toit_chef-In2_Cu.g3                  L3 inner copper (power / signals)
  toit_chef-NPTH.drl                   non-plated drill (Excellon)
  toit_chef-PTH.drl                    plated drill (Excellon)
toit_chef_BOM.csv           bill of materials (manufacturer part numbers; LCSC numbers are only a sourcing hint)
toit_chef_centroid.csv      pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- 50 ohm single-ended impedance control REQUIRED on net GPS_RF only (1.575 GHz), drawn 0.35 mm wide,
  on L1 over the L2 GND plane and on the bottom layer to the GPS antenna pad.
  The width was computed for a 0.21 mm L1-L2 prepreg: please adjust the width (or the stackup) to get 50 ohm
  with your 4-layer stackup, only on this net. All other traces: no control.
- Please use your standard 4-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
