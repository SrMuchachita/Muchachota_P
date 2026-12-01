/*
 * ============================================================================
 *  PROYECTO AVENTURA — plataformas + disparos (BASE de prueba)
 * ============================================================================
 *
 * Mismo archivo para la placa (ESP32-P4) y el simulador de PC (sim/).
 * Solo LVGL, nada de hardware. Se abre con game_platform_open().
 *
 * Esta es la BASE: la jugabilidad (correr, saltar, disparar, enemigos,
 * colisiones, camara, vidas). Los graficos son PROVISIONALES: despues se
 * reemplazan por los diseños propios (personaje, tiles, fondo, titulo)
 * sin tocar la logica.
 *
 * Controles:
 *   Pantalla: joystick MOTOR (izquierda) y joystick CAMARA (derecha), como MODOS > Control Digital.
 *   Consola:  joysticks fisicos; boton J2 = disparar; boton J1 = luz (brillo del LED).
 *   Simulador (teclado): flechas o A/D mover, W/flecha arriba apuntar arriba,
 *                        Z o ESPACIO saltar, X disparar, C o SHIFT correr.
 *   Corriendo se salta mas alto y mas lejos (como en los plataformas clasicos).
 *
 * ---------------------------------------------------------------------------
 *  >>> EL NIVEL se dibuja con texto en LEVEL_1 (mas abajo). Cada letra es un
 *      bloque de 32x32 px. 15 filas = alto de la pantalla. El largo es libre
 *      (hasta 256 columnas). Leyenda:
 *        .  vacio              #  suelo / roca (solido)
 *        =  plataforma (solida) B  ladrillo (se rompe con la cabeza)
 *        ^  pinchos            o  moneda
 *        w  enemigo caminante  t  torreta (dispara)
 *        P  inicio del jugador C  punto de control (reaparecer)
 *        F  meta (bandera)
 *        u  rampa que sube (poner 2 seguidas: uu)   d  rampa que baja (dd)
 *        b  cucaracha negra (mas dura)   c  trepadora (camina por la pared)
 *      Las filas 13 y 14 sin suelo son AGUA TOXICA: caer ahi cuesta una vida.
 *
 *  >>> TEMA ALCANTARILLA: las texturas (pared, piedra, baba, rejilla, ladrillo
 *      oxidado, agua) son dibujos ART_TEX_* que se repiten como azulejos.
 *      Se editan igual que los personajes (tambien desde tools/estudio_juegos.html).
 * ---------------------------------------------------------------------------
 */

#include "game_platform.h"
#include "lvgl.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ============================================================================
 *  CONFIGURACION
 * ========================================================================== */

#define GAME_TITLE      "LA ALCANTARILLA"
#define GAME_SUBTITLE   "Acaba con la plaga de cucarachas"


/* NIVEL 1 - EL TUNEL: tubo de concreto con techo, derrumbes y escombros.
 *   R  escombros (solido; se destruye a tiros, 2 disparos)
 *   r  basura suelta en el piso (decoracion, no molesta) */
static const char *const LEVEL_1[] = {
    "##########################################################################################################################################################",
    "##########################################################################################################################################################",
    "..........................................................................................................................................................",
    "..........................................................................................................................................................",
    "..........................................................................................................................................................",
    "..........................................................................................................................................................",
    "..........................................................................................................................................................",
    "............................................c.............................................................................................................",
    "...................................................................................................................c......................................",
    "...............................................RRR........................................................................................................",
    "................................................R.........................................................................................................",
    "................................................R..............................................................w..........................................",
    "..P............w.....R.....uu#######dd.....w..........b...r.....R..............t......r......C............uu#######dd....R....t.....R.....b...w.....F.....",
    "##########################################################################################################################################################",
    "##########################################################################################################################################################",
};

/* Fisica (pixeles y segundos). Ajustar para cambiar como "se siente". */
#define WALK_SPEED       230.0f   /* velocidad maxima caminando */
#define RUN_SPEED        370.0f   /* velocidad maxima con CORRER apretado */
#define RUN_ACCEL       1800.0f   /* que tan rapido arranca */
#define RUN_FRICTION    2200.0f   /* que tan rapido frena en el suelo */
#define AIR_ACCEL       1300.0f   /* control en el aire */
#define GRAVITY         1900.0f
#define JUMP_SPEED       720.0f   /* salto quieto/caminando (~4 bloques) */
#define JUMP_RUN_BONUS   120.0f   /* extra al saltar corriendo a toda velocidad (~5.5 bloques) */
#define JUMP_CUT         260.0f   /* soltar SALTO antes = salto mas bajo */
#define MAX_FALL         900.0f
#define STOMP_BOUNCE     430.0f   /* rebote al pisar un enemigo */
#define COYOTE_MS         90      /* margen para saltar justo al salir del borde */
#define JUMP_BUFFER_MS   110      /* margen si apretas SALTO un poco antes de caer */
#define CAN_JUMP           0      /* 0 = el robot NO salta (sin boton SALTO); 1 = salta */
#define ROBOT_GIRA         0      /* 0 = al ir hacia atras retrocede mirando adelante (como el real); 1 = se da vuelta */

/* Oscuridad del tubo y luz del robot (sale de la camara y apunta hacia donde mira) */
#define DARKNESS           1      /* 0 = sin oscuridad */
#define DARK_OPA         255      /* que tan oscuro esta fuera de la luz. 255 = negro total: ademas es
                                     MUCHO mas rapido en la placa, porque LVGL no dibuja lo que queda
                                     tapado por la oscuridad. Con menos (ej. 228) se ve el tunel a
                                     oscuras, pero la placa tiene que dibujar y oscurecer toda la pantalla. */
/* Luz en 4 niveles (25/50/75/100 %): cada nivel llega mas lejos, es mas fuerte y abre un poco
 * mas el haz. Los niveles del medio se calculan proporcionales entre el 25 % y el 100 %. */
#define LIGHT_LEN        380      /* largo del haz al 100 % (px) */
#define LIGHT_LEN_LOW    170      /* largo del haz al 25 % (el minimo) */
#define LIGHT_POWER_LOW  0.40f    /* que tan fuerte es la luz al 25 % (1.0 = como al 100 %) */
#define LIGHT_HALF      32.0f     /* medio angulo del haz al 100 % (grados) */
#define LIGHT_HALF_LOW  20.0f     /* medio angulo del haz al 25 % */
#define LIGHT_AMBIENT     64      /* radio de la luz suave alrededor del robot */
#define LIGHT_STEP        10      /* cada cuantos grados se precalcula una imagen del haz */
#define FIRE_EVERY_MS    170
#define BULLET_SPEED     620.0f
#define WALKER_SPEED      50.0f
#define TURRET_HP          3
#define TURRET_FIRE_MS  1800
#define ENEMY_BULLET_SPD 230.0f

#define START_LIVES        3
#define START_HEARTS       3   /* (ya no se usa: ahora hay barra de vida) */
#define HP_BAR_W         150   /* ancho de la barra de vida en el marcador */
#define KILLS_FOR_LIFE    25   /* cada 25 cucarachas eliminadas: una vida extra */

#define PTS_COIN          10
#define PTS_BRICK         50
#define PTS_WALKER       100
#define PTS_TURRET       300
#define PTS_GOAL        1000

/* Tipos de cucaracha: 0 = marron (normal), 1 = negra (mas dura), 2 = blanca (la mas dura, aparece a veces).
 * El dibujo es el mismo; se cambian estas letras de color al armarlo. */
static const char *const KIND_FROM[3] = { NULL, "CcHK", "CcH" };
static const char *const KIND_TO[3]   = { NULL, "KqLR", "WGE" };     /* negra con ojos rojos / blanca */
static const int   KIND_HP[3]    = { 1, 3, 5 };           /* disparos para matarla */
static const float KIND_SPEED[3] = { 1.0f, 1.15f, 1.3f }; /* multiplica la velocidad */
static const int   KIND_PTS[3]   = { 100, 200, 400 };
static const int   KIND_DMG[3]   = { 15, 20, 25 };        /* cuanta vida le saca al robot si lo toca */
#define WHITE_CHANCE       12   /* % de que una cucaracha salga blanca */
#define CRAWL_BLACK_CHANCE 30   /* % de que una trepadora salga negra */
#define WHITE_HEAL         30   /* vida que recupera el robot al matar una blanca */
#define POOP_CHANCE        30   /* % de que al romper escombros salga una caca de premio */
#define POOP_HEAL           5   /* vida que da agarrar una caca */
#define POOP_LIFE_MS    12000   /* cuanto dura en el piso antes de desaparecer */
#define ACID_DMG           12   /* vida que saca el acido de la escupidora */
#define TURRET_DMG         15   /* vida que saca tocar a la escupidora */

/* Colores del escenario (lo que no es textura) */
#define C_BG_TOP      0x0B100D   /* fondo detras de todo (casi no se ve) */
#define C_BG_BOT      0x18241C
#define C_ARCH        0x070A08   /* tuneles oscuros de la pared del fondo */
#define C_ARCH_EDGE   0x3A4238   /* borde de piedra de los tuneles */
#define C_PIPE        0x5E6A63   /* caños */
#define C_PIPE_DARK   0x343C38
#define C_RUST        0x8A4B22   /* oxido de los caños */
#define C_LIGHT       0xFFD27A   /* luz de las lamparas */
#define C_DRIP        0x8FD18F   /* gotas que caen de los caños */
#define C_STREAM      0x5DBB4C   /* chorro de agua de los tuneles */
#define C_WATER_DEEP  0x0F3316   /* agua toxica (fondo) */
#define C_BULLET      0xFFE34A   /* disparo del jugador */
#define C_EBULLET     0x9CFF3A   /* acido que escupen las cucarachas */
/* nivel 2: tunel */
#define C_RING        0x9FB6CC   /* reflejo de luz en los anillos del tubo */
#define C_TUNNEL_DARK 0x05070A   /* oscuridad arriba/abajo del tubo y en los ramales */
#define C_MURKY_DEEP  0x1E2410   /* agua turbia (fondo) */

/* Paleta de los dibujos (letra -> color) */
typedef struct { char key; uint32_t rgb; } pal_entry_t;
static const pal_entry_t PALETTE[] = {
    { 'W', 0xFFFFFF }, { 'K', 0x15151F }, { 'S', 0xF2C090 }, { 'R', 0xE0302A },
    { 'B', 0x2F6BFF }, { 'N', 0x5A3A1E }, { 'G', 0x8A93A6 }, { 'Y', 0xFFE34A },
    { 'O', 0xFF9A1F }, { 'P', 0x9B4DE0 }, { 'L', 0x3A3F55 }, { 'E', 0x9AA4B8 },
    /* alcantarilla */
    { 'D', 0x2B332E }, { 'd', 0x222925 }, { 'M', 0x121614 },   /* pared: ladrillo, sombra, junta */
    { 'T', 0x66705F }, { 't', 0x4A5246 }, { 'h', 0x838C78 },   /* piedra: base, sombra, brillo */
    { 'V', 0x7BD13A }, { 'v', 0x3F8A22 },                      /* baba verde */
    { 'A', 0x3E9E4A }, { 'a', 0x22662C },                      /* agua toxica */
    { 'X', 0x8A4B22 }, { 'x', 0x5C3216 },                      /* oxido */
    { 'Q', 0x7D8A8F }, { 'q', 0x4B565B },                      /* metal */
    { 'C', 0x7A4420 }, { 'c', 0x4A260F }, { 'H', 0xB57A45 },   /* cucaracha */
    { 'g', 0x9CFF3A },                                         /* acido */
    /* tunel de concreto (nivel 2) */
    { 'J', 0x3A4652 }, { 'j', 0x2A333D }, { 'k', 0x5A6977 },   /* concreto: base, sombra, brillo */
    { 'n', 0x5A4A2E },                                         /* manchas de humedad */
    { 'U', 0x7C8740 }, { 'u', 0x434A22 },                      /* agua turbia */
};

/* JUGADOR: robot de inspeccion (mirando a la derecha; el espejo se genera solo) 30x15, x2.
 * El cuerpo (con ruedas que giran) y el brazo de la camara son imagenes separadas: el brazo
 * gira de a poco de 0 a 90 grados, como el robot real. ART_P_FULL es el robot completo (portada). */
/* robot quieto (sin brazo: el brazo es ART_P_ARM y gira) */
static const char *const ART_P_IDLE[] = {
    "..............................",
    "..............................",
    "..............................",
    "..............................",
    "...LQQQQQQQQQQQQQQQQQQL.......",
    "...LLLLLLLLLLqLLLLLLLqqq......",
    "...LLKLLKKLLLqLKLKLLLKqq......",
    "..EEKKLKKLLLLqLLLKKLKKLL......",
    "KKEEKKKKKKLLLqLLLKKKKKKL......",
    "..ELLKEEEKKKqqqqLLKEEEKKK.....",
    "...LKKEWEKKL....LKKEWEKKL.....",
    "...KKKEEEKLL....KKKEEEKLL.....",
    "....LKKKKKK......LKKKKKK......",
    "....LLKKLKK......LLKKLKK......",
    "......KKL..........KKL........",
};
/* robot andando (ruedas, cuadro 1) */
static const char *const ART_P_RUN1[] = {
    "..............................",
    "..............................",
    "..............................",
    "..............................",
    "...LQQQQQQQQQQQQQQQQQQL.......",
    "...LLLLLLLLLLqLLLLLLLqqq......",
    "...LLKLLKKLLLqLKLKLLLKqq......",
    "..EEKKLKKLLLLqLLLKKLKKLL......",
    "KKEEKKKKKKLLLqLLLKKKKKKL......",
    "..ELLKEEEKKKqqqqLLKEEEKKK.....",
    "...LKKEWEKKL....LKKEWEKKL.....",
    "...KKKEEEKLL....KKKEEEKLL.....",
    "....LKKKKKK......LKKKKKK......",
    "....LLKKLKK......LLKKLKK......",
    "......KKL..........KKL........",
};
/* robot andando (ruedas, cuadro 2) */
static const char *const ART_P_RUN2[] = {
    "..............................",
    "..............................",
    "..............................",
    "..............................",
    "...LQQQQQQQQQQQQQQQQQQL.......",
    "...LLLLLLLLLLqLLLLLLLqqq......",
    "...LLKKKKKLLLqLKLKLKKKqq......",
    "..EEKLLKLLLLLqLLLKLLKLLL......",
    "KKEEKKKKKKKLLqLLLKKKKKKK......",
    "..ELKKEEEKKLqqqqLKKEEEKKL.....",
    "...LKKEWEKKL....LKKEWEKKL.....",
    "...LKKEEEKKL....LKKEEEKKL.....",
    "....KKKKKKK......KKKKKKK......",
    "....KLLKLLL......KLLKLLL......",
    "......KKK..........KKK........",
};
/* robot en el aire */
static const char *const ART_P_JUMP[] = {
    "..............................",
    "..............................",
    "..............................",
    "..............................",
    "...LQQQQQQQQQQQQQQQQQQL.......",
    "...LLLLLLLLLLqLLLLLLLqqq......",
    "...LLKLKKKLLLqLKLKLLKKqq......",
    "..EEKLLKKLLLLqLLLKLLKKLL......",
    "KKEEKKKKKKKLLqLLLKKKKKKK......",
    "..ELLKEEEKKKqqqqLLKEEEKKK.....",
    "...LKKEWEKKL....LKKEWEKKL.....",
    "...KKKEEEKLL....KKKEEEKLL.....",
    "....KKKKKKK......KKKKKKK......",
    "....LLKKLLK......LLKKLLK......",
    "......KKL..........KKL........",
};
/* robot completo con brazo (portada) */
static const char *const ART_P_FULL[] = {
    "..............................",
    "..............................",
    "..............................",
    "..............................",
    "...LQQQQQQQQQQQQQQQQQQL.......",
    "...LLLLLLLLLLqLLLLLLLqqQQQQQ..",
    "...LLKLLKKLLLqLKLKLLLKqLLLLLW.",
    "..EEKKLKKLLLLqLLLKKLKKLLLLLLB.",
    "KKEEKKKKKKLLLqLLLKKKKKKLLLLY..",
    "..ELLKEEEKKKqqqqLLKEEEKKK.....",
    "...LKKEWEKKL....LKKEWEKKL.....",
    "...KKKEEEKLL....KKKEEEKLL.....",
    "....LKKKKKK......LKKKKKK......",
    "....LLKKLKK......LLKKLKK......",
    "......KKL..........KKL........",
};
/* brazo con la camara: gira de 0 a 90 grados alrededor de su base (a la izquierda) 9x4, x2 */
static const char *const ART_P_ARM[] = {
    ".QQQQQQ..",
    "qLLLLLLLW",
    "qLLLLLLLY",
    ".LLLLLLL.",
};

/* Cucaracha trepadora: camina por la pared y el techo (vista desde arriba, cabeza a la derecha;
 * el juego la gira hacia donde camina) 12x8, x2 — 2 cuadros: patas */
static const char *const ART_CRAWL1[] = {
    "...c..c..c..",
    "....c.c.c...",
    "..CCCCCCCc.c",
    ".CHHCCCCCcc.",
    ".CHHCCCCCcc.",
    "..CCCCCCCc.c",
    "....c.c.c...",
    "...c..c..c..",
};
static const char *const ART_CRAWL2[] = {
    "..c..c..c...",
    "...c.c.c....",
    "..CCCCCCCc.c",
    ".CHHCCCCCcc.",
    ".CHHCCCCCcc.",
    "..CCCCCCCc.c",
    "...c.c.c....",
    "..c..c..c...",
};

/* Cucaracha que camina (mirando a la derecha) 14x9, x2 — 2 cuadros: patas */
static const char *const ART_WALK1[] = {
    "..........c...",
    "...CCCCC...c..",
    ".CCHHCCCCc.c..",
    "CCHHCCCCCCCcc.",
    "CCCCCCCCCCCKcc",
    ".ccccccccccc..",
    ".c.c.c..c.c...",
    "c..c..c.c..c..",
    "..............",
};
static const char *const ART_WALK2[] = {
    "...........c..",
    "...CCCCC..c...",
    ".CCHHCCCCc.c..",
    "CCHHCCCCCCCcc.",
    "CCCCCCCCCCCKcc",
    ".ccccccccccc..",
    "..c.c.c..c.c..",
    ".c..c..c..c...",
    "..............",
};

