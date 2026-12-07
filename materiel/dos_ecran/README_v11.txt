Board: "dos_ecran_v11" - Back of the car screen - battery board V1.1 - BOM rev B
Order W1173826AS3 - customer Nicolas - PCB W1173826AS3FR11, assembly T-3FR12W1173826A

These are the original design output files. The board was designed with our own scripted CAD tool
(no KiCad / Altium project exists): the Gerber RS-274X and Excellon drill files below are the source data.

Change from the first files of this order. Only one file differs: top copper.
SW1 (TS-1102S push button): the pads are unchanged; two short pieces of top copper trace were removed, so that only
two pads in diagonal are connected (key input on the bottom left pad, GND on the top right pad). The two other pads
of SW1 are not connected to anything: this is intended.
Solder mask, paste, silkscreen, bottom copper, inner layers, drill files, board outline and the placement of all parts
are identical to the first files.

Board: 142 x 52 mm, 4 layers, 1.6 mm, Immersion gold (ENIG), min track/space 5/5 mil

gerber/
  dos_ecran_v11-B_Cu.gbl               bottom copper
  dos_ecran_v11-B_Mask.gbs             bottom solder mask
  dos_ecran_v11-B_Paste.gbp            bottom paste (stencil)
  dos_ecran_v11-B_Silkscreen.gbo       bottom silkscreen
  dos_ecran_v11-Edge_Cuts.gm1          board outline
  dos_ecran_v11-F_Cu.gtl               L1 top copper
  dos_ecran_v11-F_Mask.gts             top solder mask
  dos_ecran_v11-F_Paste.gtp            top paste (stencil)
  dos_ecran_v11-F_Silkscreen.gto       top silkscreen
  dos_ecran_v11-In1_Cu.g2              L2 inner copper (GND plane)
  dos_ecran_v11-In2_Cu.g3              L3 inner copper (power / signals)
  dos_ecran_v11-NPTH.drl               non-plated drill (Excellon)
  dos_ecran_v11-PTH.drl                plated drill (Excellon)
dos_ecran_v11_BOM_PCBWAY.csv    bill of materials rev B, same parts as the first BOM except U3: 8205A, HXY MOSFET,
                                TSSOP-8, LCSC C5148694, instead of FS8205A (discontinued). Slkor DW01A accepted for U4.
                                These are our answers to PCBWay quotation T-3FR12W1173826A of 2026-12-07.
dos_ecran_v11_CPL_PCBWAY.csv    pick and place (units mm, origin = bottom-left corner of the board outline)

Notes
- No impedance control: there is no RF trace (radio modules use their own IPEX connector / antenna).
- Please use your standard 4-layer stackup unless stated above.
- Parts may be sourced from your usual suppliers; alternatives accepted for passives and headers, not for ICs, modules, RF parts and connectors.
- Polarity: LED1 has no polarity mark on the silkscreen. Cathode = pad connected to GND, at X = 140.4 mm
  (the pad nearest to the board edge); anode = pad next to R9 (X and Y as in the pick and place file).
- Please send placement photos for approval before reflow (pin 1 of modules and ICs, connector orientation). Do not program the chips.
