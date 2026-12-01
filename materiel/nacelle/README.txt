Board: "nacelle_drone" - Drone pod board - revision V1.1 (battery voltage divider added on the bottom side: R4, R5, C5)
Order W1173826AS3 - customer Nicolas

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Board: 92 x 52 mm, 2 layers, 1.6 mm exactly (2.4 GHz patch antenna etched on the bottom layer), Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  nacelle_drone-B_Cu.gbl               bottom copper
  nacelle_drone-B_Mask.gbs             bottom solder mask
  nacelle_drone-B_Paste.gbp            bottom paste (stencil)
  nacelle_drone-B_Silkscreen.gbo       bottom silkscreen
  nacelle_drone-Edge_Cuts.gm1          board outline
  nacelle_drone-F_Cu.gtl               L1 top copper
  nacelle_drone-F_Mask.gts             top solder mask
  nacelle_drone-F_Paste.gtp            top paste (stencil)
  nacelle_drone-F_Silkscreen.gto       top silkscreen
  nacelle_drone-NPTH.drl               non-plated drill (Excellon)
  nacelle_drone-PTH.drl                plated drill (Excellon)
nacelle_drone_BOM.csv           bill of materials (manufacturer part numbers; LCSC numbers are only a sourcing hint)
nacelle_drone_centroid.csv      pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- No impedance control. A 2.4 GHz patch antenna is etched on the bottom layer: the board thickness must be exactly 1.6 mm FR4.
- Please use your standard 2-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