/* Cucaracha escupidora (no camina, escupe acido) 16x16, x2 */
static const char *const ART_TURRET[] = {
    "....c......c....",
    ".....c....c.....",
    "......CCCC......",
    ".....CKCCKC.....",
    ".....CCggCC.....",
    "....cCCCCCCc....",
    "...c.CHHCCC.c...",
    "..c.CHHCCCCC.c..",
    ".c..CCCCCCCC..c.",
    "....CCCCCCCC....",
    "...cCCCCCCCCc...",
    "..c.CCCCCCCC.c..",
    ".c..cCCCCCCc..c.",
    ".....cccccc.....",
    "....c..cc..c....",
    "...c..c..c..c...",
};

/* Moneda 8x8, x2 (2 cuadros: gira) */
static const char *const ART_COIN1[] = {
    "..YYYY..",
    ".YYWYYY.",
    "YYWYYYYO",
    "YYWYYYYO",
    "YYWYYYYO",
    "YYYYYYYO",
    ".YYYYYO.",
    "..OOOO..",
};
static const char *const ART_COIN2[] = {
    "...YY...",
    "..YWYO..",
    "..YWYO..",
    "..YWYO..",
    "..YWYO..",
    "..YYYO..",
    "..YYYO..",
    "...OO...",
};

/* Pinchos 16x8, x2 (ocupan la mitad de abajo del bloque) */
static const char *const ART_SPIKES[] = {
    "...W.......W....",
    "...E.......E....",
    "..EEE.....EEE...",
    "..EEE.....EEE...",
    ".EEEEE...EEEEE..",
    ".EEEEE...EEEEE..",
    "EEEEEEE.EEEEEEE.",
    "LLLLLLLLLLLLLLLL",
};

/* Corazon 7x6, x3 */
static const char *const ART_HEART[] = {
    ".RR.RR.",
    "RWRRRRR",
    "RRRRRRR",
    ".RRRRR.",
    "..RRR..",
    "...R...",
};
static const char *const ART_HEART_EMPTY[] = {
    ".LL.LL.",
    "LLLLLLL",
    "LLLLLLL",
    ".LLLLL.",
    "..LLL..",
    "...L...",
};

/* Explosion 9x9, x3 */
static const char *const ART_PUFF1[] = {
    "....Y....",
    ".Y..O..Y.",
    "..OOYOO..",
    "..OYWYO..",
    "YOYWWWYOY",
    "..OYWYO..",
    "..OOYOO..",
    ".Y..O..Y.",
    "....Y....",
};
static const char *const ART_PUFF2[] = {
    "R...O...R",
    "..R...R..",
    "O..O.O..O",
    "...R.R...",
    ".O.....O.",
    "...R.R...",
    "O..O.O..O",
    "..R...R..",
    "R...O...R",
};

/* --------------------------- TEXTURAS DE LA ALCANTARILLA (16 px = 32 px en pantalla) */
/* pared de ladrillos del fondo (se repite) */
static const char *const ART_TEX_WALL[] = {
    "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM",
    "MdDddddddDdDDdDDMDDddddDdDDdDdDD",
    "MDDDDDDdDdDDDDDDMDDDDDDDDDDDDDDd",
    "MDDDDDdDDdDDDDDDMDDDDDDdDDDDDDDD",
    "MDDDdDDDdDDDDDDdMDdDDDDDDDDDDDDD",
    "MDDDDDDDDDDDDDDDMddDDDDDDDDDDDDd",
    "MDDDDdDDDDDDDDDdMDDdDDDdDDDDDdDD",
    "MdDdDDDdDDDDDdDDMDDdDdDdDdDDDddd",
    "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM",
    "DDDdDDDDMDddddDDddDDddDDMDDDdddd",
    "DDdDDDDDMDDDDDDDDDDDdDdDMdDdDDdD",
    "dDdDDDDDMDDDDDdDDdDddDDDMDDDDDDD",
    "DddDDDdDMDDDDDdDDDDDDDdDMDdDDDDd",
    "DdDDDDDDMDDDDDDDDDDdDDDDMDdDDDDD",
    "DDdDddDDMDdDDDdDDdDDddDDMDDDDDDD",
    "DDddDdDDMDdDDDdDdDDDDdDdMdddDdDd",
};
/* bloque de piedra del suelo (se repite) */
static const char *const ART_TEX_STONE[] = {
    "hhhhhhhhhhhhhhht",
    "hTtTtTTtTTTTTTTt",
    "hTTTTTTTtTTTTTTt",
    "hTTTTTTTTTtTTTtt",
    "hTTTTTTTTTTtTTTt",
    "hTTTtTtTttTTtTTt",
    "hTTTTTTTTTTtttTt",
    "hTTTTTTTTTTTTTTt",
    "hTTTTtTTtTTTTtTt",
    "hTtTtTTTTTTtTTTt",
    "hTTtTTTtTTtTTTTt",
    "hTTTTTTTTtTTTTtt",
    "hTTTTTTTTTTTTTTt",
    "hTTtTtTTTTTTTTTt",
    "hTTtTTTTTttTTTTt",
    "tttttttttttttttt",
};
/* baba verde encima del suelo (se repite) */
static const char *const ART_TEX_SLIME[] = {
    "VVVVVVVVVVVVVVVV",
    "VVVVVVVVVVVVVVVV",
    "VVvVVVVvVVVVvVVV",
    "vvv..vvvvv.vvv.v",
    ".v....v..v..v...",
    ".V.......V......",
};
/* rejilla metalica (plataforma, se repite) */
static const char *const ART_TEX_GRATE[] = {
    "QQQQQQQQQQQQQQQQ",
    "qqqqqqqqqqqqqqqq",
    "qQ..qQ..qQ..qQ..",
    "qQ..qQ..qQ..qQ..",
    "qQ..qQ..qQ..qQ..",
    "qQ..qQ..qQ..qQ..",
    "qQ..qQ..qQ..qQ..",
    "qQ..qQ..qQ..qQ..",
    "qQ..qQ..qQ..qQ..",
    "qqqqqqqqqqqqqqqq",
    "xXxXxXxXxXxXxXxX",
};
/* ladrillo oxidado que se rompe con la cabeza */
static const char *const ART_TEX_CRATE[] = {
    "XXXXXXXMXXXXXXXM",
    "xxxxxXxMXXxxxxxM",
    "xxxXxXxMxxxxxxXM",
    "MMMMMMMMMMMMMMMM",
    "XXXMXXXXXXXMXXXX",
    "xxxMxxxxxxxMxxxx",
    "xxxMxxxxXxxMxxxx",
    "MMMMMMMMMMMMMMMM",
    "XXXXXXXMXXXXXXXM",
    "xxxxxxxMxxxxxxxM",
    "xxxxxXxMxXxxxxxM",
    "MMMMMMMMMMMMMMMM",
    "XXXMXXXXXXXMXXXX",
    "XxxMxxxxxxXMxxxx",
    "xxxMxxxxxxxMXxxx",
    "MMMMMMMMMMMMMMMM",
};
/* superficie del agua toxica (se repite y se mueve) */
static const char *const ART_TEX_WATER[] = {
    "....AAA.....AAA.",
    "..AAaaaAA.AAaaaA",
    "AAaaaaaaaAaaaaaa",
    "aaaaaaAaaaaaaaaa",
    "aaaaaaAaaAaAaaAa",
    "aaaaaaaaaaaaaaaa",
    "aaaaaaaaaaaaaaAa",
    "aaaaaaaaaaaaaaaa",
};

/* --------------------------- TEXTURAS DEL TUNEL (nivel 2) */
/* piso / techo de concreto del tunel (se repite) */
static const char *const ART_TEX_CFLOOR[] = {
    "kLLkkLkkLkLkkkLk",
    "kkJJJJkJJJkkJJJJ",
    "JjJjnJJJJJjJJjjJ",
    "JJJjJJJJJJjJJJJJ",
    "JJJJJJjJJJJJjJJJ",
    "JJJJJJJJjJJnJJJJ",
    "JjJJjJJJJJJJjjJJ",
    "JJjjJJJJnJJjJJJj",
    "JJJJjJJJJnJJJJJJ",
    "JJJJJJJJJJJJjJJJ",
    "jjJJJjJJJJJJJJjJ",
    "JJJJJJJJJJjJJJjJ",
    "JjJJjJJjjjJJJJJJ",
    "JjJJJJJJJJJJJJjJ",
    "JJJjJJJJJJJJJJJJ",
    "jjjjjjjjjjjjjjjj",
};
/* escombros (bloque solido; se destruye a tiros) */
static const char *const ART_TEX_RUBBLE[] = {
    "...k..kkkkJJJJJ.",
    ".kkkJJkkkJJnJnk.",
    "kkkJJJkkJJJJkkkJ",
    "kkJJJkkJJJJJkkJJ",
    "kJJJJJJnJJJkkJJJ",
    "JJJJJMkJnJJJJJJJ",
    "JJnJkkkJJJJMJJJM",
    "jJJkkkJJJJMkkkMJ",
    "jjkkkJJJJnkkkJJn",
    "kkkJJJnJnMkknJJJ",
    "kkJJJJJJMkkJJJJJ",
    "kJJnJJJMMkJJJJJM",
    "JJnJJMMkkknJJJMM",
    "JJJJMMMkknnJJMMM",
    "JJJMMMkkJnJJMMjj",
    "JJMMMjjJJJJMjjjj",
};
/* escombros: la piedra de arriba de un monton (forma irregular) */
static const char *const ART_TEX_RUBBLE_TOP[] = {
    "........k.......",
    "......kkkkk.....",
    "....kkkkJJJkk...",
    "...kJkkJJJJJkk..",
    "..kJJJJnJJJkkJ..",
    ".kJJJMkJnJJJJJk.",
    ".JnJkkkJJJJMJJJk",
    "kJJkkkJJJJMkkkMJ",
    "jjkkkJJJJnkkkJJn",
    "kkkJJJnJnMkknJJJ",
    "kkJJJJJJMkkJJJJJ",
    "kJJnJJJMMkJJJJJM",
    "JJnJJMMkkknJJJMM",
    "JJJJMMMkknnJJMMM",
    "JJJMMMkkJnJJMMjj",
    "JJMMMjjJJJJMjjjj",
};
/* escombros: la punta de abajo de un derrumbe que cuelga del techo */
static const char *const ART_TEX_RUBBLE_BOT[] = {
    "JJMMMjjJJJJMjjjj",
    "JJJMMMMMJnJJMMjj",
    "JJJJMMMMMnnJJMMM",
    "JJnJJMMMMMnJJJMM",
    "MJJnJJJMMMJJJJJM",
    "MMJJJJJJMMMJJJJJ",
    "MMMJJJnJnMMMnJJJ",
    "jjMMMJJJJnMMMJJn",
    "MJJMMMJJJJMMMMMJ",
    ".JnJMMMJJJJMJJJM",
    ".MJJJMMJnJJJJJM.",
    "..MJJJJnJJJMMJ..",
    "...MJMMJJJJJMM..",
    "....MMMMJJJMM...",
    "......MMMMM.....",
    "........M.......",
};
/* agua turbia del tunel (se repite y se mueve) */
static const char *const ART_TEX_WATER2[] = {
    "...UUU......UUU.",
    ".UUuuuUU..UUuuuU",
    "UUuuuuuuuUuuuuuu",
    "Uuuuuuuuuuuuuuuu",
    "uuuuuuuuuuuuuuuu",
    "uuuuuuuUuuuUuuuu",
    "uuuUuuuuuUuuuuuu",
    "uuuuuuuuuuuUUuuu",
};
/* basura y piedritas sueltas en el piso (decoracion) */
static const char *const ART_DEBRIS[] = {
    "................",
    "......WW........",
    "......WnW...k...",
    "..kk...W....kJ..",
    ".kJJj..G....JJj.",
    "kJJjjj.GG.kkJjjj",
    "jjjjjj.kJJjjjjjj",
    "................",
};
/* premio: caca (sale a veces al romper escombros; tocarla da vida) 10x9, x2 */
static const char *const ART_POOP[] = {
    "....NN....",
    "...NXXN...",
    "....NNN...",
    "..NXXXXN..",
    ".NXXNNXXN.",
    "..NNNNNN..",
    ".NXXXXXXN.",
    "NXXNNNNXXN",
    "NNNNNNNNNN",
};
/* rampa que sube hacia la derecha (2 bloques de largo, sube 1). La que baja es el espejo. 32x16, x2 */
static const char *const ART_TEX_RAMP[] = {
    "..............................kN",
    "............................NNJJ",
    "..........................NkJJJj",
    "........................kkJJJJJJ",
    "......................kkJJJJnjnJ",
    "...................NkNJjjJJJjjJJ",
    "..................dkjJJJJJJnJJJJ",
    "................NkJJJJJjnJJJJJJJ",
    "..............NkJJJJJJJjJJJJJJJJ",
    "............dkJJJnJJJJJjnJJJJJJJ",
    "..........kkJJJJJJJjJJJjJJJJJjJJ",
    "........NNjJNJNJJjjJJJJJJJJJJJjJ",
    "......kNJJJJJjJJnJJNjjJJJJJJJJJJ",
    "....NkJjjJnJJJnJJJJJJJjJjJNJJjJj",
    "..kkJJJjJJJJjJnJJJJJjnJJJJNJJJJJ",
    "kkNjNjjNNjjNNjjjjNjjjNjjjjjjjjjj",
};

/* ============================================================================
 *  (de aca para abajo es la logica del juego)
 * ========================================================================== */

#define GW        800
#define GH        480
#define T         32
#define MAP_H     15
#define MAP_MAXW  256

#define MAX_ENEMIES  40
#define MAX_COINS   128
#define MAX_BRICKS   64
#define MAX_PB        8
#define MAX_EB       12
#define MAX_PUFF      8

#define ART_ROWS(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define MAX_RUBBLE  128

/* tamaño del robot (caja de choque) y donde se dibuja su imagen respecto de esa caja */
#define PLAYER_W        54
#define PLAYER_H        22
#define PLAYER_SPR_DX_R  4   /* mirando a la derecha (el cable queda atras, a la izquierda) */
#define PLAYER_SPR_DX_L  2   /* mirando a la izquierda (imagen espejada) */
#define PLAYER_SPR_DY    8

/* brazo de la camara: sube/baja de a poco (como el servo del robot real) */
#define AIM_SPEED      150.0f  /* grados por segundo mientras se mantiene arriba/abajo (solo el juego) */
#define AIM_MIN        -35.0f  /* cuanto puede bajar la camara (grados, negativo = hacia abajo) */
#define AIM_MAX         90.0f  /* cuanto puede subir (90 = derecho hacia arriba) */
#define ARM_BASE_XR     45     /* base del brazo dentro de la imagen del robot (mirando a la derecha) */
#define ARM_BASE_XL     15     /*                                             (mirando a la izquierda) */
#define ARM_BASE_Y      13
#define ARM_PIVOT_X      2     /* punto de giro dentro de la imagen del brazo */
#define ARM_PIVOT_Y      3
#define ARM_LEN         16     /* de la base a la lente: de ahi salen los disparos */

/* Niveles en orden: dibujo, tema visual y nombre que se muestra al empezar */
typedef enum { THEME_SEWER, THEME_TUNNEL } theme_t;
typedef struct { const char *const *rows; int nrows; theme_t theme; const char *name; } level_def_t;
static const level_def_t LEVELS[] = {
    { LEVEL_1, ART_ROWS(LEVEL_1), THEME_TUNNEL, "NIVEL 1 - EL TUNEL" },
};
#define N_LEVELS ((int)(sizeof(LEVELS) / sizeof(LEVELS[0])))

#if LV_FONT_MONTSERRAT_32
#define FONT_BIG (&lv_font_montserrat_32)
#else
#define FONT_BIG LV_FONT_DEFAULT
#endif
#if LV_FONT_MONTSERRAT_20
#define FONT_MID (&lv_font_montserrat_20)
#else
#define FONT_MID LV_FONT_DEFAULT
#endif
#if LV_FONT_MONTSERRAT_14
#define FONT_SMALL (&lv_font_montserrat_14)
#else
#define FONT_SMALL LV_FONT_DEFAULT
#endif

/* ---------------------------------------------------------------- sprites */

typedef struct { lv_image_dsc_t dsc; uint8_t *buf; int w, h; } sprite_t;

enum { PF_IDLE, PF_RUN1, PF_RUN2, PF_JUMP, PF_COUNT };
static sprite_t spr_player[PF_COUNT][2]; /* [cuadro][0=der,1=izq] */
static sprite_t spr_walk[3][2][2];       /* [tipo][cuadro][dir]  tipo: 0 marron, 1 negra, 2 blanca */
static sprite_t spr_arm[2], spr_full, spr_crawl[3][2];  /* brazo de la camara [dir], robot completo, trepadora [tipo][cuadro] */
static sprite_t spr_turret, spr_coin[2], spr_spikes, spr_heart, spr_heart_empty, spr_puff[2];
static sprite_t spr_tex_wall, spr_tex_stone, spr_tex_slime, spr_tex_grate, spr_tex_crate, spr_tex_water;
static sprite_t spr_tex_cfloor, spr_tex_rubble, spr_tex_water2, spr_debris;
static sprite_t spr_tex_rubble_top, spr_tex_rubble_bot;
static sprite_t spr_ramp[2];
static sprite_t spr_poop;  /* [0] sube a la derecha, [1] baja (espejo) */  /* monton (arriba irregular) / derrumbe (punta abajo) */
static bool     s_sprites_ready;

static bool pal_lookup(char c, uint32_t *rgb)
{
    for (size_t i = 0; i < sizeof(PALETTE) / sizeof(PALETTE[0]); i++)
        if (PALETTE[i].key == c) { *rgb = PALETTE[i].rgb; return true; }
    return false;
}

