#!/bin/sh
# Regenere les polices de l'ecran (Montserrat avec accents francais + symboles LVGL) dans main/polices/.
# Prerequis : npm install lv_font_conv@1.5.2 @fontsource/montserrat ; LVGL 8.3 (scripts/built_in_font) dans $LVGL.
set -e
LVGL=${LVGL:-../../../comp_lvgl}
B=$LVGL/scripts/built_in_font
C=node_modules/.bin/lv_font_conv
SYMS="61441,61448,61451,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650"
R="0x20-0x7E,0xA0-0xFF,0x152-0x153,0x2013,0x2019,0x2022,0x2026,0x2192,0x2190,0x2191,0x2193,0x00B1"
GRAS=node_modules/@fontsource/montserrat/files/montserrat-latin-700-normal.woff
for s in 14 16 20 24; do
  $C --bpp 4 --size $s --no-compress --font $B/Montserrat-Medium.ttf -r $R --font $B/FontAwesome5-Solid+Brands+Regular.woff -r $SYMS \
     --format lvgl --lv-include lvgl.h -o main/polices/fr_$s.c --force-fast-kern-format
done
$C --bpp 4 --size 28 --no-compress --font $GRAS -r "0x20-0x7E,0xA0-0xFF,0x152-0x153,0x2013,0x2019,0x2026" --format lvgl --lv-include lvgl.h -o main/polices/fr_b28.c --force-fast-kern-format
$C --bpp 4 --size 48 --no-compress --font $GRAS -r "0x20-0x7E,0xB0,0xB1" --format lvgl --lv-include lvgl.h -o main/polices/fr_b48.c --force-fast-kern-format
