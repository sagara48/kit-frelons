cmake_minimum_required(VERSION 3.20.0)
list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
list(APPEND ZEPHYR_EXTRA_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/../commun)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(emetteur)
target_sources(app PRIVATE src/main.c)
# trame, plan du cycle et ordres : ceux du tag, pas une copie
target_include_directories(app PRIVATE ../tag/src)
