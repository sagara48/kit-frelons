Board: "tag_v41_panel" - Tag V4.1 - customer panel of 9 tags (3 x 3)
Order W1173826AS3 - customer Nicolas

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Board: 69 x 60 mm, 2 layers, 0.2 mm, Immersion gold (ENIG) 1u", min track/space 4/4 mil

gerber/
  tag_v41_panel_pcbway-B_Cu.gbl        bottom copper
  tag_v41_panel_pcbway-B_Mask.gbs      bottom solder mask
  tag_v41_panel_pcbway-B_Silkscreen.gbo bottom silkscreen
  tag_v41_panel_pcbway-Edge_Cuts.gm1   board outline
  tag_v41_panel_pcbway-F_Cu.gtl        L1 top copper
  tag_v41_panel_pcbway-F_Mask.gts      top solder mask
  tag_v41_panel_pcbway-F_Paste.gtp     top paste (stencil)
  tag_v41_panel_pcbway-F_Silkscreen.gto top silkscreen
  tag_v41_panel_pcbway-NPTH.drl        non-plated drill (Excellon)
  tag_v41_panel_pcbway-PTH.drl         plated drill (Excellon)
tag_v41_panel_BOM.csv           bill of materials (manufacturer part numbers; LCSC numbers are only a sourcing hint)
tag_v41_panel_centroid.csv      pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- No impedance control. Panel by customer: 9 tags 15.6 x 8 mm held by 1.0 mm routed tabs, 3 mm slots; please keep the tabs as drawn.
- Board thickness 0.2 mm FR4.
- U1 nRF52820 WLCSP-44 (0.35 mm pitch): X-ray inspection please.
- BT1 coin cell ML414H-IV01E: hand solder after reflow, + to the pad marked "+".
- ANT = 29 mm enamelled copper wire 0.25 mm on the round pad "ANT" (optional, hand solder).
- Please use your standard 2-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
