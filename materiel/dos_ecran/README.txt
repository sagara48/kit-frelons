Board: "dos_ecran" - Back of the car screen - battery board
Order W1173826AS3 - customer Nicolas

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Board: 142 x 52 mm, 4 layers, 1.6 mm, Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  dos_ecran-B_Cu.gbl                   bottom copper
  dos_ecran-B_Mask.gbs                 bottom solder mask
  dos_ecran-B_Paste.gbp                bottom paste (stencil)
  dos_ecran-B_Silkscreen.gbo           bottom silkscreen
  dos_ecran-Edge_Cuts.gm1              board outline
  dos_ecran-F_Cu.gtl                   L1 top copper
  dos_ecran-F_Mask.gts                 top solder mask
  dos_ecran-F_Paste.gtp                top paste (stencil)
  dos_ecran-F_Silkscreen.gto           top silkscreen
  dos_ecran-In1_Cu.g2                  L2 inner copper (GND plane)
  dos_ecran-In2_Cu.g3                  L3 inner copper (power / signals)
  dos_ecran-NPTH.drl                   non-plated drill (Excellon)
  dos_ecran-PTH.drl                    plated drill (Excellon)
dos_ecran_BOM.csv           bill of materials (manufacturer part numbers; LCSC numbers are only a sourcing hint)
dos_ecran_centroid.csv      pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- No impedance control: there is no RF trace (radio modules use their own IPEX connector / antenna).
- Please use your standard 4-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
