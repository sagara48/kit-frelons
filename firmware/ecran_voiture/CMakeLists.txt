# Ecran voiture Frelons (ESP32-S3-Touch-LCD-7 de Waveshare, Rev1.2) - ESP-IDF 5.3
cmake_minimum_required(VERSION 3.16)
# Composants : gestionnaire de composants (idf_component.yml) ; hors ligne, EXTRA_COMPONENT_DIRS donne lvgl et esp_lcd_touch*
if(DEFINED ENV{FRELONS_COMPOSANTS})
    set(EXTRA_COMPONENT_DIRS $ENV{FRELONS_COMPOSANTS})
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(ecran_frelons)
