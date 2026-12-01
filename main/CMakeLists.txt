# NOTA: si agregas un .c nuevo en ui/ (ej. una fuente generada) y no aparece
# al compilar, borra build/ o toca este archivo para forzar el re-glob de
# CMake (glob simple, no CONFIGURE_DEPENDS — ver historial, ese flag rompe
# el build en modo script de ESP-IDF).
file(GLOB UI_SOURCES "ui/*.c")

idf_component_register(SRCS "main.c"
                     ${UI_SOURCES}
                    INCLUDE_DIRS "."
                    REQUIRES esp_wifi esp_netif esp_event ota_http esp_hosted
                             esp_driver_ledc esp_driver_i2c esp_driver_uart
                             nvs_flash esp_timer)

# El juego (Ajustes > Brillo, 3 toques) en modo rapido; el resto de main sigue igual.
set_source_files_properties(ui/game_platform.c PROPERTIES COMPILE_OPTIONS "-O2")