/* Las imagenes de los juegos van a la PSRAM (32 MB) y NO al pool de LVGL: en la placa ese pool
 * es de solo 256 KB y lo comparte toda la interfaz (ver managed_components/lv_conf.h). */
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
static void *game_alloc(size_t n)
{
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : malloc(n);
}
#else
static void *game_alloc(size_t n) { return malloc(n); }
#endif

/* from/to: cambia letras del dibujo al armarlo (asi salen las cucarachas negras y blancas
 * del mismo dibujo). NULL = sin cambios. */
static void sprite_build_ex(sprite_t *s, const char *const *art, int rows, int scale, bool mirror,
                            const char *from, const char *to)
{
    int cols = 0;
    for (int r = 0; r < rows; r++) { int l = (int)strlen(art[r]); if (l > cols) cols = l; }
    s->w = cols * scale;
    s->h = rows * scale;
    uint32_t stride = (uint32_t)s->w * 4, size = stride * (uint32_t)s->h;
    s->buf = game_alloc(size);
    if (!s->buf) { s->w = s->h = 0; return; }
    memset(s->buf, 0, size);
    for (int r = 0; r < rows; r++) {
        int len = (int)strlen(art[r]);
        for (int c = 0; c < len; c++) {
            uint32_t rgb;
            char ch = art[r][c];
            if (from && ch) { const char *p = strchr(from, ch); if (p) ch = to[p - from]; }
            if (!pal_lookup(ch, &rgb)) continue;
            int dc = mirror ? (cols - 1 - c) : c;
            for (int dy = 0; dy < scale; dy++) {
                uint8_t *p = s->buf + (uint32_t)(r * scale + dy) * stride + (uint32_t)(dc * scale) * 4;
                for (int dx = 0; dx < scale; dx++, p += 4) {
                    p[0] = rgb & 0xFF; p[1] = (rgb >> 8) & 0xFF; p[2] = (rgb >> 16) & 0xFF; p[3] = 0xFF;
                }
            }
        }
    }
    memset(&s->dsc, 0, sizeof(s->dsc));
    s->dsc.header.magic  = LV_IMAGE_HEADER_MAGIC;
    s->dsc.header.cf     = LV_COLOR_FORMAT_ARGB8888;
    s->dsc.header.w      = (uint32_t)s->w;
    s->dsc.header.h      = (uint32_t)s->h;
    s->dsc.header.stride = stride;
    s->dsc.data_size     = size;
    s->dsc.data          = s->buf;
}

static void sprite_build(sprite_t *s, const char *const *art, int rows, int scale, bool mirror)
{
    sprite_build_ex(s, art, rows, scale, mirror, NULL, NULL);
}
#define BUILD(s, a, sc, m) sprite_build(&(s), a, ART_ROWS(a), sc, m)
#define BUILD_SUB(s, a, sc, m, from, to) sprite_build_ex(&(s), a, ART_ROWS(a), sc, m, from, to)

static void sprites_init(void)
{
    if (s_sprites_ready) return;
    for (int m = 0; m < 2; m++) {
        BUILD(spr_player[PF_IDLE][m], ART_P_IDLE, 2, m);
        BUILD(spr_player[PF_RUN1][m], ART_P_RUN1, 2, m);
        BUILD(spr_player[PF_RUN2][m], ART_P_RUN2, 2, m);
        BUILD(spr_player[PF_JUMP][m], ART_P_JUMP, 2, m);
        BUILD(spr_arm[m], ART_P_ARM, 2, m);
        for (int k = 0; k < 3; k++) {
            BUILD_SUB(spr_walk[k][0][m], ART_WALK1, 2, m, KIND_FROM[k], KIND_TO[k]);
            BUILD_SUB(spr_walk[k][1][m], ART_WALK2, 2, m, KIND_FROM[k], KIND_TO[k]);
        }
    }
    BUILD(spr_turret, ART_TURRET, 2, false);
    BUILD(spr_full, ART_P_FULL, 2, false);
    for (int k = 0; k < 3; k++) {
        BUILD_SUB(spr_crawl[k][0], ART_CRAWL1, 2, false, KIND_FROM[k], KIND_TO[k]);
        BUILD_SUB(spr_crawl[k][1], ART_CRAWL2, 2, false, KIND_FROM[k], KIND_TO[k]);
    }
    BUILD(spr_coin[0], ART_COIN1, 2, false);
    BUILD(spr_coin[1], ART_COIN2, 2, false);
    BUILD(spr_spikes, ART_SPIKES, 2, false);
    BUILD(spr_heart, ART_HEART, 3, false);
    BUILD(spr_heart_empty, ART_HEART_EMPTY, 3, false);
    BUILD(spr_puff[0], ART_PUFF1, 3, false);
    BUILD(spr_puff[1], ART_PUFF2, 3, false);
    BUILD(spr_tex_wall,  ART_TEX_WALL,  2, false);
    BUILD(spr_tex_stone, ART_TEX_STONE, 2, false);
    BUILD(spr_tex_slime, ART_TEX_SLIME, 2, false);
    BUILD(spr_tex_grate, ART_TEX_GRATE, 2, false);
    BUILD(spr_tex_crate, ART_TEX_CRATE, 2, false);
    BUILD(spr_tex_water, ART_TEX_WATER, 2, false);
    BUILD(spr_tex_cfloor,   ART_TEX_CFLOOR,   2, false);
    BUILD(spr_tex_rubble,   ART_TEX_RUBBLE,   2, false);
    BUILD(spr_tex_rubble_top, ART_TEX_RUBBLE_TOP, 2, false);
    BUILD(spr_ramp[0], ART_TEX_RAMP, 2, false);
    BUILD(spr_poop, ART_POOP, 2, false);
    BUILD(spr_ramp[1], ART_TEX_RAMP, 2, true);
    BUILD(spr_tex_rubble_bot, ART_TEX_RUBBLE_BOT, 2, false);
    BUILD(spr_tex_water2,   ART_TEX_WATER2,   2, false);
    BUILD(spr_debris,       ART_DEBRIS,       2, false);
    s_sprites_ready = true;
}

/* --------------------------------------------------------------- entidades */

typedef enum { EN_WALKER, EN_TURRET, EN_CRAWLER } en_type_t;

typedef struct {
    lv_obj_t *obj;
    en_type_t type;
    bool      alive, on_ground;
    int       hp, frame, dir;
    float     x, y, vx, vy, w, h;
    int       timer_ms, flash_ms;
    float     ang, hx;      /* trepadora: hacia donde camina (grados) y su zona */
    int       kind;         /* 0 marron, 1 negra, 2 blanca */
    int       dive_ms;      /* trepadora: tiempo que le queda lanzandose al robot */
} enemy_t;

typedef struct { lv_obj_t *obj; bool on; float x, y, vx, vy; int w, h; } bullet_t;
typedef struct { lv_obj_t *obj; bool on; float x, y; } coin_t;
typedef struct { lv_obj_t *obj; int tx, ty; bool on; } brick_t;
typedef struct { lv_obj_t *obj; int tx, ty, hp; bool on, falling; float fy; } rubble_t;  /* fy: altura dibujada (cae animado) */
typedef struct { lv_obj_t *obj; bool on; int age, frame; } puff_t;

typedef struct {
    float x, y, vx, vy;
    float w, h;
    bool  on_ground, alive;
    int   facing;          /* 1 derecha, -1 izquierda */
    int   coyote_ms, jbuf_ms, fire_ms, invuln_ms, knock_ms, anim_ms;
    int   health;          /* vida 0..100 (barra) */
    float aim;             /* angulo del brazo de la camara: 0 = adelante, 90 = arriba, negativo = abajo */
} player_t;

typedef enum { GS_TITLE, GS_PLAY, GS_DYING, GS_CLEAR, GS_OVER } game_state_t;

/* ------------------------------------------------------------------ estado */

static bool         s_open;
static lv_obj_t    *s_prev_scr, *s_scr, *s_root, *s_far, *s_mid, *s_world;
static lv_timer_t  *s_timer;

static char         s_map[MAP_H][MAP_MAXW + 1];
static int          s_map_w;
static float        s_start_x, s_start_y, s_cp_x, s_cp_y;
static float        s_flag_x;
static lv_obj_t    *s_cp_head;
static bool         s_cp_taken;
static float        s_cp_tile_x;

static player_t     P;
static lv_obj_t    *s_player_obj, *s_arm_obj;
static enemy_t      s_en[MAX_ENEMIES];  static int s_n_en;
static coin_t       s_coin[MAX_COINS];  static int s_n_coin;
static brick_t      s_brick[MAX_BRICKS]; static int s_n_brick;
static rubble_t     s_rubble[MAX_RUBBLE]; static int s_n_rubble;
static int          s_level;            /* indice en LEVELS[] */
#define MAX_PICKUPS 8
typedef struct { lv_obj_t *obj; bool on, on_ground; float x, y, vx, vy; int age; } pickup_t;
static pickup_t     s_pick[MAX_PICKUPS];
#define MAX_FLOATS 4
typedef struct { lv_obj_t *obj; bool on; float x, y; int age; } floattxt_t;
static floattxt_t   s_float[MAX_FLOATS];
static theme_t      s_theme;
static int          s_banner_ms;        /* cuanto tiempo mas se muestra el nombre del nivel */
static lv_obj_t    *s_vig_top, *s_vig_bot; /* sombra arriba/abajo del tubo (nivel tunel) */
static lv_obj_t    *s_dark, *s_dark_img, *s_dark_r[4];  /* oscuridad: haz de luz + 4 rectangulos alrededor */
static int          s_dark_idx = -1;
static int          s_light_level = 1;   /* nivel pedido: 1=25% 2=50% 3=75% 4=100% */
static int          s_light_eff = 1;     /* nivel en uso (baja a 25% si se acabo la energia) */
static lv_obj_t    *s_lbl_light;
static int          s_shown_boost = -1;
static bullet_t     s_pb[MAX_PB];
static bullet_t     s_eb[MAX_EB];
static puff_t       s_puff[MAX_PUFF];

static game_state_t s_state;
static int          s_state_ms;
static bool         s_paused;
static uint32_t     s_last_tick;
static float        s_cam;
static int          s_score, s_coins, s_lives;
static int          s_shown_score = -1, s_shown_coins = -1, s_shown_lives = -1, s_shown_hearts = -1; /* hearts = vida mostrada */
static int          s_anim_ms, s_anim_frame;

static uint8_t      s_touch_in, s_ext_in, s_prev_in;
/* palancas analogicas desde afuera (consola / simulador): -1..1 */
static volatile float s_ext_move = 0;     /* motor: + avanza, - retrocede (velocidad = cuanto se empuja) */
static volatile float s_ext_aimrate = 0;  /* camara: + sube, - baja (rapidez = cuanto se empuja) */

/* Joysticks en pantalla (como MODOS > Control Digital): [0] motor (izquierda), [1] camara (derecha).
 * En la placa se leen con multitouch (los dos a la vez, ver game_platform_set_touch_reader);
 * en el simulador (un solo puntero) con los eventos normales de LVGL. */
#define VJOY_R          70      /* radio de la base */
#define VJOY_KNOB_R     28      /* radio de la perilla */
#define VJOY_MOTOR_DZ   0.12f   /* zona muerta del motor (= CD_DEADZONE del Control Digital) */
#define VJOY_AIM_MIN    0.35f   /* empuje minimo para mover la camara (= CD_SERVO_AXIS_MIN) */
typedef struct { lv_obj_t *base, *knob; int cx, cy; float x, y; bool on; } vjoy_t;
static vjoy_t  s_vjoy[2];
static float   s_touch_move = 0, s_touch_aim = 0;   /* salida de los joysticks de pantalla */
static uint8_t (*s_touch_reader)(lv_point_t *pts, uint8_t max) = NULL;
/* renglon de diagnostico (lo escribe main.c con lo que llega del joystick de la consola) */
static char          s_dbg_txt[96];
static volatile bool s_dbg_dirty = false;
static lv_obj_t     *s_lbl_dbg;
static void vjoy_poll(void);

/* HUD / overlays */
static lv_obj_t *s_lbl_score, *s_lbl_coins, *s_lbl_lives, *s_hp_bg, *s_hp_fill;
static lv_obj_t *s_lbl_msg, *s_lbl_sub, *s_btn_pause, *s_lbl_pause, *s_title_box, *s_title_blink;
static lv_obj_t *s_ctrl_box, *s_hud_bg;

/* --------------------------------------------------------------- helpers */

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static void show(lv_obj_t *o, bool on)
{
    if (!o) return;
    if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}
static bool overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

static lv_obj_t *make_rect(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color, int radius)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return o;
}
static lv_obj_t *make_sprite(lv_obj_t *parent, const sprite_t *s)
{
    lv_obj_t *o = lv_image_create(parent);
    lv_image_set_src(o, &s->dsc);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return o;
}
static lv_obj_t *make_label(lv_obj_t *parent, const lv_font_t *f, uint32_t color, const char *txt)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, txt);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
    return l;
}
static lv_obj_t *make_container(lv_obj_t *parent, int w, int h)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, 0, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

/* --------------------------------------------------------------- mapa */

static bool is_solid_ch(char c) { return c == '#' || c == '=' || c == 'B' || c == 'R'; }

static char map_at(int tx, int ty)
{
    if (ty < 0 || ty >= MAP_H || tx < 0 || tx >= s_map_w) return '.';
    return s_map[ty][tx];
}

static bool solid_at(int tx, int ty)
{
    if (tx < 0 || tx >= s_map_w) return true;   /* paredes invisibles en los extremos */
    if (ty < 0 || ty >= MAP_H) return false;    /* arriba: aire; abajo: vacio (caida) */
    return is_solid_ch(s_map[ty][tx]);
}

static int fl(float v) { return (int)floorf(v / T); }

static bool box_solid(float x, float y, float w, float h)
{
    int tx0 = fl(x), tx1 = fl(x + w - 0.01f), ty0 = fl(y), ty1 = fl(y + h - 0.01f);
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++)
            if (solid_at(tx, ty)) return true;
    return false;
}

/* mueve una caja con colision contra el mapa; devuelve bits: 1=pared X, 2=suelo, 4=techo */
__attribute__((unused))   /* solo se usa con CAN_JUMP 1 */
static int move_box(float *x, float *y, float w, float h, float *vx, float *vy, float dt)
{
    int hit = 0;
    float nx = *x + *vx * dt;
    if (box_solid(nx, *y, w, h)) {
        if (*vx > 0) nx = (float)(fl(nx + w) * T) - w - 0.01f;
        else         nx = (float)((fl(nx) + 1) * T);
        *vx = 0;
        hit |= 1;
    }
    *x = nx;
    float ny = *y + *vy * dt;
    if (box_solid(*x, ny, w, h)) {
        if (*vy > 0) { ny = (float)(fl(ny + h) * T) - h - 0.01f; hit |= 2; }
        else         { ny = (float)((fl(ny) + 1) * T); hit |= 4; }
        *vy = 0;
    }
    *y = ny;
    return hit;
}

/* --------------------------------------------- piso con rampas (robot que no salta) */

#define STEP_UP 14   /* desnivel que se trepa solo (lo justo para las rampas, no para un bloque) */

static bool is_ramp(char c) { return c == 'u' || c == 'd'; }

/* altura del piso en la columna x, buscando desde y0 hacia abajo (incluye rampas) */
static float ground_at(float x, float y0)
{
    int tx = fl(x);
    for (int ty = fl(y0); ty < MAP_H; ty++) {
        if (ty < 0) continue;
        char ch = map_at(tx, ty);
        if (is_solid_ch(ch)) return (float)(ty * T);
        if (is_ramp(ch)) {
            int c0 = tx, c1 = tx;
            while (map_at(c0 - 1, ty) == ch) c0--;
            while (map_at(c1 + 1, ty) == ch) c1++;
            float k = (x - (float)(c0 * T)) / (float)((c1 - c0 + 1) * T);   /* 0..1 a lo largo de la rampa */
            k = clampf(k, 0, 1);
            float base = (float)((ty + 1) * T);
            return ch == 'u' ? base - k * T : base - (1 - k) * T;
        }
    }
    return 1e9f;   /* no hay piso (vacio) */
}

/* mueve en X (chocando paredes) y apoya la caja en el piso mas alto bajo sus bordes y su centro:
 * asi sube y baja rampas solo, y si el piso se termina, cae. */
static int move_ground(float *x, float *y, float w, float h, float *vx, float *vy, float dt, bool *on_ground)
{
    int hit = 0;
    float nx = *x + *vx * dt;
    float wall_h = h - STEP_UP; if (wall_h < 4) wall_h = 4;   /* la parte de abajo no choca: trepa rampas */
    if (box_solid(nx, *y, w, wall_h)) {
        if (*vx > 0) nx = (float)(fl(nx + w) * T) - w - 0.01f;
        else         nx = (float)((fl(nx) + 1) * T);
        *vx = 0;
        hit |= 1;
    }
    *x = nx;
    float bottom = *y + h, g = 1e9f;
    const float xs[3] = { *x + 4, *x + w / 2, *x + w - 4 };
    for (int i = 0; i < 3; i++) {
        float gi = ground_at(xs[i], *y);
        if (gi < bottom - STEP_UP - 1) continue;   /* eso es una pared, no piso */
        if (gi < g) g = gi;
    }
    if (bottom >= g - 1.0f || (*on_ground && g - bottom < STEP_UP)) {
        *y = g - h; *vy = 0; *on_ground = true;    /* apoyado: sigue la rampa */
    } else {
        *on_ground = false;                         /* en el aire: cae */
        *vy += GRAVITY * dt; if (*vy > MAX_FALL) *vy = MAX_FALL;
        float ny = *y + *vy * dt;
        if (ny + h >= g) { ny = g - h; *vy = 0; *on_ground = true; }
        *y = ny;
    }
    return hit;
}

/* ------------------------------------------------------------- efectos */

