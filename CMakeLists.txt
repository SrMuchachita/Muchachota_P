# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(WP_P_V9_UP VERSION 1.12.89)

# Velocidad de dibujo: el proyecto compila todo en modo "buscar errores" (-Og, lento).
# Solo la libreria que dibuja la pantalla (LVGL) se compila en modo rapido (-O2):
# dibuja 2-3 veces mas rapido sin tocar el resto del programa. Para deshacerlo,
# borrar estas 2 lineas (y la del juego en main/CMakeLists.txt).
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
target_compile_options(${lvgl_lib} PRIVATE -O2)
