#ifndef GAME_PLATFORM_H
#define GAME_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Juego de plataformas + disparos (BASE de prueba, graficos provisionales).
 * Mismo codigo para la placa y para el simulador de PC.
 */
void game_platform_open(void);
bool game_platform_is_open(void);

/* Entrada externa (teclado del simulador, joystick de la consola, multitouch
 * de la placa...). Se combina (OR) con los botones tactiles de la pantalla.
 * Llamarla cada vez que cambie el estado (o periodicamente). */
#define GP_IN_LEFT   0x01
#define GP_IN_RIGHT  0x02
#define GP_IN_JUMP   0x04
#define GP_IN_FIRE   0x08
#define GP_IN_UP     0x10
#define GP_IN_RUN    0x20
#define GP_IN_DOWN   0x40   /* bajar el brazo de la camara */
#define GP_IN_LIGHT  0x80   /* luz fuerte (dura poco, se recarga sola) */
void game_platform_set_ext_input(uint8_t mask);

/* Control desde los joysticks de la consola (o los controles del simulador):
 *  - angulo de la camara en grados (0 = derecho adelante, 90 = arriba, negativo = abajo).
 *    Ej: servo de la cabeza 0..180 -> game_platform_set_aim(servo - 90).
 *  - nivel de luz 1..4 = 25/50/75/100 % (el brillo del LED del robot). */
void game_platform_set_aim(float deg);
void game_platform_set_light_level(int level);

/* Palancas analogicas (como el robot real, la velocidad depende de cuanto se empuja):
 *  move     -1..1: + avanza, - retrocede (ej. velocidad del motor de la consola 0..1000 / 1000)
 *  aim_rate -1..1: + sube la camara, - la baja (rapidez segun cuanto se empuja la palanca)
 *  0 = palanca suelta. */
void game_platform_set_ext_axes(float move, float aim_rate);

/* Lectura de TODOS los dedos de la pantalla (multitouch), para manejar los dos joysticks del
 * juego a la vez, igual que MODOS > Control Digital. En la placa: hmi_touch_get_points (main.c).
 * Sin esto (simulador) los joysticks andan con un solo dedo (eventos normales de LVGL). */
#include "lvgl.h"
void game_platform_set_touch_reader(uint8_t (*reader)(lv_point_t *pts, uint8_t max));

/* renglon de diagnostico arriba a la izquierda del juego (vacio = oculto) */
void game_platform_set_debug(const char *txt);

#ifdef __cplusplus
}
#endif

#endif /* GAME_PLATFORM_H */