static void puff_at(float cx, float cy)
{
    for (int i = 0; i < MAX_PUFF; i++) {
        if (s_puff[i].on) continue;
        s_puff[i].on = true; s_puff[i].age = 0; s_puff[i].frame = 0;
        lv_image_set_src(s_puff[i].obj, &spr_puff[0].dsc);
        lv_obj_set_pos(s_puff[i].obj, (int)(cx - spr_puff[0].w / 2), (int)(cy - spr_puff[0].h / 2));
        lv_obj_move_foreground(s_puff[i].obj);
        show(s_puff[i].obj, true);
        return;
    }
}

static void msg(const char *big, const char *small)
{
    if (big) { lv_label_set_text(s_lbl_msg, big); show(s_lbl_msg, true); } else show(s_lbl_msg, false);
    if (small) { lv_label_set_text(s_lbl_sub, small); show(s_lbl_sub, true); } else show(s_lbl_sub, false);
}

static void set_state(game_state_t st) { s_state = st; s_state_ms = 0; }

/* ------------------------------------------------------------- armado del nivel */

/* imagen que se repite como azulejo hasta llenar w x h */
static lv_obj_t *make_tiled(lv_obj_t *parent, const sprite_t *s, int x, int y, int w, int h)
{
    lv_obj_t *o = lv_image_create(parent);
    lv_image_set_src(o, &s->dsc);
    lv_image_set_inner_align(o, LV_IMAGE_ALIGN_TILE);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

#define N_DRIPS 10
typedef struct { lv_obj_t *obj; float x, y, y0, y1, v; } drip_t;
static drip_t    s_drip[N_DRIPS];
static int       s_n_drip;
static lv_obj_t *s_water;
static float     s_water_off;

static void build_bg_sewer(void)
{
    /* LEJOS (se mueve a 1/4): pared de ladrillos, tuneles con chorros, caño grande y lamparas */
    int far_w = (int)(s_map_w * T * 0.25f) + GW + 200;
    s_far = make_container(s_root, far_w, GH);
    make_tiled(s_far, &spr_tex_wall, 0, 0, far_w, GH);
    for (int x = 120, i = 0; x < far_w; x += 460, i++) {
        int w = 150 + (i % 2) * 40, h = 230;
        lv_obj_t *arch = make_rect(s_far, x, GH - 60 - h, w, h + 80, C_ARCH, 70);
        lv_obj_set_style_border_color(arch, lv_color_hex(C_ARCH_EDGE), 0);
        lv_obj_set_style_border_width(arch, 8, 0);
        lv_obj_t *st = make_rect(s_far, x + w / 2 - 10, GH - 60 - 70, 20, 80, C_STREAM, 4); /* chorro */
        lv_obj_set_style_bg_opa(st, 150, 0);
    }
    lv_obj_t *pipe = make_rect(s_far, 0, 54, far_w, 34, C_PIPE, 0);       /* caño grande */
    lv_obj_set_style_border_color(pipe, lv_color_hex(C_PIPE_DARK), 0);
    lv_obj_set_style_border_width(pipe, 6, 0);
    lv_obj_set_style_border_side(pipe, LV_BORDER_SIDE_BOTTOM, 0);
    for (int x = 60; x < far_w; x += 210) {
        make_rect(s_far, x, 48, 16, 46, C_PIPE_DARK, 2);                  /* uniones */
        make_rect(s_far, x + 30, 88, 26, 10, C_RUST, 3);                  /* oxido */
    }
    for (int x = 300; x < far_w; x += 520) {                              /* lamparas */
        lv_obj_t *g1 = make_rect(s_far, x - 120, 30, 240, 240, C_LIGHT, LV_RADIUS_CIRCLE);
        lv_obj_set_style_bg_opa(g1, 22, 0);
        lv_obj_t *g2 = make_rect(s_far, x - 55, 95, 110, 110, C_LIGHT, LV_RADIUS_CIRCLE);
        lv_obj_set_style_bg_opa(g2, 38, 0);
        make_rect(s_far, x - 3, 94, 6, 46, C_PIPE_DARK, 0);
        make_rect(s_far, x - 14, 138, 28, 14, C_LIGHT, 6);
    }

    /* MEDIO (se mueve a 1/2): caños verticales que gotean */
    int mid_w = (int)(s_map_w * T * 0.5f) + GW + 200;
    s_mid = make_container(s_root, mid_w, GH);
    s_n_drip = 0;
    for (int x = 200, i = 0; x < mid_w; x += 380, i++) {
        int h = 110 + (i * 47) % 120;
        lv_obj_t *p = make_rect(s_mid, x, 0, 40, h, C_PIPE, 0);
        lv_obj_set_style_border_color(p, lv_color_hex(C_PIPE_DARK), 0);
        lv_obj_set_style_border_width(p, 6, 0);
        lv_obj_set_style_border_side(p, LV_BORDER_SIDE_RIGHT, 0);
        make_rect(s_mid, x - 6, h - 16, 52, 16, C_PIPE_DARK, 3);         /* boca */
        make_rect(s_mid, x + 4, h - 44, 14, 18, C_RUST, 3);
        if (s_n_drip < N_DRIPS) {
            drip_t *d = &s_drip[s_n_drip++];
            d->x = (float)(x + 18); d->y0 = (float)h; d->y1 = (float)(GH - 70);
            d->y = d->y0 + (float)lv_rand(0, 200);
            d->v = (float)lv_rand(160, 260);
            d->obj = make_rect(s_mid, (int)d->x, (int)d->y, 4, 9, C_DRIP, 2);
        }
    }
}

/* NIVEL TUNEL: tubo de concreto visto de costado. Pared de concreto con los
 * anillos de las uniones reflejando luz, y cada tanto un ramal que muestra la
 * vista "hacia adentro" del tubo: anillos que se achican hasta una luz. */
/* Imagen opaca en flash. Cada repeticion cubre una pantalla completa. */
enum { TUNNEL_BG_W = GW / 2, TUNNEL_BG_H = GH / 2 };
static const uint16_t tunnel_bg_pixels[] = {
#include "game_tunnel_bg.inc"
};
_Static_assert(sizeof(tunnel_bg_pixels) == TUNNEL_BG_W * TUNNEL_BG_H * 2, "Tamano del fondo del tunel");

static const sprite_t spr_tunnel_bg = {
    .dsc = {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_RGB565,
            .w = TUNNEL_BG_W,
            .h = TUNNEL_BG_H,
            .stride = TUNNEL_BG_W * 2,
        },
        .data_size = sizeof(tunnel_bg_pixels),
        .data = (const uint8_t *)tunnel_bg_pixels,
    },
    .w = TUNNEL_BG_W,
    .h = TUNNEL_BG_H,
};

/* El fondo se guarda chico en el programa (ahorra memoria) y se agranda una sola vez,
 * al abrir el juego, a pantalla completa en la PSRAM: asi la placa solo lo copia en cada
 * cuadro (rapido), en vez de recalcular el estirado todo el tiempo. */
static sprite_t s_bg_big;
static const sprite_t *tunnel_bg_full(void)
{
    if (s_bg_big.buf) return &s_bg_big;
    uint16_t *big = game_alloc((size_t)GW * GH * 2);
    if (!big) return &spr_tunnel_bg;               /* sin memoria: usa la chica (se estira) */
    for (int y = 0; y < GH; y++) {
        const uint16_t *src = &tunnel_bg_pixels[(y * TUNNEL_BG_H / GH) * TUNNEL_BG_W];
        for (int x = 0; x < GW; x++) big[y * GW + x] = src[x * TUNNEL_BG_W / GW];
    }
    memset(&s_bg_big.dsc, 0, sizeof(s_bg_big.dsc));
    s_bg_big.dsc.header.magic  = LV_IMAGE_HEADER_MAGIC;
    s_bg_big.dsc.header.cf     = LV_COLOR_FORMAT_RGB565;
    s_bg_big.dsc.header.w      = GW;
    s_bg_big.dsc.header.h      = GH;
    s_bg_big.dsc.header.stride = GW * 2;
    s_bg_big.dsc.data_size     = GW * GH * 2;
    s_bg_big.dsc.data          = (const uint8_t *)big;
    s_bg_big.buf = (uint8_t *)big;
    s_bg_big.w = GW; s_bg_big.h = GH;
    return &s_bg_big;
}

static void build_bg_tunnel(void)
{
    int far_w = (int)(s_map_w * T * 0.25f) + GW + 200;
    s_far = make_container(s_root, far_w, GH);
    const sprite_t *bg = tunnel_bg_full();
    for (int x = 0; x < far_w; x += GW) {
        lv_obj_t *tile = make_sprite(s_far, bg);
        lv_obj_set_pos(tile, x, 0);
        if (bg->w != GW) {                         /* solo si no se pudo agrandar */
            lv_obj_set_size(tile, GW, GH);
            lv_image_set_inner_align(tile, LV_IMAGE_ALIGN_STRETCH);
            lv_image_set_antialias(tile, false);
        }
    }

    /* MEDIO: manchas de oxido/humedad que bajan del techo y goteras */
    int mid_w = (int)(s_map_w * T * 0.5f) + GW + 200;
    s_mid = make_container(s_root, mid_w, GH);
    s_n_drip = 0;
    for (int x = 150, i = 0; x < mid_w; x += 260, i++) {
        lv_obj_t *st = make_rect(s_mid, x, 64, 10 + (i % 3) * 6, 80 + (i * 37) % 120, C_RUST, 5);
        lv_obj_set_style_bg_opa(st, 70, 0);
        if (s_n_drip < N_DRIPS && i % 2 == 0) {
            drip_t *d = &s_drip[s_n_drip++];
            d->x = (float)(x + 3); d->y0 = 64; d->y1 = (float)(GH - 70);
            d->y = d->y0 + (float)lv_rand(0, 250);
            d->v = (float)lv_rand(180, 280);
            d->obj = make_rect(s_mid, (int)d->x, (int)d->y, 4, 9, C_RING, 2);
        }
    }
}

static void build_background(void)
{
    if (s_theme == THEME_TUNNEL) build_bg_tunnel();
    else                         build_bg_sewer();
}

