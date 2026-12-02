#!/bin/sh
# Rejeu d'une sortie enregistree (carte SD de l'ecran : RELEV/Rnnnn.CSV). Voir rejouer.c. Lancer depuis ce dossier.
set -e
M=../main
mkdir -p inc && printf '#pragma once\n#define EXT_RAM_BSS_ATTR\n' > inc/esp_attr.h && printf '#pragma once\ntypedef int lv_color_t;\n' > inc/lvgl.h && printf '#pragma once\n#include <stdint.h>\nint64_t esp_timer_get_time(void);\n' > inc/esp_timer.h
gcc -O2 -DREJEU -Iinc -I$M -include math.h -o rejouer rejouer.c stubs.c \
  $M/data.c $M/aller.c $M/drone.c $M/estim.c $M/croiser.c $M/fusion.c $M/pfroute.c $M/sha256.c -lm
./rejouer "$@"
