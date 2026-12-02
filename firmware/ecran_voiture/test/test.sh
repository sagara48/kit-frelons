#!/bin/sh
# Test du coeur de l'ecran sur PC (gcc + AddressSanitizer). Lancer depuis ce dossier.
set -e
M=../main
mkdir -p inc && printf '#pragma once\n#define EXT_RAM_BSS_ATTR\n' > inc/esp_attr.h && printf '#pragma once\ntypedef int lv_color_t;\n' > inc/lvgl.h && printf '#pragma once\n#include <stdint.h>\nint64_t esp_timer_get_time(void);\n' > inc/esp_timer.h
gcc -O1 -g -fsanitize=address,undefined -Iinc -I$M -include math.h -o test_coeur test_coeur.c stubs.c \
  $M/data.c $M/aller.c $M/drone.c $M/estim.c $M/croiser.c $M/fusion.c $M/pfroute.c $M/sha256.c -lm
./test_coeur
# rejeu d'une sortie (fichier d'exemple : un passage en ligne droite, vrai nid a 44.903503 3.911414)
./rejouer.sh exemple_R0001.CSV 44.903503 3.911414 | tee /tmp/rejeu.txt
grep -q "sources .*roulant" /tmp/rejeu.txt || { echo "ECHEC rejeu"; exit 1; }