/* sombra fija arriba y abajo de la pantalla: da la sensacion de estar dentro del tubo */
static void build_vignette(void)
{
    if (s_vig_top) { lv_obj_delete(s_vig_top); s_vig_top = NULL; }
    if (s_vig_bot) { lv_obj_delete(s_vig_bot); s_vig_bot = NULL; }
    if (s_theme != THEME_TUNNEL || DARKNESS) return;
    s_vig_top = make_rect(s_root, 0, 0, GW, 170, C_TUNNEL_DARK, 0);
    lv_obj_set_style_bg_grad_color(s_vig_top, lv_color_hex(C_TUNNEL_DARK), 0);
    lv_obj_set_style_bg_grad_dir(s_vig_top, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_main_opa(s_vig_top, 210, 0);
    lv_obj_set_style_bg_grad_opa(s_vig_top, 0, 0);
    s_vig_bot = make_rect(s_root, 0, GH - 70, GW, 70, C_TUNNEL_DARK, 0);
    lv_obj_set_style_bg_grad_color(s_vig_bot, lv_color_hex(C_TUNNEL_DARK), 0);
    lv_obj_set_style_bg_grad_dir(s_vig_bot, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_main_opa(s_vig_bot, 0, 0);
    lv_obj_set_style_bg_grad_opa(s_vig_bot, 90, 0);
    lv_obj_move_to_index(s_vig_top, 3);
    lv_obj_move_to_index(s_vig_bot, 4);
}

static void build_tiles(void)
{
    bool tunnel = s_theme == THEME_TUNNEL;
    const sprite_t *ground = tunnel ? &spr_tex_cfloor : &spr_tex_stone;
    s_water_off = 0;
    if (tunnel) {
        /* Los huecos siguen siendo profundos y se distinguen del piso inundado. */
        for (int c = 0; c < s_map_w; ) {
            if (s_map[13][c] == '#') { c++; continue; }
            int e = c + 1;
            while (e < s_map_w && s_map[13][e] != '#') e++;
            lv_obj_t *pit = make_rect(s_world, c * T, 13 * T, (e - c) * T,
                                      GH - 13 * T, C_MURKY_DEEP, 0);
            lv_obj_set_style_bg_opa(pit, LV_OPA_70, 0);
            c = e;
        }
    } else {
        make_rect(s_world, 0, 13 * T + 12, s_map_w * T, GH - 13 * T - 12, C_WATER_DEEP, 0);
        s_water = make_tiled(s_world, &spr_tex_water, 0, 13 * T + 4,
                             s_map_w * T, spr_tex_water.h);
    }

    /* rampas: una imagen por cada tramo (uu / dd); si el tramo es mas largo, se estira */
    for (int r = 0; r < MAP_H; r++) {
        for (int c = 0; c < s_map_w; ) {
            char ch = s_map[r][c];
            if (!is_ramp(ch)) { c++; continue; }
            int e = c; while (e < s_map_w && s_map[r][e] == ch) e++;
            lv_obj_t *o = make_sprite(s_world, &spr_ramp[ch == 'u' ? 0 : 1]);
            lv_obj_set_pos(o, c * T, r * T);
            if (e - c != 2) {
                lv_image_set_pivot(o, 0, 0);
                lv_image_set_scale_x(o, (uint32_t)(256 * (e - c) / 2));
            }
            c = e;
        }
    }

    for (int r = 0; r < MAP_H; r++) {
        if (tunnel && r >= 13) break; /* el fondo muestra el concreto sumergido */
        int c = 0;
        while (c < s_map_w) {
            char ch = s_map[r][c];
            if (ch != '#' && ch != '=') { c++; continue; }
            int e = c;
            while (e < s_map_w && s_map[r][e] == ch) e++;
            if (ch == '#' && tunnel && r < 7) {
                /* techo del tubo: oscuro, no bloques (con un borde apenas iluminado abajo) */
                lv_obj_t *ce = make_rect(s_world, c * T, r * T, (e - c) * T, T, C_TUNNEL_DARK, 0);
                if (!is_solid_ch(map_at(c, r + 1))) {
                    lv_obj_set_style_border_color(ce, lv_color_hex(C_RING), 0);
                    lv_obj_set_style_border_width(ce, 2, 0);
                    lv_obj_set_style_border_opa(ce, 90, 0);
                    lv_obj_set_style_border_side(ce, LV_BORDER_SIDE_BOTTOM, 0);
                }
            }
            else if (ch == '#') make_tiled(s_world, ground, c * T, r * T, (e - c) * T, T);
            else           make_tiled(s_world, &spr_tex_grate, c * T, r * T, (e - c) * T, spr_tex_grate.h);
            c = e;
        }
        if (tunnel) { /* en el tunel no hay baba: borde de concreto iluminado */
            c = 0;
            while (c < s_map_w) {
                bool cap = s_map[r][c] == '#' && !is_solid_ch(map_at(c, r - 1));
                if (!cap) { c++; continue; }
                int e = c;
                while (e < s_map_w && s_map[r][e] == '#' && !is_solid_ch(map_at(e, r - 1))) e++;
                lv_obj_t *lip = make_rect(s_world, c * T, r * T, (e - c) * T, 4, C_RING, 1);
                lv_obj_set_style_bg_opa(lip, 200, 0);
                c = e;
            }
            continue;
        }
        /* baba verde sobre el suelo que tiene aire arriba */
        c = 0;
        while (c < s_map_w) {
            bool cap = s_map[r][c] == '#' && !is_solid_ch(map_at(c, r - 1));
            if (!cap) { c++; continue; }
            int e = c;
            while (e < s_map_w && s_map[r][e] == '#' && !is_solid_ch(map_at(e, r - 1))) e++;
            make_tiled(s_world, &spr_tex_slime, c * T, r * T - 2, (e - c) * T, spr_tex_slime.h);
            c = e;
        }
    }
}

static void load_level(int idx)
{
    const char *const *rows = LEVELS[idx].rows;
    int nrows = LEVELS[idx].nrows;
    s_level = idx;
    s_theme = LEVELS[idx].theme;
    memset(s_map, '.', sizeof(s_map));
    s_map_w = 0;
    for (int r = 0; r < MAP_H; r++) {
        int len = (r < nrows) ? (int)strlen(rows[r]) : 0;
        if (len > MAP_MAXW) len = MAP_MAXW;
        if (len > s_map_w) s_map_w = len;
        if (r < nrows) memcpy(s_map[r], rows[r], (size_t)len);
    }
    if (s_map_w < GW / T) s_map_w = GW / T;
    for (int r = 0; r < MAP_H; r++) s_map[r][s_map_w] = 0;

    if (s_world) lv_obj_delete(s_world);
    if (s_far) lv_obj_delete(s_far);
    if (s_mid) lv_obj_delete(s_mid);
    s_world = s_far = s_mid = NULL;

    build_background();
    s_world = make_container(s_root, s_map_w * T, GH);
    /* fondo lejano, colinas y mundo siempre detras del HUD y los botones */
    lv_obj_move_to_index(s_far, 0);
    lv_obj_move_to_index(s_mid, 1);
    lv_obj_move_to_index(s_world, 2);
    build_vignette();
    if (s_dark) lv_obj_move_to_index(s_dark, 3);
    build_tiles();

    s_n_en = s_n_coin = s_n_brick = s_n_rubble = 0;
    s_start_x = 2 * T; s_start_y = 10 * T;
    s_flag_x = -1000;
    s_cp_head = NULL; s_cp_taken = false;

    for (int r = 0; r < MAP_H; r++) {
        for (int c = 0; c < s_map_w; c++) {
            char ch = s_map[r][c];
            float px = (float)(c * T), py = (float)(r * T);
            switch (ch) {
            case 'P':
                s_start_x = px + 2; s_start_y = py + T - PLAYER_H - 0.01f;
                s_map[r][c] = '.';
                break;
            case 'o':
                if (s_n_coin < MAX_COINS) {
                    coin_t *k = &s_coin[s_n_coin++];
                    k->x = px + 8; k->y = py + 8; k->on = true;
                    k->obj = make_sprite(s_world, &spr_coin[0]);
                    lv_obj_set_pos(k->obj, (int)k->x, (int)k->y);
                }
                s_map[r][c] = '.';
                break;
            case 'B':
                if (s_n_brick < MAX_BRICKS) {
                    brick_t *b = &s_brick[s_n_brick++];
                    b->tx = c; b->ty = r; b->on = true;
                    b->obj = make_sprite(s_world, &spr_tex_crate);
                    lv_obj_set_pos(b->obj, c * T, r * T);
                } else {
                    s_map[r][c] = '#';
                }
                break;
            case 'R':
                if (s_n_rubble < MAX_RUBBLE) {
                    rubble_t *rb = &s_rubble[s_n_rubble++];
                    rb->tx = c; rb->ty = r; rb->hp = 2; rb->on = true; rb->falling = false; rb->fy = (float)(r * T);
                    /* forma segun los vecinos: arriba de un monton = irregular; punta de un derrumbe = en punta */
                    bool solid_up = is_solid_ch(map_at(c, r - 1)), solid_dn = is_solid_ch(map_at(c, r + 1));
                    const sprite_t *rs = !solid_up ? &spr_tex_rubble_top
                                       : (!solid_dn ? &spr_tex_rubble_bot : &spr_tex_rubble);
                    rb->obj = make_sprite(s_world, rs);
                    lv_obj_set_pos(rb->obj, c * T, r * T);
                } else {
                    s_map[r][c] = '#';
                }
                break;
            case 'r': {
                lv_obj_t *o = make_sprite(s_world, &spr_debris);
                lv_obj_set_pos(o, c * T, r * T + T - spr_debris.h + 2);
                s_map[r][c] = '.';
                break;
            }
            case '^': {
                lv_obj_t *o = make_sprite(s_world, &spr_spikes);
                lv_obj_set_pos(o, c * T, r * T + T - spr_spikes.h);
                break;
            }
            case 'w': case 'b': case 't': case 'c':
                if (s_n_en < MAX_ENEMIES) {
                    enemy_t *e = &s_en[s_n_en++];
                    memset(e, 0, sizeof(*e));
                    e->alive = true;
                    if (ch == 'w' || ch == 'b') {
                        e->kind = ch == 'b' ? 1 : ((int)lv_rand(0, 99) < WHITE_CHANCE ? 2 : 0);
                        e->type = EN_WALKER; e->hp = KIND_HP[e->kind]; e->dir = -1;
                        e->w = 24; e->h = 16;
                        e->x = px + 4; e->y = py + T - e->h - 0.01f;
                        e->obj = make_sprite(s_world, &spr_walk[e->kind][0][1]);
                    } else if (ch == 'c') {   /* trepadora: camina por la pared del fondo */
                        int rk = (int)lv_rand(0, 99);
                        e->kind = rk < WHITE_CHANCE ? 2 : (rk < WHITE_CHANCE + CRAWL_BLACK_CHANCE ? 1 : 0);
                        e->type = EN_CRAWLER; e->hp = KIND_HP[e->kind];
                        e->w = 18; e->h = 18;
                        e->x = px + 7; e->y = py + 7; e->hx = px;
                        e->ang = (float)lv_rand(0, 359);
                        e->timer_ms = (int)lv_rand(300, 1500);
                        e->obj = make_sprite(s_world, &spr_crawl[e->kind][0]);
                        lv_image_set_pivot(e->obj, spr_crawl[0][0].w / 2, spr_crawl[0][0].h / 2);
                        lv_image_set_antialias(e->obj, false);
                        lv_obj_move_to_index(e->obj, 0);   /* sobre la pared: detras del piso y los escombros */
                    } else {
                        e->type = EN_TURRET; e->hp = TURRET_HP;
                        e->w = 28; e->h = 30;
                        e->x = px + 2; e->y = py + 2;
                        e->timer_ms = TURRET_FIRE_MS;
                        e->obj = make_sprite(s_world, &spr_turret);
                    }
                    lv_obj_set_pos(e->obj, (int)e->x, (int)e->y); /* si no, arranca en 0,0 */
                }
                s_map[r][c] = '.';
                break;
            case 'C': {
                make_rect(s_world, c * T + 14, r * T - 16, 4, T + 16, 0xDDDDDD, 0);
                s_cp_head = make_rect(s_world, c * T + 6, r * T - 30, 20, 20, 0x9AA4B8, LV_RADIUS_CIRCLE);
                s_cp_tile_x = px;
                s_map[r][c] = '.';
                break;
            }
            case 'F': {
                s_flag_x = px;
                make_rect(s_world, c * T + 14, r * T - 4 * T, 5, 5 * T, 0xEEEEEE, 2);
                make_rect(s_world, c * T + 10, r * T - 4 * T - 8, 13, 13, C_BULLET, LV_RADIUS_CIRCLE);
                lv_obj_t *fl_obj = make_rect(s_world, c * T + 19, r * T - 4 * T + 2, 44, 28, 0x30D158, 3);
                make_label(fl_obj, FONT_SMALL, 0xFFFFFF, "META");
                lv_obj_center(lv_obj_get_child(fl_obj, 0));
                s_map[r][c] = '.';
                break;
            }
            default: break;
            }
        }
    }

    /* jugador y proyectiles arriba de todo dentro del mundo */
    s_player_obj = make_sprite(s_world, &spr_player[PF_IDLE][0]);
    s_arm_obj = make_sprite(s_world, &spr_arm[0]);            /* brazo de la camara (gira) */
    lv_image_set_pivot(s_arm_obj, ARM_PIVOT_X, ARM_PIVOT_Y);
    lv_image_set_antialias(s_arm_obj, false);                 /* pixeles nitidos al girar */
    for (int i = 0; i < MAX_PB; i++) {
        s_pb[i].obj = make_rect(s_world, 0, 0, 12, 5, C_BULLET, 2);
        lv_obj_set_style_border_color(s_pb[i].obj, lv_color_hex(0xFF9A1F), 0);
        lv_obj_set_style_border_width(s_pb[i].obj, 1, 0);
        s_pb[i].on = false; show(s_pb[i].obj, false);
    }
    for (int i = 0; i < MAX_EB; i++) {
        s_eb[i].obj = make_rect(s_world, 0, 0, 10, 10, C_EBULLET, LV_RADIUS_CIRCLE);
        lv_obj_set_style_border_color(s_eb[i].obj, lv_color_hex(0xFFE0E0), 0);
        lv_obj_set_style_border_width(s_eb[i].obj, 2, 0);
        s_eb[i].on = false; show(s_eb[i].obj, false);
    }
    for (int i = 0; i < MAX_PUFF; i++) {
        s_puff[i].obj = make_sprite(s_world, &spr_puff[0]);
        s_puff[i].on = false; show(s_puff[i].obj, false);
    }
    for (int i = 0; i < MAX_PICKUPS; i++) {
        s_pick[i].obj = make_sprite(s_world, &spr_poop);
        s_pick[i].on = false; show(s_pick[i].obj, false);
    }
    for (int i = 0; i < MAX_FLOATS; i++) {
        s_float[i].obj = make_label(s_world, FONT_MID, 0x7CFF7A, "+5");
        s_float[i].on = false; show(s_float[i].obj, false);
    }
    if (s_theme == THEME_TUNNEL) {
        /* Una capa fina delante de los pies marca la superficie del charco. */
        s_water = make_tiled(s_world, &spr_tex_water2, 0, 13 * T - 4, s_map_w * T, 8);
        lv_obj_set_style_image_opa(s_water, LV_OPA_30, 0);
    }
    s_cp_x = s_start_x; s_cp_y = s_start_y;
}

/* ------------------------------------------------------------- jugador */

/* ------------------------------------------------ oscuridad y luz del robot */
#define LIGHT_MIN  (-40)                  /* direcciones del haz: de -40 (abajo a la derecha)... */
#define LIGHT_MAX  220                     /* ...a 220 (abajo a la izquierda); 90 = arriba */
#define N_LIGHTS ((LIGHT_MAX - LIGHT_MIN) / LIGHT_STEP + 1)
typedef struct { lv_image_dsc_t dsc; uint8_t *buf; int w, h, ox, oy; } light_t;
#define N_LEVELS_LIGHT 4                 /* 25 %, 50 %, 75 %, 100 % */
static light_t s_light[N_LEVELS_LIGHT][N_LIGHTS];
static int     s_lights_built;           /* cuantos haces ya estan armados (se arman de a uno por cuadro) */
static bool    s_lights_ready;

static float smooth01(float e0, float e1, float x)
{
    float t = clampf((x - e0) / (e1 - e0), 0, 1);
    return t * t * (3 - 2 * t);
}

/* arma la imagen de "oscuridad con un haz de luz" para una direccion (A8: solo transparencia,
 * LVGL la pinta de negro con image_recolor). (ox,oy) = donde va la lente dentro de la imagen. */
static void light_build(light_t *L, float dir_deg, float len, float power, float half_deg, float expo)
{
    const float PI = 3.14159f;
    float a = dir_deg * PI / 180.0f, half = half_deg * PI / 180.0f;
    float minx = -LIGHT_AMBIENT, maxx = LIGHT_AMBIENT, miny = -LIGHT_AMBIENT, maxy = LIGHT_AMBIENT;
    for (int k = -4; k <= 4; k++) {
        float aa = a + half * 1.15f * k / 4.0f;
        float px = cosf(aa) * len, py = -sinf(aa) * len;
        if (px < minx) minx = px;
        if (px > maxx) maxx = px;
        if (py < miny) miny = py;
        if (py > maxy) maxy = py;
    }
    L->w = (int)(maxx - minx) + 4; L->h = (int)(maxy - miny) + 4;
    L->ox = (int)(-minx) + 2;      L->oy = (int)(-miny) + 2;
    L->buf = game_alloc((size_t)L->w * L->h);
    if (!L->buf) { L->w = L->h = 0; return; }
    for (int y = 0; y < L->h; y++) {
        for (int x = 0; x < L->w; x++) {
            float dx = (float)(x - L->ox), dy = (float)(y - L->oy);
            float d = sqrtf(dx * dx + dy * dy), light = 0;
            if (d < len && d > 0.5f) {
                float diff = fabsf(atan2f(-dy, dx) - a);
                if (diff > PI) diff = 2 * PI - diff;
                light = power * smooth01(half, half * 0.55f, diff) * (1.0f - powf(d / len, expo));   /* expo alto = se mantiene fuerte mas lejos */
            }
            float amb = smooth01((float)LIGHT_AMBIENT, LIGHT_AMBIENT * 0.3f, d) * 0.75f;
            if (amb > light) light = amb;
            L->buf[(size_t)y * L->w + x] = (uint8_t)(DARK_OPA * (1.0f - light));
        }
    }
    memset(&L->dsc, 0, sizeof(L->dsc));
    L->dsc.header.magic  = LV_IMAGE_HEADER_MAGIC;
    L->dsc.header.cf     = LV_COLOR_FORMAT_A8;
    L->dsc.header.w      = (uint32_t)L->w;
    L->dsc.header.h      = (uint32_t)L->h;
    L->dsc.header.stride = (uint32_t)L->w;
    L->dsc.data_size     = (uint32_t)(L->w * L->h);
    L->dsc.data          = L->buf;
}

/* haz del nivel lvl (0 = 25 % ... 3 = 100 %) en la direccion idx; si todavia no existe, lo arma ya */
static light_t *light_get(int lvl, int idx)
{
    light_t *L = &s_light[lvl][idx];
    if (!L->buf && !L->w) {
        float k = lvl / (float)(N_LEVELS_LIGHT - 1);           /* 0..1 entre el 25 % y el 100 % */
        light_build(L, (float)(LIGHT_MIN + idx * LIGHT_STEP),
                    LIGHT_LEN_LOW + (LIGHT_LEN - LIGHT_LEN_LOW) * k,          /* largo */
                    LIGHT_POWER_LOW + (1.0f - LIGHT_POWER_LOW) * k,           /* fuerza */
                    LIGHT_HALF_LOW + (LIGHT_HALF - LIGHT_HALF_LOW) * k,       /* ancho */
                    1.3f + 1.4f * k);                                          /* que tan lejos se mantiene fuerte */
        if (!L->buf) L->w = -1;                                /* sin memoria: no reintentar */
        s_lights_built++;
    }
    return L;
}

/* al abrir solo se arma la luz minima (25 %); el resto se va armando de a uno por cuadro
 * (light_build_next) para que el juego no se trabe al abrir ni al cambiar de nivel */
static void lights_init(void)
{
    if (s_lights_ready) return;
    for (int i = 0; i < N_LIGHTS; i++) light_get(0, i);
    s_lights_ready = true;
}
/* arma haces que falten hasta gastar budget_ms (0 = todos). Se llama en la portada, donde
 * no importa que se dibuje lento: al empezar a jugar ya estan todos listos. */
static void light_build_some(uint32_t budget_ms)
{
    uint32_t t0 = lv_tick_get();
    for (int l = 1; l < N_LEVELS_LIGHT; l++)
        for (int i = 0; i < N_LIGHTS; i++) {
            if (s_lights_built >= N_LEVELS_LIGHT * N_LIGHTS) return;
            if (s_light[l][i].buf || s_light[l][i].w) continue;
            light_get(l, i);
            if (budget_ms && lv_tick_elaps(t0) >= budget_ms) return;
        }
}

/* crea la capa de oscuridad (una vez, al abrir el juego) */
static void dark_create(void)
{
#if DARKNESS
    lights_init();
    s_dark = make_container(s_root, GW, GH);
    s_dark_img = lv_image_create(s_dark);
    lv_obj_remove_flag(s_dark_img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_image_recolor(s_dark_img, lv_color_hex(0x000000), 0);
    lv_obj_set_style_image_recolor_opa(s_dark_img, LV_OPA_COVER, 0);
    for (int i = 0; i < 4; i++) {
        s_dark_r[i] = make_rect(s_dark, 0, 0, 1, 1, 0x000000, 0);
        lv_obj_set_style_bg_opa(s_dark_r[i], DARK_OPA, 0);
    }
    s_dark_idx = -1;
    show(s_dark, false);
#endif
}

static void dark_rect(int i, int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0) { show(s_dark_r[i], false); return; }
    show(s_dark_r[i], true);
    lv_obj_set_pos(s_dark_r[i], x, y);
    lv_obj_set_size(s_dark_r[i], w, h);
}

static void arm_base(float *bx, float *by);

/* ubica el haz en la lente de la camara, apuntando como el brazo */
static void dark_update(void)
{
    if (!s_dark) return;
    const float PI = 3.14159f;
    float bx, by;
    arm_base(&bx, &by);
    float rad = P.aim * PI / 180.0f;
    float lx = bx + cosf(rad) * (float)P.facing * ARM_LEN - s_cam;   /* en pantalla */
    float ly = by - sinf(rad) * ARM_LEN;
    float dir = P.facing > 0 ? P.aim : 180.0f - P.aim;
    int idx = (int)((dir - LIGHT_MIN + LIGHT_STEP / 2.0f) / LIGHT_STEP);
    if (idx < 0) idx = 0;
    if (idx >= N_LIGHTS) idx = N_LIGHTS - 1;
    int set = s_light_eff - 1;                          /* nivel de luz en uso: 0 = 25 % ... 3 = 100 % */
    light_t *L = light_get(set, idx);
    if (L->w <= 0) L = light_get(0, idx);
    if (idx + set * 1000 != s_dark_idx) { lv_image_set_src(s_dark_img, &L->dsc); s_dark_idx = idx + set * 1000; }
    int ix = (int)lx - L->ox, iy = (int)ly - L->oy;
    lv_obj_set_pos(s_dark_img, ix, iy);
    dark_rect(0, 0, 0, GW, iy);                              /* arriba */
    dark_rect(1, 0, iy + L->h, GW, GH - (iy + L->h));        /* abajo */
    dark_rect(2, 0, iy, ix, L->h);                           /* izquierda */
    dark_rect(3, ix + L->w, iy, GW - (ix + L->w), L->h);     /* derecha */
}

/* luz en 4 niveles (25/50/75/100 %): el boton LUZ sube un nivel por toque (100 -> vuelve a 25).
 * No se gasta: queda en el nivel elegido (tambien se puede fijar desde afuera con
 * game_platform_set_light_level, ej. el brillo del LED del robot). */
static void update_boost(int dt_ms, uint8_t pressed)
{
    (void)dt_ms;
    if (pressed & GP_IN_LIGHT) s_light_level = s_light_level % N_LEVELS_LIGHT + 1;
    s_light_eff = s_light_level;
}

/* robot y brazo se muestran/ocultan juntos */
static void player_show(bool on) { show(s_player_obj, on); show(s_arm_obj, on); }

/* base del brazo en el mundo (donde gira) */
static void arm_base(float *bx, float *by)
{
    float sx = P.x - (P.facing > 0 ? PLAYER_SPR_DX_R : PLAYER_SPR_DX_L);
    *bx = sx + (P.facing > 0 ? ARM_BASE_XR : ARM_BASE_XL);
    *by = P.y - PLAYER_SPR_DY + ARM_BASE_Y;
}

/* coloca y gira la imagen del brazo segun P.aim */
static void arm_update(void)
{
    float bx, by;
    arm_base(&bx, &by);
    const sprite_t *a = &spr_arm[P.facing > 0 ? 0 : 1];
    int px = P.facing > 0 ? ARM_PIVOT_X : a->w - ARM_PIVOT_X;
    lv_image_set_src(s_arm_obj, &a->dsc);
    lv_image_set_pivot(s_arm_obj, px, ARM_PIVOT_Y);
    lv_obj_set_pos(s_arm_obj, (int)(bx - px), (int)(by - ARM_PIVOT_Y));
    /* LVGL gira en sentido horario (decimas de grado): mirando a la derecha, subir = negativo */
    lv_image_set_rotation(s_arm_obj, (int32_t)(P.facing > 0 ? -P.aim * 10 : P.aim * 10));
}

static void player_spawn(float x, float y)
{
    memset(&P, 0, sizeof(P));
    P.x = x; P.y = y; P.w = PLAYER_W; P.h = PLAYER_H;
    P.facing = 1; P.alive = true;
    P.health = 100;
    s_light_eff = s_light_level;   /* la luz sigue en el nivel elegido */
    P.invuln_ms = 1500;
    player_show(true);
    arm_update();
    s_cam = clampf(P.x - GW * 0.4f, 0, (float)(s_map_w * T - GW));
}

static void player_die(void)
{
    if (!P.alive) return;
    P.alive = false;
    puff_at(P.x + P.w / 2, P.y + P.h / 2);
    player_show(false);
    s_lives--;
    msg(s_lives > 0 ? "OUCH!" : NULL, NULL);
    set_state(GS_DYING);
}

static void player_hurt(int dmg)
{
    if (!P.alive || P.invuln_ms > 0) return;
    P.health -= dmg;
    if (P.health <= 0) { P.health = 0; player_die(); return; }
    P.invuln_ms = 1200;
    P.knock_ms  = 220;
    P.vy = -380;
    P.vx = -P.facing * 200.0f;
}

/* dispara desde la lente, en la direccion del brazo (P.aim grados) */
static void fire_bullet(void)
{
    for (int i = 0; i < MAX_PB; i++) {
        bullet_t *b = &s_pb[i];
        if (b->on) continue;
        b->on = true;
        float rad = P.aim * 3.14159f / 180.0f;
        float dx = cosf(rad) * (float)P.facing, dy = -sinf(rad);
        if (fabsf(P.aim) < 25)      { b->w = 12; b->h = 5; }   /* casi horizontal */
        else if (fabsf(P.aim) > 65) { b->w = 5;  b->h = 12; }  /* casi vertical */
        else                 { b->w = 8;  b->h = 8; }   /* diagonal */
        float bx, by;
        arm_base(&bx, &by);
        float lx = bx + dx * ARM_LEN, ly = by + dy * ARM_LEN;  /* punta de la camara */
        b->x = lx - b->w / 2.0f; b->y = ly - b->h / 2.0f;
        b->vx = dx * BULLET_SPEED; b->vy = dy * BULLET_SPEED;
        lv_obj_set_size(b->obj, b->w, b->h);
        show(b->obj, true);
        return;
    }
}

__attribute__((unused))   /* solo se usa con CAN_JUMP 1 (cabezazos) */
static void break_brick(int tx, int ty)
{
    for (int i = 0; i < s_n_brick; i++) {
        brick_t *b = &s_brick[i];
        if (!b->on || b->tx != tx || b->ty != ty) continue;
        b->on = false;
        show(b->obj, false);
        s_map[ty][tx] = '.';
        s_score += PTS_BRICK;
        puff_at(tx * T + T / 2.0f, ty * T + T / 2.0f);
        return;
    }
}

#define PTS_RUBBLE 20
/* un disparo pega en escombros: 2 tiros y se deshacen */
static void rubble_settle(int tx);
static void maybe_drop_poop(int tx, int ty);
static void hit_rubble(int tx, int ty)
{
    for (int i = 0; i < s_n_rubble; i++) {
        rubble_t *rb = &s_rubble[i];
        if (!rb->on || rb->tx != tx || rb->ty != ty) continue;
        if (--rb->hp > 0) {
            lv_obj_set_style_image_recolor(rb->obj, lv_color_hex(0x000000), 0);
            lv_obj_set_style_image_recolor_opa(rb->obj, 90, 0); /* se oscurece: esta por romperse */
            return;
        }
        rb->on = false;
        show(rb->obj, false);
        s_map[ty][tx] = '.';
        s_score += PTS_RUBBLE;
        puff_at(tx * T + T / 2.0f, ty * T + T / 2.0f);
        maybe_drop_poop(tx, ty);
        /* solo se rompe este; los que quedaron sin apoyo caen a rellenar el hueco */
        rubble_settle(tx);
        return;
    }
}

/* a veces, al romper escombros, sale una caca de premio que cae al piso */
static void maybe_drop_poop(int tx, int ty)
{
    if ((int)lv_rand(0, 99) >= POOP_CHANCE) return;
    for (int i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *p = &s_pick[i];
        if (p->on) continue;
        p->on = true; p->on_ground = false; p->age = 0;
        p->x = tx * T + (T - spr_poop.w) / 2.0f;
        p->y = ty * T + (T - spr_poop.h) / 2.0f;
        p->vx = (p->x + spr_poop.w / 2.0f > P.x + P.w / 2) ? 110.0f : -110.0f;  /* salta lejos del robot */
        p->vy = -260;                          /* sale con un saltito, como un premio */
        lv_obj_set_pos(p->obj, (int)p->x, (int)p->y);
        lv_obj_move_foreground(p->obj);
        show(p->obj, true);
        return;
    }
}

static void float_text(float x, float y, const char *txt)
{
    for (int i = 0; i < MAX_FLOATS; i++) {
        floattxt_t *t = &s_float[i];
        if (t->on) continue;
        t->on = true; t->age = 0; t->x = x; t->y = y;
        lv_label_set_text(t->obj, txt);
        lv_obj_set_pos(t->obj, (int)x, (int)y);
        lv_obj_move_foreground(t->obj);
        show(t->obj, true);
        return;
    }
}

#define RUBBLE_FALL_DMG  10     /* vida que saca un escombro si cae encima del robot */
#define RUBBLE_FALL_SPEED 420.0f /* velocidad a la que se ve caer un escombro (px/s) */

static rubble_t *rubble_at(int tx, int ty)
{
    for (int i = 0; i < s_n_rubble; i++)
        if (s_rubble[i].on && s_rubble[i].tx == tx && s_rubble[i].ty == ty) return &s_rubble[i];
    return NULL;
}

/* colgado del techo: subiendo por escombros se llega a un bloque solido (el techo) */
static bool rubble_hanging(int tx, int ty)
{
    int y = ty;
    while (y >= 0 && map_at(tx, y) == 'R') y--;
    return y >= 0 && is_solid_ch(map_at(tx, y));
}

/* forma de cada escombro segun sus vecinos: arriba de un monton = irregular, punta colgando = en punta */
static void rubble_look(int tx)
{
    for (int i = 0; i < s_n_rubble; i++) {
        rubble_t *rb = &s_rubble[i];
        if (!rb->on || rb->tx != tx) continue;
        bool up = is_solid_ch(map_at(tx, rb->ty - 1)), dn = is_solid_ch(map_at(tx, rb->ty + 1));
        const sprite_t *rs = !up ? &spr_tex_rubble_top : (!dn ? &spr_tex_rubble_bot : &spr_tex_rubble);
        lv_image_set_src(rb->obj, &rs->dsc);
    }
}

/* gravedad de los escombros de una columna: los que quedaron sin apoyo (ni abajo, ni colgados
 * del techo) caen hasta apoyarse. Se revisa de abajo hacia arriba para que se apilen. */
static void rubble_settle(int tx)
{
    for (int y = MAP_H - 2; y >= 0; y--) {
        if (map_at(tx, y) != 'R' || rubble_hanging(tx, y)) continue;
        int ny = y;
        while (ny + 1 < MAP_H && map_at(tx, ny + 1) == '.') ny++;
        if (ny == y) continue;
        rubble_t *rb = rubble_at(tx, y);
        if (!rb) continue;
        s_map[y][tx] = '.';
        if (P.alive && overlap(P.x, P.y, P.w, P.h, (float)(tx * T), (float)(y * T), T, (float)((ny - y + 1) * T))) {
            /* cae encima del robot: se deshace y lo golpea */
            rb->on = false; show(rb->obj, false);
            puff_at(tx * T + T / 2.0f, P.y);
            player_hurt(RUBBLE_FALL_DMG);
            continue;
        }
        s_map[ny][tx] = 'R';
        rb->ty = ny;
        rb->falling = true;           /* se dibuja cayendo hasta su nuevo lugar */
    }
    rubble_look(tx);
}

static void update_rubble_fall(float dt)
{
    for (int i = 0; i < s_n_rubble; i++) {
        rubble_t *rb = &s_rubble[i];
        if (!rb->on || !rb->falling) continue;
        rb->fy += RUBBLE_FALL_SPEED * dt;
        if (rb->fy >= rb->ty * T) { rb->fy = (float)(rb->ty * T); rb->falling = false; }
        lv_obj_set_y(rb->obj, (int32_t)rb->fy);
    }
}

static void update_player(float dt, int dt_ms, uint8_t in, uint8_t pressed)
{
#if !CAN_JUMP
    in &= (uint8_t)~GP_IN_JUMP;        /* el robot no salta */
    pressed &= (uint8_t)~GP_IN_JUMP;
#endif
    /* horizontal */
    float want = 0;
    if (in & GP_IN_LEFT)  want -= 1;
    if (in & GP_IN_RIGHT) want += 1;
    if (P.knock_ms > 0) { P.knock_ms -= dt_ms; want = 0; }
#if ROBOT_GIRA
    else if (want != 0) P.facing = want > 0 ? 1 : -1;
#endif
    /* con ROBOT_GIRA 0 el robot siempre mira adelante: la flecha de atras lo hace retroceder */

    float accel = P.on_ground ? RUN_ACCEL : AIR_ACCEL;
    /* CORRER solo sube el tope en el suelo; en el aire se conserva el impulso */
    float vmax = (in & GP_IN_RUN) ? RUN_SPEED : WALK_SPEED;
    /* palanca del motor (consola): direccion y velocidad segun cuanto se empuja, como el robot real */
    float mv = (s_touch_move != 0) ? s_touch_move : s_ext_move;   /* pantalla primero, si no la consola */
    if (P.knock_ms <= 0 && (mv > 0.02f || mv < -0.02f)) {
        want = mv > 0 ? 1.0f : -1.0f;
        vmax *= fabsf(mv);
    }
    if (want != 0) {
        P.vx += want * accel * dt;
        if (P.on_ground || fabsf(P.vx) <= WALK_SPEED) {
            if (P.vx > vmax)  P.vx = P.on_ground ? fmaxf(vmax, P.vx - RUN_FRICTION * dt) : vmax;
            if (P.vx < -vmax) P.vx = P.on_ground ? fminf(-vmax, P.vx + RUN_FRICTION * dt) : -vmax;
        } else {
            P.vx = clampf(P.vx, -RUN_SPEED, RUN_SPEED);
        }
    } else if (P.on_ground && P.knock_ms <= 0) {
        float f = RUN_FRICTION * dt;
        if (P.vx > f) P.vx -= f; else if (P.vx < -f) P.vx += f; else P.vx = 0;
    }

    /* salto (con coyote time y buffer) */
    if (pressed & GP_IN_JUMP) P.jbuf_ms = JUMP_BUFFER_MS;
    else if (P.jbuf_ms > 0) P.jbuf_ms -= dt_ms;
    if (P.on_ground) P.coyote_ms = COYOTE_MS; else if (P.coyote_ms > 0) P.coyote_ms -= dt_ms;
    if (P.jbuf_ms > 0 && P.coyote_ms > 0) {
        /* como en Mario: cuanto mas rapido vas, mas alto saltas */
        float speed_k = clampf((fabsf(P.vx) - WALK_SPEED) / (RUN_SPEED - WALK_SPEED), 0, 1);
        P.vy = -(JUMP_SPEED + JUMP_RUN_BONUS * speed_k);
        P.jbuf_ms = 0; P.coyote_ms = 0;
        P.on_ground = false;
    }
    if (!(in & GP_IN_JUMP) && P.vy < -JUMP_CUT) P.vy = -JUMP_CUT;

#if !CAN_JUMP
    move_ground(&P.x, &P.y, P.w, P.h, &P.vx, &P.vy, dt, &P.on_ground);   /* rodando: sigue el piso y las rampas */
#else
    P.vy += GRAVITY * dt;
    if (P.vy > MAX_FALL) P.vy = MAX_FALL;

    int hit = move_box(&P.x, &P.y, P.w, P.h, &P.vx, &P.vy, dt);
    P.on_ground = (hit & 2) != 0;
    if (!P.on_ground && P.vy >= 0 && box_solid(P.x, P.y + 1.0f, P.w, P.h)) P.on_ground = true;
    if (hit & 4) { /* cabezazo: romper ladrillos */
        int hty = fl(P.y) - 1;
        int tx0 = fl(P.x + 2), tx1 = fl(P.x + P.w - 2);
        for (int tx = tx0; tx <= tx1; tx++) if (map_at(tx, hty) == 'B') break_brick(tx, hty);
    }
#endif

    /* disparo */
    if (P.fire_ms > 0) P.fire_ms -= dt_ms;
    /* brazo de la camara: sube/baja de a poco y se queda donde lo dejas */
    if (in & GP_IN_UP)   P.aim += AIM_SPEED * dt;
    if (in & GP_IN_DOWN) P.aim -= AIM_SPEED * dt;
    {   /* palanca de la camara (consola): la rapidez sigue a cuanto se empuja, al cuadrado */
        float r = s_ext_aimrate;
        if (r > 0.02f || r < -0.02f) P.aim += AIM_SPEED * r * fabsf(r) * dt;
        P.aim += AIM_SPEED * s_touch_aim * dt;   /* joystick de camara en pantalla */
    }
    P.aim = clampf(P.aim, AIM_MIN, AIM_MAX);
    if ((in & GP_IN_FIRE) && P.fire_ms <= 0) { fire_bullet(); P.fire_ms = FIRE_EVERY_MS; }

    /* invulnerable: parpadeo */
    if (P.invuln_ms > 0) {
        P.invuln_ms -= dt_ms;
        player_show(P.invuln_ms <= 0 || (P.invuln_ms / 90) % 2 == 0);
    }

    /* pinchos (mitad de abajo del bloque) */
    int tx0 = fl(P.x), tx1 = fl(P.x + P.w - 0.01f), ty0 = fl(P.y), ty1 = fl(P.y + P.h - 0.01f);
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++)
            if (map_at(tx, ty) == '^' && overlap(P.x, P.y, P.w, P.h, tx * T + 3, ty * T + 18, T - 6, 14)) {
                player_hurt(15);
                if (P.alive && P.invuln_ms > 1000) P.vy = -520;
            }

    /* caida al agua toxica (filas 13-14 sin suelo) */
    if (P.y + P.h > 13 * T + 14) { P.health = 0; player_die(); return; }

    /* monedas */
    for (int i = 0; i < s_n_coin; i++) {
        coin_t *k = &s_coin[i];
        if (!k->on || !overlap(P.x, P.y, P.w, P.h, k->x, k->y, 16, 16)) continue;
        k->on = false; show(k->obj, false);
        s_score += PTS_COIN;
    }

    /* punto de control */
    if (s_cp_head && !s_cp_taken && P.x > s_cp_tile_x) {
        s_cp_taken = true;
        s_cp_x = s_cp_tile_x + 6; s_cp_y = P.y;
        lv_obj_set_style_bg_color(s_cp_head, lv_color_hex(0x30D158), 0);
    }

    /* meta */
    if (P.x + P.w > s_flag_x + 10 && P.x < s_flag_x + T) {
        s_score += PTS_GOAL;
        if (s_level + 1 < N_LEVELS) msg("NIVEL COMPLETADO!", "Toca la pantalla (o DISP) para el siguiente nivel");
        else                        msg("GANASTE!", "Acabaste con la plaga. Toca para jugar otra vez");
        s_banner_ms = 0;
        set_state(GS_CLEAR);
    }

    /* sprite segun estado */
    int f;
    if (!P.on_ground) f = PF_JUMP;
    else if (fabsf(P.vx) > 20) {
        P.anim_ms += dt_ms;
        int step = fabsf(P.vx) > WALK_SPEED + 20 ? 70 : 110; /* piernas mas rapidas corriendo */
        f = ((P.anim_ms / step) % 2) ? PF_RUN2 : PF_RUN1;
    } else f = PF_IDLE;
    lv_image_set_src(s_player_obj, &spr_player[f][P.facing > 0 ? 0 : 1].dsc);
    lv_obj_set_pos(s_player_obj, (int)(P.x - (P.facing > 0 ? PLAYER_SPR_DX_R : PLAYER_SPR_DX_L)),
                   (int)(P.y - PLAYER_SPR_DY));
    arm_update();
}

/* ------------------------------------------------------------- enemigos y balas */

static bool on_camera(float x, float w, float margin)
{
    return x + w > s_cam - margin && x < s_cam + GW + margin;
}

static void enemy_fire(enemy_t *e)
{
    float cx = e->x + e->w / 2, cy = e->y + 8;
    float dx = (P.x + P.w / 2) - cx, dy = (P.y + P.h / 2) - cy;
    float d = sqrtf(dx * dx + dy * dy);
    if (d < 1) return;
    for (int i = 0; i < MAX_EB; i++) {
        bullet_t *b = &s_eb[i];
        if (b->on) continue;
        b->on = true; b->w = 10; b->h = 10;
        b->x = cx - 5; b->y = cy - 5;
        b->vx = dx / d * ENEMY_BULLET_SPD; b->vy = dy / d * ENEMY_BULLET_SPD;
        show(b->obj, true);
        return;
    }
}

static void enemy_kill(enemy_t *e, int pts)
{
    if (e->kind == 2) { P.health += WHITE_HEAL; if (P.health > 100) P.health = 100; }  /* la blanca cura */
    e->alive = false;
    show(e->obj, false);
    s_score += pts;
    if (++s_coins % KILLS_FOR_LIFE == 0) s_lives++;   /* las cucarachas son las "monedas" */
    puff_at(e->x + e->w / 2, e->y + e->h / 2);
}

#define PTS_CRAWLER      150
#define CRAWL_SPEED      45.0f   /* trepadora paseando por la pared */
#define CRAWL_DIVE_SPEED  95.0f  /* trepadora lanzandose al robot (mas bajo = mas facil esquivar/disparar) */

/* trepadora: pasea por la pared del fondo en cualquier direccion (girando la imagen
 * hacia donde va) y, si el robot pasa cerca por abajo, se lanza hacia el */
static void update_crawler(enemy_t *e, float dt, int dt_ms)
{
    const float PI = 3.14159f;
    float cx = e->x + e->w / 2, cy = e->y + e->h / 2;
    float pcx = P.x + P.w / 2, pcy = P.y + P.h / 2;
    float spd = CRAWL_SPEED * KIND_SPEED[e->kind];
    float top = 70, low = 13 * T - 90;            /* zona por donde pasea */
    if (e->dive_ms > 0) {
        e->dive_ms -= dt_ms;
        e->ang = atan2f(pcy - cy, pcx - cx) * 180.0f / PI;
        spd = CRAWL_DIVE_SPEED * KIND_SPEED[e->kind];
        low = 13 * T - e->h / 2 - 2;               /* lanzandose puede llegar al piso */
    } else {
        e->timer_ms -= dt_ms;
        if (e->timer_ms <= 0) { e->ang += (float)lv_rand(0, 160) - 80.0f; e->timer_ms = (int)lv_rand(700, 2000); }
        if (s_state == GS_PLAY && P.alive && fabsf(pcx - cx) < 150 && pcy > cy && lv_rand(0, 1000) < 12)
            e->dive_ms = 1500;
    }
    float rad = e->ang * PI / 180.0f;
    cx += cosf(rad) * spd * dt;
    cy += sinf(rad) * spd * dt;
    /* si se sale de su zona, vuelve hacia el centro de la zona */
    if (cy < top || cy > low || cx < e->hx - 200 || cx > e->hx + 200) {
        cy = clampf(cy, top, low);
        cx = clampf(cx, e->hx - 200, e->hx + 200);
        if (e->dive_ms <= 0)
            e->ang = atan2f((top + 13 * T - 90) / 2 - cy, e->hx - cx) * 180.0f / PI + (float)lv_rand(0, 60) - 30.0f;
    }
    e->x = cx - e->w / 2; e->y = cy - e->h / 2;
    e->frame = (int)((lv_tick_get() / 110) % 2);
    lv_image_set_src(e->obj, &spr_crawl[e->kind][e->frame].dsc);
    lv_image_set_rotation(e->obj, (int32_t)(e->ang * 10));
    lv_obj_set_pos(e->obj, (int)(cx - spr_crawl[0][0].w / 2), (int)(cy - spr_crawl[0][0].h / 2));
}

static void update_enemies(float dt, int dt_ms)
{
    for (int i = 0; i < s_n_en; i++) {
        enemy_t *e = &s_en[i];
        if (!e->alive) continue;
        if (!on_camera(e->x, e->w, 120)) continue; /* fuera de pantalla: quieto */

        if (e->flash_ms > 0 && (e->flash_ms -= dt_ms) <= 0)
            lv_obj_set_style_image_recolor_opa(e->obj, LV_OPA_TRANSP, 0);

        if (e->type == EN_CRAWLER) {
            update_crawler(e, dt, dt_ms);
        } else if (e->type == EN_WALKER) {
            e->vx = e->dir * WALKER_SPEED * KIND_SPEED[e->kind];
            int hit = move_ground(&e->x, &e->y, e->w, e->h, &e->vx, &e->vy, dt, &e->on_ground);
            if (hit & 1) e->dir = -e->dir;
            else if (e->on_ground) { /* no tirarse de un borde (si sube/baja rampas) */
                float fx = e->dir > 0 ? e->x + e->w + 2 : e->x - 2;
                if (ground_at(fx, e->y) > e->y + e->h + STEP_UP) e->dir = -e->dir;
            }
            if (e->y + e->h > 13 * T + 14) { /* cayo al agua toxica */
                e->alive = false; show(e->obj, false);
                puff_at(e->x + e->w / 2, 13 * T + 8);
                continue;
            }
            e->timer_ms += dt_ms;
            int fr = (e->timer_ms / 120) % 2; /* patitas rapidas */
            lv_image_set_src(e->obj, &spr_walk[e->kind][fr][e->dir > 0 ? 0 : 1].dsc);
            lv_obj_set_pos(e->obj, (int)(e->x - 2), (int)(e->y - 2));
        } else {
            lv_obj_set_pos(e->obj, (int)(e->x - 2), (int)(e->y - 2));
            float dx = fabsf((P.x + P.w / 2) - (e->x + e->w / 2));
            bool aiming = s_state == GS_PLAY && P.alive && dx < 460 && on_camera(e->x, e->w, -10);
            if (aiming) {
                e->timer_ms -= dt_ms;
                if (e->timer_ms <= 0) { e->timer_ms = TURRET_FIRE_MS; enemy_fire(e); }
            }
            if (e->flash_ms <= 0) {
                bool charging = aiming && e->timer_ms <= 420;
                lv_obj_set_style_image_recolor(e->obj, lv_color_hex(0xFFB436), 0);
                lv_obj_set_style_image_recolor_opa(e->obj, charging ? LV_OPA_70 : LV_OPA_TRANSP, 0);
            }
        }

        /* contacto con el jugador */
        if (s_state == GS_PLAY && P.alive && overlap(P.x, P.y, P.w, P.h, e->x, e->y, e->w, e->h)) {
            bool stomp = e->type == EN_WALKER && P.vy > 0 && (P.y + P.h) - e->y < 14;
            if (stomp) {
                enemy_kill(e, PTS_WALKER);
                P.vy = -STOMP_BOUNCE;
            } else {
                player_hurt(e->type == EN_TURRET ? TURRET_DMG : KIND_DMG[e->kind]);
                if (e->type == EN_CRAWLER) { e->dive_ms = 0; e->ang = -90; e->timer_ms = 900; } /* se escapa hacia arriba */
            }
        }
    }
}

static void update_bullets(float dt)
{
    for (int i = 0; i < MAX_PB; i++) {
        bullet_t *b = &s_pb[i];
        if (!b->on) continue;
        b->x += b->vx * dt; b->y += b->vy * dt;
        int btx = fl(b->x + b->w / 2.0f), bty = fl(b->y + b->h / 2.0f);
        bool dead = !on_camera(b->x, (float)b->w, 20) || b->y < -20 || solid_at(btx, bty);
        if (dead && map_at(btx, bty) == 'R') hit_rubble(btx, bty);
        if (!dead) {
            for (int k = 0; k < s_n_en; k++) {
                enemy_t *e = &s_en[k];
                if (!e->alive || !overlap(b->x, b->y, (float)b->w, (float)b->h, e->x, e->y, e->w, e->h)) continue;
                dead = true;
                if (--e->hp <= 0) enemy_kill(e, e->type == EN_TURRET ? PTS_TURRET : KIND_PTS[e->kind] + (e->type == EN_CRAWLER ? 50 : 0));
                else {
                    e->flash_ms = 120;
                    lv_obj_set_style_image_recolor(e->obj, lv_color_hex(0xFF3030), 0);   /* destello rojo: le diste */
                    lv_obj_set_style_image_recolor_opa(e->obj, 200, 0);
                }
                break;
            }
        }
        if (dead) { b->on = false; show(b->obj, false); continue; }
        lv_obj_set_pos(b->obj, (int)b->x, (int)b->y);
    }

    for (int i = 0; i < MAX_EB; i++) {
        bullet_t *b = &s_eb[i];
        if (!b->on) continue;
        b->x += b->vx * dt; b->y += b->vy * dt;
        bool dead = !on_camera(b->x, (float)b->w, 40) || b->y < -40 || b->y > GH + 20 ||
                    solid_at(fl(b->x + 5), fl(b->y + 5));
        if (!dead && s_state == GS_PLAY && P.alive && overlap(b->x, b->y, 10, 10, P.x + 2, P.y + 2, P.w - 4, P.h - 4)) {
            dead = true;
            player_hurt(ACID_DMG);
        }
        if (dead) { b->on = false; show(b->obj, false); continue; }
        lv_obj_set_pos(b->obj, (int)b->x, (int)b->y);
    }
}

static void update_pickups(float dt, int dt_ms)
{
    for (int i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *p = &s_pick[i];
        if (!p->on) continue;
        p->age += dt_ms;
        if (p->age > POOP_LIFE_MS) { p->on = false; show(p->obj, false); continue; }
        move_ground(&p->x, &p->y, (float)spr_poop.w, (float)spr_poop.h, &p->vx, &p->vy, dt, &p->on_ground);
        if (p->on_ground) p->vx *= 0.85f;      /* en el piso frena */
        lv_obj_set_pos(p->obj, (int)p->x, (int)p->y);
        if (p->age > POOP_LIFE_MS - 2500) show(p->obj, (p->age / 120) % 2 == 0);   /* parpadea antes de irse */
        if (s_state == GS_PLAY && P.alive && p->age > 600 &&   /* recien salida no se agarra: primero se ve */
            overlap(P.x, P.y, P.w, P.h, p->x, p->y, (float)spr_poop.w, (float)spr_poop.h)) {
            p->on = false; show(p->obj, false);
            P.health += POOP_HEAL; if (P.health > 100) P.health = 100;
            float_text(p->x - 4, p->y - 22, "+5");
        }
    }
    for (int i = 0; i < MAX_FLOATS; i++) {
        floattxt_t *t = &s_float[i];
        if (!t->on) continue;
        t->age += dt_ms;
        if (t->age > 900) { t->on = false; show(t->obj, false); continue; }
        lv_obj_set_pos(t->obj, (int)t->x, (int)(t->y - t->age * 0.04f));   /* sube */
        lv_obj_set_style_text_opa(t->obj, (lv_opa_t)(255 - t->age * 255 / 900), 0);  /* y se desvanece */
    }
}

static void update_misc(int dt_ms)
{
    update_pickups(dt_ms / 1000.0f, dt_ms);
    update_rubble_fall(dt_ms / 1000.0f);
    /* el agua corre y los caños gotean */
    float dt = dt_ms / 1000.0f;
    s_water_off += 24.0f * dt;
    int water_w = s_theme == THEME_TUNNEL ? spr_tex_water2.w : spr_tex_water.w;
    if (s_water_off >= water_w) s_water_off -= water_w;
    if (s_water) lv_image_set_offset_x(s_water, (int32_t)s_water_off);
    for (int i = 0; i < s_n_drip; i++) {
        drip_t *d = &s_drip[i];
        d->y += d->v * dt;
        if (d->y > d->y1) d->y = d->y0;
        lv_obj_set_y(d->obj, (int32_t)d->y);
    }

    s_anim_ms += dt_ms;
    if (s_anim_ms >= 160) {
        s_anim_ms = 0;
        s_anim_frame ^= 1;
        for (int i = 0; i < s_n_coin; i++)
            if (s_coin[i].on) lv_image_set_src(s_coin[i].obj, &spr_coin[s_anim_frame].dsc);
    }
    for (int i = 0; i < MAX_PUFF; i++) {
        puff_t *p = &s_puff[i];
        if (!p->on) continue;
        p->age += dt_ms;
        if (p->age > 320) { p->on = false; show(p->obj, false); continue; }
        int f = p->age > 140;
        if (f != p->frame) { p->frame = f; lv_image_set_src(p->obj, &spr_puff[f].dsc); }
    }
}

static void update_camera(float dt)
{
    float target = P.x + P.w / 2 - GW * 0.4f;
    float maxc = (float)(s_map_w * T - GW);
    target = clampf(target, 0, maxc < 0 ? 0 : maxc);
    float k = dt * 8.0f; if (k > 1) k = 1;
    s_cam += (target - s_cam) * k;
    lv_obj_set_x(s_world, -(int32_t)s_cam);
    lv_obj_set_x(s_far,   -(int32_t)(s_cam * 0.25f));
    lv_obj_set_x(s_mid,   -(int32_t)(s_cam * 0.5f));
}

/* ------------------------------------------------------------- HUD */

static void hud_update(void)
{
    if (s_score != s_shown_score) { lv_label_set_text_fmt(s_lbl_score, "PUNTOS %d", s_score); s_shown_score = s_score; }
    if (s_coins != s_shown_coins) { lv_label_set_text_fmt(s_lbl_coins, "CUCARACHAS %d", s_coins); s_shown_coins = s_coins; }
    if (s_lives != s_shown_lives) { lv_label_set_text_fmt(s_lbl_lives, "VIDAS %d", s_lives < 0 ? 0 : s_lives); s_shown_lives = s_lives; }
    if (P.health != s_shown_hearts) {   /* barra de vida: verde, amarilla, roja */
        int w = (HP_BAR_W - 4) * (P.health < 0 ? 0 : P.health) / 100;
        lv_obj_set_width(s_hp_fill, w < 1 ? 1 : w);
        show(s_hp_fill, P.health > 0);
        lv_obj_set_style_bg_color(s_hp_fill, lv_color_hex(P.health > 60 ? 0x3EE06A : (P.health > 30 ? 0xFFD23A : 0xFF3B3B)), 0);
        s_shown_hearts = P.health;
    }
    if (s_light_eff != s_shown_boost) {                /* cartel del nivel de luz */
        lv_label_set_text_fmt(s_lbl_light, "LUZ %d%%", s_light_eff * 25);
        s_shown_boost = s_light_eff;
    }
}

static void hud_show(bool on)
{
    show(s_hud_bg, on);
    show(s_lbl_score, on); show(s_lbl_coins, on); show(s_lbl_lives, on);
    show(s_hp_bg, on); show(s_hp_fill, on); show(s_lbl_light, on);
    show(s_btn_pause, on);
    show(s_ctrl_box, on);
}

/* ------------------------------------------------------------- flujo */

/* arranca (o reinicia) un nivel conservando puntos y vidas */
static void start_level(int idx)
{
    load_level(idx);
    player_spawn(s_start_x, s_start_y);
    show(s_title_box, false);
    hud_show(true);
    s_shown_hearts = -1;
    msg(LEVELS[idx].name, NULL);   /* cartel con el nombre del nivel */
    s_banner_ms = 1800;
    show(s_dark, true);
    hud_update();
    update_camera(1.0f);
    set_state(GS_PLAY);
}

/* partida nueva desde el nivel idx */
static void new_game(int idx)
{
    light_build_some(0);    /* que no se arme nada mientras se juega (eso trababa el comienzo) */
    s_score = 0; s_coins = 0; s_lives = START_LIVES;
    s_shown_score = s_shown_coins = s_shown_lives = s_shown_hearts = -1;
    start_level(idx);
}

/* despues de "NIVEL COMPLETADO" / "FIN DEL JUEGO": tocar para seguir */
static void continue_after_end(void)
{
    if (s_state == GS_OVER)              new_game(s_level);          /* reintenta el mismo nivel */
    else if (s_level + 1 < N_LEVELS)     start_level(s_level + 1);   /* siguiente nivel */
    else                                 new_game(0);                /* gano todo: de nuevo */
}

/* un paso de la logica del juego (dt_ms chico: como mucho STEP_MS) */
static void game_step(int dt_ms, uint8_t in, uint8_t pressed)
{
    float dt = dt_ms / 1000.0f;
    s_state_ms += dt_ms;

    switch (s_state) {
    case GS_TITLE:
        light_build_some(30);   /* prepara la luz mientras se ve la portada */
        show(s_title_blink, (s_state_ms / 500) % 2 == 0);
        if ((pressed & (GP_IN_JUMP | GP_IN_FIRE)) && s_state_ms > 600) new_game(0);
        return;
    case GS_PLAY:
        if (s_banner_ms > 0 && (s_banner_ms -= dt_ms) <= 0) msg(NULL, NULL);
        update_boost(dt_ms, pressed);
        update_player(dt, dt_ms, in, pressed);
        if (s_state == GS_PLAY) update_enemies(dt, dt_ms);
        update_bullets(dt);
        break;
    case GS_DYING:
        update_enemies(dt, dt_ms);
        update_bullets(dt);
        if (s_state_ms > 1500) {
            if (s_lives <= 0) {
                msg("FIN DEL JUEGO", "Toca la pantalla (o DISP) para reintentar");
                set_state(GS_OVER);
            } else {
                msg(NULL, NULL);
                for (int i = 0; i < MAX_EB; i++) { s_eb[i].on = false; show(s_eb[i].obj, false); }
                player_spawn(s_cp_x, s_cp_y);
                set_state(GS_PLAY);
            }
        }
        break;
    case GS_CLEAR:
    case GS_OVER:
        if ((pressed & (GP_IN_JUMP | GP_IN_FIRE)) && s_state_ms > 1000) continue_after_end();
        break;
    }
    update_misc(dt_ms);
}

/* Cada vuelta del timer: si la placa tardo en dibujar, la logica se pone al dia en pasos
 * chicos (asi el juego va a la velocidad correcta aunque se vean menos cuadros), y la
 * camara, la luz y el marcador se actualizan una sola vez por cuadro. */
#define STEP_MS      20     /* tamaño maximo de un paso de logica */
#define MAX_CATCHUP 100     /* si se trabo mas que esto (ej. al abrir), no adelantar de golpe */
static void game_tick(lv_timer_t *t)
{
    (void)t;
    uint32_t now = lv_tick_get();
    int dt_ms = (int)lv_tick_diff(now, s_last_tick);
    s_last_tick = now;
    if (dt_ms > MAX_CATCHUP) dt_ms = MAX_CATCHUP;
    if (s_paused) return;

    /* medidor de velocidad: cada 2 s muestra cuadros por segundo en el monitor */
    static uint32_t fps_t0 = 0;
    static int      fps_n  = 0;
    fps_n++;
    if (fps_t0 == 0) fps_t0 = now;
    if (lv_tick_diff(now, fps_t0) >= 2000) {
        printf("JUEGO: %d cuadros por segundo\n", fps_n * 1000 / (int)lv_tick_diff(now, fps_t0));
        fps_n = 0; fps_t0 = now;
    }

    vjoy_poll();   /* joysticks de pantalla con multitouch (placa) */
    uint8_t in = s_touch_in | s_ext_in;
    uint8_t pressed = in & ~s_prev_in;
    s_prev_in = in;

    int total = dt_ms;
    while (dt_ms > 0) {
        int step = dt_ms > STEP_MS ? STEP_MS : dt_ms;
        game_state_t before = s_state;
        game_step(step, in, pressed);
        pressed = 0;                      /* lo recien apretado cuenta una sola vez */
        dt_ms -= step;
        if (s_state != before) break;     /* cambio de estado (empezo, murio...): no seguir */
    }
    if (s_state == GS_TITLE) return;
    if (P.alive) update_camera(total / 1000.0f);
    if (s_dbg_dirty && s_lbl_dbg) {           /* diagnostico del joystick de la consola */
        s_dbg_dirty = false;
        lv_label_set_text(s_lbl_dbg, s_dbg_txt);
        show(s_lbl_dbg, s_dbg_txt[0] != 0);
    }
    dark_update();
    hud_update();
}

/* ------------------------------------------------------------- eventos */

/* posicion del dedo -> perilla (recortada al circulo) y valores -1..1 (y positivo = arriba) */
static void vjoy_track(vjoy_t *j, int px, int py)
{
    float dx = (float)(px - j->cx), dy = (float)(py - j->cy);
    float d = sqrtf(dx * dx + dy * dy);
    if (d > VJOY_R) { dx = dx * VJOY_R / d; dy = dy * VJOY_R / d; }
    j->x = dx / VJOY_R; j->y = -dy / VJOY_R;
    lv_obj_align(j->knob, LV_ALIGN_CENTER, (int32_t)dx, (int32_t)dy);
}
static void vjoy_release(vjoy_t *j)
{
    j->on = false; j->x = j->y = 0;
    if (j->knob) lv_obj_align(j->knob, LV_ALIGN_CENTER, 0, 0);
}
/* como cd_motor_from_xy(): manda el eje mas empujado; velocidad segun cuanto se empuja.
 * Robot de costado: derecha o adelante = avanza; izquierda o atras = retrocede.
 * Camara como cd_axis_speed(): una sola velocidad si el empuje es claro. */
static void vjoy_apply(void)
{
    vjoy_t *m = &s_vjoy[0], *c = &s_vjoy[1];
    float ax = fabsf(m->x), ay = fabsf(m->y), a = ay >= ax ? ay : ax;
    if (!m->on || a < VJOY_MOTOR_DZ) s_touch_move = 0;
    else {
        float frac = (a - VJOY_MOTOR_DZ) / (1.0f - VJOY_MOTOR_DZ);
        bool fwd = (ay >= ax) ? (m->y > 0) : (m->x > 0);
        s_touch_move = fwd ? frac : -frac;
    }
    s_touch_aim = (!c->on || fabsf(c->y) < VJOY_AIM_MIN) ? 0 : (c->y > 0 ? 1.0f : -1.0f);
}
/* sin multitouch (simulador): eventos normales de LVGL, un dedo */
static void vjoy_event_cb(lv_event_t *e)
{
    if (s_touch_reader) return;   /* en la placa lo hace vjoy_poll() con multitouch */
    vjoy_t *j = (vjoy_t *)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED || code == LV_EVENT_PRESSING) {
        lv_indev_t *indev = lv_indev_active();
        if (!indev) return;
        lv_point_t p; lv_indev_get_point(indev, &p);
        lv_area_t a; lv_obj_get_coords(s_root, &a);    /* el juego puede estar corrido (simulador) */
        j->on = true;
        vjoy_track(j, p.x - a.x1, p.y - a.y1);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        vjoy_release(j);
    }
    vjoy_apply();
}
/* con multitouch (placa): cada cuadro se leen todos los dedos y cada joystick toma el suyo
 * (como cd_mt_timer_cb): un dedo cerca de la base lo agarra; si ya tenia dedo, sigue al mas cercano */
static void vjoy_poll(void)
{
    if (!s_touch_reader || !s_vjoy[0].base) return;
    lv_point_t pts[5];
    bool used[5] = { false };
    uint8_t np = s_touch_reader(pts, 5);
    for (int k = 0; k < 2; k++) {
        vjoy_t *j = &s_vjoy[k];
        int best = -1; float bd = 1e9f;
        float reach = j->on ? VJOY_R * 2.2f : VJOY_R * 1.25f;   /* con dedo, se lo puede llevar mas lejos */
        for (int i = 0; i < np; i++) {
            if (used[i]) continue;
            float dx = (float)(pts[i].x - j->cx), dy = (float)(pts[i].y - j->cy);
            float d = sqrtf(dx * dx + dy * dy);
            if (d < reach && d < bd) { bd = d; best = i; }
        }
        if (best >= 0) { used[best] = true; j->on = true; vjoy_track(j, pts[best].x, pts[best].y); }
        else if (j->on) vjoy_release(j);
    }
    vjoy_apply();
}
static void vjoy_create(lv_obj_t *parent, vjoy_t *j, int cx, int cy, const char *label)
{
    j->cx = cx; j->cy = cy; j->on = false; j->x = j->y = 0;
    j->base = make_rect(parent, cx - VJOY_R, cy - VJOY_R, VJOY_R * 2, VJOY_R * 2, 0x10142A, LV_RADIUS_CIRCLE);
    lv_obj_set_style_bg_opa(j->base, 110, 0);
    lv_obj_set_style_border_color(j->base, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(j->base, 120, 0);
    lv_obj_set_style_border_width(j->base, 2, 0);
    lv_obj_add_flag(j->base, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(j->base, vjoy_event_cb, LV_EVENT_PRESSED, j);
    lv_obj_add_event_cb(j->base, vjoy_event_cb, LV_EVENT_PRESSING, j);
    lv_obj_add_event_cb(j->base, vjoy_event_cb, LV_EVENT_RELEASED, j);
    lv_obj_add_event_cb(j->base, vjoy_event_cb, LV_EVENT_PRESS_LOST, j);
    lv_obj_t *l = make_label(j->base, FONT_SMALL, 0xFFFFFF, label);
    lv_obj_set_style_text_opa(l, 140, 0);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 6);
    j->knob = make_rect(j->base, 0, 0, VJOY_KNOB_R * 2, VJOY_KNOB_R * 2, 0xC8C8C8, LV_RADIUS_CIRCLE);
    lv_obj_set_style_bg_opa(j->knob, 200, 0);
    lv_obj_align(j->knob, LV_ALIGN_CENTER, 0, 0);
    lv_obj_remove_flag(j->knob, LV_OBJ_FLAG_CLICKABLE);
}

static void root_click_cb(lv_event_t *e)
{
    (void)e;
    if (s_paused) return;
    if (s_state == GS_TITLE && s_state_ms > 600) new_game(0);
    else if ((s_state == GS_CLEAR || s_state == GS_OVER) && s_state_ms > 1000) continue_after_end();
}

static void level_btn_cb(lv_event_t *e)
{
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (s_state == GS_TITLE && s_state_ms > 600 && idx >= 0 && idx < N_LEVELS) new_game(idx);
}

__attribute__((unused))   /* (botones tactiles viejos: ya no se usan) */
static void ctrl_btn_cb(lv_event_t *e)
{
    uint8_t bit = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) s_touch_in |= bit;
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) s_touch_in &= (uint8_t)~bit;
}

static void pause_btn_cb(lv_event_t *e)
{
    (void)e;
    if (s_state != GS_PLAY && s_state != GS_DYING && !s_paused) return;
    s_paused = !s_paused;
    lv_label_set_text(s_lbl_pause, s_paused ? LV_SYMBOL_PLAY : LV_SYMBOL_PAUSE);
    msg(s_paused ? "PAUSA" : NULL, NULL);
    s_last_tick = lv_tick_get();
}

static void game_close(void)
{
    if (!s_open) return;
    if (s_timer) { lv_timer_delete(s_timer); s_timer = NULL; }
    s_open = false;
    lv_obj_t *prev = s_prev_scr;
    s_prev_scr = NULL;
    if (prev && lv_obj_is_valid(prev)) lv_screen_load_anim(prev, LV_SCREEN_LOAD_ANIM_FADE_IN, 200, 0, true);
    else lv_obj_delete_async(s_scr);
    s_scr = s_root = s_world = s_far = s_mid = NULL;
    s_vig_top = s_vig_bot = NULL;
    s_dark = NULL;
    memset(s_vjoy, 0, sizeof(s_vjoy));
    s_touch_move = s_touch_aim = 0;
    s_lbl_dbg = NULL;
}

static void close_btn_cb(lv_event_t *e) { (void)e; game_close(); }

static lv_obj_t *make_button(lv_obj_t *parent, int x, int y, int w, int h, const char *txt,
                             const lv_font_t *font, lv_event_cb_t cb, uint8_t bit, lv_obj_t **lbl_out)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_radius(b, 12, 0);
    lv_obj_set_style_shadow_opa(b, 0, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(0x10142A), 0);
    lv_obj_set_style_bg_opa(b, 110, 0);
    lv_obj_set_style_bg_opa(b, 200, LV_STATE_PRESSED);
    lv_obj_set_style_border_color(b, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(b, 120, 0);
    lv_obj_set_style_border_width(b, 2, 0);
    if (bit) {
        lv_obj_add_event_cb(b, cb, LV_EVENT_PRESSED, (void *)(uintptr_t)bit);
        lv_obj_add_event_cb(b, cb, LV_EVENT_RELEASED, (void *)(uintptr_t)bit);
        lv_obj_add_event_cb(b, cb, LV_EVENT_PRESS_LOST, (void *)(uintptr_t)bit);
    } else {
        lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    }
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
    lv_label_set_text(l, txt);
    lv_obj_center(l);
    if (lbl_out) *lbl_out = l;
    return b;
}

/* ------------------------------------------------------------- API */

bool game_platform_is_open(void) { return s_open; }
void game_platform_set_ext_input(uint8_t mask) { s_ext_in = mask; }
/* lector de todos los dedos (placa): ej. hmi_touch_get_points de main.c. NULL = un solo dedo (LVGL) */
void game_platform_set_touch_reader(uint8_t (*reader)(lv_point_t *pts, uint8_t max)) { s_touch_reader = reader; }
/* texto de diagnostico arriba a la izquierda (vacio = se oculta). Se puede llamar desde otra tarea. */
void game_platform_set_debug(const char *txt)
{
    if (!txt) txt = "";
    strncpy(s_dbg_txt, txt, sizeof(s_dbg_txt) - 1);
    s_dbg_txt[sizeof(s_dbg_txt) - 1] = 0;
    s_dbg_dirty = true;
}
/* palancas analogicas: move -1..1 (+ avanza), aim_rate -1..1 (+ sube la camara). 0 = suelta */
void game_platform_set_ext_axes(float move, float aim_rate)
{
    s_ext_move    = clampf(move, -1, 1);
    s_ext_aimrate = clampf(aim_rate, -1, 1);
}
/* angulo de la camara desde afuera (servo de la cabeza): se aplica en el proximo cuadro */
void game_platform_set_aim(float deg) { if (s_open) P.aim = clampf(deg, AIM_MIN, AIM_MAX); }
/* nivel de luz desde afuera (brillo del LED del robot): 1=25% 2=50% 3=75% 4=100% */
void game_platform_set_light_level(int level)
{
    if (level < 1) level = 1;
    if (level > N_LEVELS_LIGHT) level = N_LEVELS_LIGHT;
    s_light_level = level;
}

void game_platform_open(void)
{
    if (s_open) return;
    sprites_init();

    s_paused = false;
    s_touch_in = s_ext_in = 0;
    s_ext_move = s_ext_aimrate = 0;
    s_prev_in = 0xFF; /* ignora teclas que ya estaban apretadas al abrir */
    s_world = s_far = s_mid = NULL;
    s_vig_top = s_vig_bot = NULL;
    s_dark = NULL;
    memset(&P, 0, sizeof(P));

    s_prev_scr = lv_screen_active();
    s_scr = lv_obj_create(NULL);
    lv_obj_set_size(s_scr, GW, GH);
    lv_obj_set_style_bg_color(s_scr, lv_color_hex(0x000000), 0);
    lv_obj_remove_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);

    s_root = lv_obj_create(s_scr);
    lv_obj_remove_style_all(s_root);
    lv_obj_set_size(s_root, GW, GH);
    lv_obj_set_pos(s_root, 0, 0);
    lv_obj_set_style_bg_color(s_root, lv_color_hex(C_BG_TOP), 0);
    lv_obj_set_style_bg_grad_color(s_root, lv_color_hex(C_BG_BOT), 0);
    lv_obj_set_style_bg_grad_dir(s_root, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_root, root_click_cb, LV_EVENT_CLICKED, NULL);

    /* nivel (fondo + mundo) — indices 0,1,2 del root */
    load_level(0);
    dark_create();
    if (s_dark) lv_obj_move_to_index(s_dark, 3);
    player_spawn(s_start_x, s_start_y);
    player_show(false);
    update_camera(1.0f);

    /* HUD */
    s_hud_bg = make_rect(s_root, 0, 0, GW, 46, 0x000000, 0);
    lv_obj_set_style_bg_opa(s_hud_bg, 90, 0);
    s_lbl_score = make_label(s_root, FONT_MID, 0xFFFFFF, "");
    lv_obj_set_pos(s_lbl_score, 14, 12);
    s_lbl_coins = make_label(s_root, FONT_MID, 0xFFE34A, "");
    lv_obj_set_pos(s_lbl_coins, 210, 12);
    s_lbl_lives = make_label(s_root, FONT_MID, 0xFFFFFF, "");
    lv_obj_set_pos(s_lbl_lives, 400, 12);
    /* barra de vida del robot */
    s_hp_bg = make_rect(s_root, 520, 14, HP_BAR_W, 18, 0x101010, 4);
    lv_obj_set_style_border_color(s_hp_bg, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(s_hp_bg, 2, 0);
    lv_obj_set_style_border_opa(s_hp_bg, 160, 0);
    s_hp_fill = make_rect(s_root, 522, 16, HP_BAR_W - 4, 14, 0x3EE06A, 3);
    s_lbl_dbg = make_label(s_root, FONT_SMALL, 0x7DF9FF, "");   /* diagnostico del joystick de la consola */
    lv_obj_set_pos(s_lbl_dbg, 14, 50);
    lv_obj_set_style_bg_color(s_lbl_dbg, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(s_lbl_dbg, 160, 0);
    show(s_lbl_dbg, false);
    s_lbl_light = make_label(s_root, FONT_SMALL, 0xFFD23A, "LUZ 25%");   /* nivel de luz, debajo de la vida */
    lv_obj_set_pos(s_lbl_light, 562, 32);

    /* controles en pantalla: dos joysticks como en MODOS > Control Digital (sin flechas ni botones).
     * Disparar: boton J2 de la consola. Luz: boton J1 de la consola (brillo del LED). */
    s_ctrl_box = make_container(s_root, GW, GH);
    memset(s_vjoy, 0, sizeof(s_vjoy));
    vjoy_create(s_ctrl_box, &s_vjoy[0], 98, GH - 92, "MOTOR");
    vjoy_create(s_ctrl_box, &s_vjoy[1], GW - 98, GH - 92, "CAMARA");
    s_touch_move = s_touch_aim = 0;

    s_lbl_msg = make_label(s_root, FONT_BIG, 0xFFFFFF, "");
    lv_obj_align(s_lbl_msg, LV_ALIGN_CENTER, 0, -40);
    lv_obj_set_style_text_opa(s_lbl_msg, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_lbl_msg, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(s_lbl_msg, 140, 0);
    lv_obj_set_style_pad_hor(s_lbl_msg, 16, 0);
    lv_obj_set_style_pad_ver(s_lbl_msg, 6, 0);
    lv_obj_set_style_radius(s_lbl_msg, 8, 0);
    s_lbl_sub = make_label(s_root, FONT_SMALL, 0xFFFFFF, "");
    lv_obj_align(s_lbl_sub, LV_ALIGN_CENTER, 0, 10);
    msg(NULL, NULL);

    s_btn_pause = make_button(s_root, GW - 122, 3, 52, 40, LV_SYMBOL_PAUSE, FONT_MID, pause_btn_cb, 0, &s_lbl_pause);
    make_button(s_root, GW - 62, 3, 52, 40, LV_SYMBOL_CLOSE, FONT_MID, close_btn_cb, 0, NULL);

    /* portada */
    s_title_box = make_rect(s_root, 0, 0, GW, GH, 0x0B1030, 0);
    lv_obj_set_style_bg_opa(s_title_box, 170, 0);
    lv_obj_move_to_index(s_title_box, -3); /* debajo de los botones pausa/cerrar */
    lv_obj_t *tt = make_label(s_title_box, FONT_BIG, 0xFFE34A, GAME_TITLE);
    lv_obj_align(tt, LV_ALIGN_TOP_MID, 0, 80);
    lv_obj_t *st = make_label(s_title_box, FONT_SMALL, 0xC8D0E0, GAME_SUBTITLE);
    lv_obj_align(st, LV_ALIGN_TOP_MID, 0, 124);
    lv_obj_t *hero = make_sprite(s_title_box, &spr_full);
    lv_image_set_scale(hero, 512); /* x2, escala desde el centro */
    lv_obj_set_pos(hero, GW / 2 - 30, 190);
    lv_obj_t *help = make_label(s_title_box, FONT_SMALL, 0xFFFFFF,
        "Pantalla: joystick MOTOR (izq.) y CAMARA (der.)   Consola: J2 dispara, J1 cambia la luz\n"
        "Simulador: X dispara, L cambia la luz, D/A avanza/retrocede, flechas = camara\n"
        "El robot no salta: destruye los escombros a tiros y apunta arriba con la camara.");
    lv_obj_align(help, LV_ALIGN_TOP_MID, 0, 270);
    s_title_blink = make_label(s_title_box, FONT_MID, 0x7DF9FF, "TOCA LA PANTALLA O PULSA DISP");
    lv_obj_align(s_title_blink, LV_ALIGN_TOP_MID, 0, 340);

    /* elegir nivel directo (para probar cada nivel) */
    int bw = 150, gap = 16, x0 = (GW - N_LEVELS * bw - (N_LEVELS - 1) * gap) / 2;
    for (int i = 0; i < N_LEVELS; i++) {
        char txt[16];
        snprintf(txt, sizeof(txt), "NIVEL %d", i + 1);
        lv_obj_t *b = make_button(s_title_box, x0 + i * (bw + gap), 390, bw, 48, txt, FONT_MID, level_btn_cb, 0, NULL);
        lv_obj_remove_event_cb(b, level_btn_cb);
        lv_obj_add_event_cb(b, level_btn_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }

    hud_show(false);
    set_state(GS_TITLE);
    s_last_tick = lv_tick_get();
    s_timer = lv_timer_create(game_tick, 16, NULL);
    s_open = true;
    lv_screen_load_anim(s_scr, LV_SCREEN_LOAD_ANIM_FADE_IN, 200, 0, false);
}
