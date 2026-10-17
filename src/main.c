#include <genesis.h>
#include <resources.h>
#include "ciudad.h"     /* tiles, paleta, fondo, titulo y game over (generado) */
#include "suburbio.h"   /* tiles, paleta y fondo del nivel 2 (generado) */
#include "ruta.h"   /* tiles, paleta y fondo del nivel 3 (generado) */
#include "sega.h"   /* logo SEGA indexado para la pantalla de inicio */
#include "intro_pantalla.h"   /* imagen de la pantalla "relax" despues del logo SEGA (generado) */
#include "congratulations.h"   /* pantalla CONGRATULATIONS! del final del nivel 3, con la animacion de las manos (generado) */
#include "foto_ramon.h"   /* foto del autor (pixel art) para la pantalla de DISCLAIMER (generado) */

/* ------------------------------------------------------------------
   YOU'RE GONNA GO FAR, KID - plataformas para Sega Genesis (SGDK 2.x)
   Mundo 1-1 (Ciudad), 1-2 (Suburbio) y 1-3 (Carretera, estilo Crazy Taxi).
   ------------------------------------------------------------------ */

/* ---------- Nombres que aparecen en el menu y en el HUD ---------- */
#define NOMBRE_1 "DEXTER"
#define NOMBRE_2 "NOODLES"

/* ---------- Tamano del nivel (en tiles de 8x8) ---------- */
#define ANCHO_T     128             /* ancho del PLANO de la Genesis: 128 tiles = 1024 px (el maximo) */
#define NIVEL_COLS  375             /* niveles 1 y 2: 375 columnas = 3000 px; como el plano mide 128, se va redibujando por columnas */
#define ALTO_T      28              /* 28 tiles = 224 px */
#define NIVEL_PX    (NIVEL_COLS * 8)
#define PANTALLA_W  320
#define PANTALLA_H  224
#define COL_PANT_MAX (((ANCHO_T * 8) - PANTALLA_W) / 8)   /* se usa para limpiar texto en el plano */

/* ---------- Hitbox del jugador ---------- */
#define HB_ANCHO    16
#define HB_ALTO     24
#define SPR_OFF_X   8
#define SPR_OFF_Y   8

/* ---------- Fisica ---------- */
#define VEL_X       3
#define GRAVEDAD    5
#define VEL_SALTO   (-100)
#define CORTE_SALTO (-40)
#define CAIDA_MAX   128
#define REBOTE      (-70)

#define BOTON_SALTO (BUTTON_A | BUTTON_B | BUTTON_C)
#define TIEMPO_INICIAL 100
#define TIEMPO_NIVEL12 120
#define MAX_VIDAS   5

/* ---------- Nivel 3: carretera (taxi) ---------- */
#define DIST_META       6000    /* px de recorrido hasta la linea de meta */
#define DIST_CONTROL_1  2000    /* puntos de control (distancia) */
#define DIST_CONTROL_2  4000
#define TAXI_ALTO       40
#define VEL_TAXI_NORMAL 3       /* px por frame */
#define VEL_TAXI_TURBO  5       /* manteniendo DERECHA */
#define VEL_TAXI_FRENO  1       /* manteniendo IZQUIERDA */
#define CARRIL_MIN      172     /* y de las ruedas del carril de arriba */
#define CARRIL_MAX      216     /* y de las ruedas del carril de abajo */
#define BANDA_COLISION  14      /* diferencia de "profundidad" para que haya choque */
#define SPAWN_ADELANTE  340     /* a que distancia delante del taxi aparecen los enemigos */
#define INVUL_FRAMES    90

/* ---------- Musica ---------- */
#define MUSICA 1
#define MUSICA_NIVEL3 musicaNivel3

#if MUSICA == 1
    #define MUSICA_PLAY(track)    XGM_startPlay(track)
    #define MUSICA_PAUSE()        XGM_pausePlay()
    #define MUSICA_RESUME()       XGM_resumePlay()
    #define MUSICA_STOP()         XGM_stopPlay()
#elif MUSICA == 2
    #define MUSICA_PLAY(track)    XGM2_play(track)
    #define MUSICA_PAUSE()        XGM2_pause()
    #define MUSICA_RESUME()       XGM2_resume()
    #define MUSICA_STOP()         XGM2_stop()
#else
    #define MUSICA_PLAY(track)
    #define MUSICA_PAUSE()
    #define MUSICA_RESUME()
    #define MUSICA_STOP()
#endif

/* ---------- Estados del juego ---------- */
#define ESTADO_TITULO   0
#define ESTADO_MENU     1
#define ESTADO_JUEGO    2
#define ESTADO_FIN      3
#define ESTADO_GAMEOVER 4
#define ESTADO_PAUSA    5
#define ESTADO_CREDITOS 6
#define ESTADO_INTRO    7   /* pantalla "LEVEL n + vidas" al empezar cada nivel */
#define ESTADO_RESUMEN  8   /* pantalla de monedas al terminar un nivel */
#define ESTADO_OPCIONES 9   /* menu de opciones (dificultad y vidas), se entra desde el titulo */

#define TIT_X 10
#define TIT_Y 5
#define GO_X  9
#define GO_Y  8

#define TILE_BASE   (TILE_USER_INDEX + 500)
#define ATTR(id)    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_BASE + (id) - 1)

static const SpriteDefinition* const defsPersonaje[2] = { &sprDexter, &sprNoodles };
/* Tipos 0-2: nivel 1 (enemigo, pinchos, caja)
   Tipos 3-5: nivel 2 (sombra, ciempies, insecto) */
#define TIPO_SOMBRA   3
#define TIPO_CIEMPIES 4
#define TIPO_INSECTO  5

static const SpriteDefinition* const defsEnemigo[6] =
{
    &sprEnemigo, &sprPinchos, &sprCaja, &sprSombra, &sprCiempies, &sprInsecto
};

static const u8 anchoEnemigo[6]    = { 24, 24, 24, 24, 64, 24 };
static const u8 alturaEnemigo[6]   = { 24, 24, 32, 32, 24, 16 };
static const u8 framesEnemigo[6]   = {  2,  4,  4,  4,  4,  4 };
static const u8 velFrameEnemigo[6] = { 10,  6, 14, 10,  8,  4 };   /* el insecto bate las alas rapido */
static const u8 pisableEnemigo[6]  = {  1,  0,  0,  1,  1,  0 }; /* 1 = muere al saltarle encima */
static const u8 movEnemigo[6]      = {  1,  2,  0,  1,  1,  2 }; /* 0 = quieto, n = se mueve cada n frames */
static const u8 flipEnemigo[6]     = {  1,  0,  0,  1,  1,  1 }; /* 1 = se da vuelta segun su direccion */
static const u8 volarEnemigo[6]    = {  0,  0,  0,  0,  0,  1 }; /* 1 = vuela (nivel 2): va y viene en el aire, sin tocar el suelo */

#define ALTURA_VUELO  40    /* px que flota por encima del suelo (sin contar la onda) */
#define RADIO_VUELO   40    /* cuanto se aleja hacia cada lado de su punto de origen */
static const s8 ondaVuelo[32] = { 0, 2, 3, 4, 6, 7, 7, 8, 8, 8, 7, 7, 6, 4, 3, 2, 0, -2, -3, -4, -6, -7, -7, -8, -8, -8, -7, -7, -6, -4, -3, -2 };

/* Animaciones del jugador */
#define ANIM_QUIETO 0
#define ANIM_CORRER 1
#define ANIM_SALTO  2
#define ANIM_CAIDA  3
static const u8 numFramesAnim[4] = { 4, 4, 1, 1 };
static const u8 velAnim[4]       = { 12, 6, 1, 1 };

/* ================================================================== */
/* DISEÑO DE NIVELES INDEPENDIENTES Y ESPACIADOS                      */
/* ================================================================== */

/* --- NIVEL 1: CIUDAD (375 columnas) ---
   tramos: { ultima columna del tramo, fila del suelo (0 = hueco) }
   plataformas: { columna, fila, largo }   monedas: { columna, fila }
   enemigos: { columna, fila, tipo, dificultad minima }  (0 = siempre, 1 = normal y dificil, 2 = solo dificil) */
#define NUM_TRAMOS_1 23
static const u16 tramos1[NUM_TRAMOS_1][2] =
{
    { 36, 25 }, { 40, 0 }, { 66, 25 }, { 70, 0 }, { 95, 25 },
    { 99, 0 }, { 139, 25 }, { 143, 0 }, { 169, 25 }, { 173, 0 },
    { 200, 25 }, { 204, 0 }, { 225, 25 }, { 229, 0 }, { 264, 25 },
    { 268, 0 }, { 294, 25 }, { 298, 0 }, { 323, 25 }, { 327, 0 },
    { 354, 25 }, { 358, 0 }, { 374, 23 }
};

#define NUM_PLAT_1 11
static const u16 plataformas1[NUM_PLAT_1][3] =
{
    { 37, 19, 4 }, { 67, 20, 5 }, { 96, 19, 4 }, { 140, 19, 5 },
    { 170, 20, 4 }, { 201, 19, 4 }, { 226, 19, 4 }, { 265, 19, 4 },
    { 295, 19, 5 }, { 324, 20, 5 }, { 355, 19, 4 }
};

#define NUM_DECORACIONES_1 29
/* columna, tipo: 0 = fuego (2 tiles), 1 = escombros (2 tiles), 2 = llama, 3 = barril, 4 = farol */
static const u16 decoraciones1[NUM_DECORACIONES_1][2] =
{
    { 5, 0 }, { 31, 4 }, { 42, 4 }, { 54, 4 }, { 64, 4 }, { 76, 2 }, { 90, 4 }, { 101, 2 },
    { 111, 4 }, { 124, 3 }, { 135, 3 }, { 145, 0 }, { 160, 0 }, { 175, 0 }, { 186, 0 }, { 206, 3 },
    { 221, 1 }, { 235, 3 }, { 254, 3 }, { 262, 2 }, { 272, 0 }, { 281, 1 }, { 292, 1 }, { 301, 2 },
    { 314, 2 }, { 329, 4 }, { 338, 4 }, { 350, 1 }, { 365, 0 }
};

#define NUM_MONEDAS_1 40
static const u16 monedasPos1[NUM_MONEDAS_1][2] =
{
    { 18, 23 }, { 19, 23 }, { 23, 23 }, { 24, 23 }, { 28, 23 }, { 29, 23 },
    { 33, 23 }, { 34, 23 }, { 38, 17 }, { 39, 17 }, { 68, 18 }, { 69, 18 },
    { 97, 17 }, { 98, 17 }, { 121, 23 }, { 122, 23 }, { 126, 23 }, { 127, 23 },
    { 141, 17 }, { 142, 17 }, { 171, 18 }, { 172, 18 }, { 202, 17 }, { 203, 17 },
    { 227, 17 }, { 228, 17 }, { 246, 23 }, { 247, 23 }, { 251, 23 }, { 252, 23 },
    { 266, 17 }, { 267, 17 }, { 296, 17 }, { 297, 17 }, { 325, 18 }, { 326, 18 },
    { 356, 17 }, { 357, 17 }, { 364, 21 }, { 365, 21 }
};

#define NUM_ENEMIGOS_1 37
static const u16 enemigosInicio1[NUM_ENEMIGOS_1][4] =
{
    { 44, 25, 1, 0 }, { 50, 25, 0, 2 }, { 55, 25, 1, 0 },
    { 61, 25, 1, 1 }, { 74, 25, 1, 2 }, { 80, 25, 2, 0 },
    { 87, 25, 0, 2 }, { 104, 25, 0, 1 }, { 109, 25, 2, 0 },
    { 114, 25, 0, 0 }, { 135, 25, 1, 2 }, { 148, 25, 1, 0 },
    { 155, 25, 0, 1 }, { 160, 25, 0, 2 }, { 165, 25, 2, 0 },
    { 176, 25, 0, 2 }, { 182, 25, 2, 1 }, { 187, 25, 1, 0 },
    { 192, 25, 1, 0 }, { 209, 25, 0, 2 }, { 214, 25, 0, 0 },
    { 221, 25, 0, 1 }, { 232, 25, 2, 2 }, { 239, 25, 1, 0 },
    { 260, 25, 2, 2 }, { 271, 25, 1, 1 }, { 277, 25, 0, 0 },
    { 282, 25, 0, 0 }, { 289, 25, 1, 2 }, { 303, 25, 2, 0 },
    { 309, 25, 2, 1 }, { 314, 25, 2, 2 }, { 319, 25, 1, 0 },
    { 331, 25, 0, 2 }, { 336, 25, 0, 1 }, { 343, 25, 2, 0 },
    { 348, 25, 1, 0 }
};

/* --- NIVEL 2: SUBURBIO (375 columnas) ---
   Este nivel es mas vertical: terrazas escalonadas (suelo a filas 23, 21 y 19), una torre con escalon
   y una ruta aerea de plataformas que sube hasta la fila 12, recorre un tramo alto y vuelve a bajar.
   tramos: { ultima columna del tramo, fila del suelo (0 = hueco) }
   plataformas: { columna, fila, largo }   monedas: { columna, fila }
   enemigos: { columna, fila, tipo, dificultad minima }  (0 = siempre, 1 = normal y dificil, 2 = solo dificil) */
#define NUM_TRAMOS_2 22
static const u16 tramos2[NUM_TRAMOS_2][2] =
{
    { 43, 25 }, { 47, 0 }, { 60, 25 }, { 64, 23 }, { 82, 21 },
    { 95, 25 }, { 99, 0 }, { 214, 25 }, { 217, 0 }, { 271, 25 },
    { 277, 19 }, { 285, 25 }, { 289, 23 }, { 293, 21 }, { 311, 19 },
    { 315, 21 }, { 319, 23 }, { 334, 25 }, { 338, 0 }, { 354, 25 },
    { 358, 0 }, { 374, 23 }
};

#define NUM_PLAT_2 15
static const u16 plataformas2[NUM_PLAT_2][3] =
{
    { 44, 19, 5 }, { 96, 20, 5 }, { 143, 21, 4 }, { 150, 18, 4 },
    { 157, 15, 4 }, { 164, 12, 6 }, { 173, 12, 5 }, { 181, 12, 6 },
    { 190, 15, 4 }, { 197, 18, 4 }, { 204, 21, 4 }, { 215, 20, 3 },
    { 268, 21, 4 }, { 335, 19, 4 }, { 355, 19, 4 }
};

#define NUM_DECORACIONES_2 44
/* columna, tipo: 0 = cerca (2 tiles), 1 = matorral, 2 = farol */
static const u16 decoraciones2[NUM_DECORACIONES_2][2] =
{
    { 5, 2 }, { 10, 2 }, { 22, 1 }, { 30, 2 }, { 40, 1 }, { 49, 1 }, { 59, 2 }, { 67, 1 },
    { 75, 1 }, { 80, 1 }, { 86, 2 }, { 92, 1 }, { 101, 1 }, { 108, 0 }, { 117, 0 }, { 126, 2 },
    { 131, 1 }, { 138, 1 }, { 148, 1 }, { 156, 2 }, { 161, 0 }, { 171, 1 }, { 178, 0 }, { 187, 2 },
    { 196, 1 }, { 202, 2 }, { 211, 2 }, { 220, 1 }, { 227, 0 }, { 236, 0 }, { 242, 0 }, { 252, 0 },
    { 260, 1 }, { 267, 2 }, { 279, 0 }, { 287, 2 }, { 295, 2 }, { 304, 0 }, { 313, 2 }, { 323, 2 },
    { 330, 0 }, { 340, 1 }, { 346, 1 }, { 360, 2 }
};

#define NUM_MONEDAS_2 40
static const u16 monedasPos2[NUM_MONEDAS_2][2] =
{
    { 18, 23 }, { 19, 23 }, { 45, 17 }, { 46, 17 }, { 71, 19 }, { 72, 19 },
    { 97, 18 }, { 98, 18 }, { 144, 19 }, { 145, 19 }, { 151, 16 }, { 152, 16 },
    { 158, 13 }, { 159, 13 }, { 165, 10 }, { 166, 10 }, { 174, 10 }, { 175, 10 },
    { 182, 10 }, { 183, 10 }, { 191, 13 }, { 192, 13 }, { 198, 16 }, { 199, 16 },
    { 205, 19 }, { 206, 19 }, { 216, 18 }, { 217, 18 }, { 269, 19 }, { 270, 19 },
    { 274, 17 }, { 275, 17 }, { 300, 17 }, { 301, 17 }, { 336, 17 }, { 337, 17 },
    { 356, 17 }, { 357, 17 }, { 364, 21 }, { 365, 21 }
};

#define NUM_ENEMIGOS_2 36
static const u16 enemigosInicio2[NUM_ENEMIGOS_2][4] =
{
    { 40, 25, TIPO_SOMBRA, 0 }, { 51, 25, TIPO_SOMBRA, 2 }, { 56, 25, TIPO_SOMBRA, 0 },
    { 66, 21, TIPO_SOMBRA, 1 }, { 72, 21, TIPO_SOMBRA, 2 }, { 76, 21, TIPO_SOMBRA, 0 },
    { 84, 25, TIPO_SOMBRA, 2 }, { 90, 25, TIPO_SOMBRA, 1 }, { 103, 25, TIPO_SOMBRA, 0 },
    { 109, 25, TIPO_CIEMPIES, 0 }, { 135, 25, TIPO_SOMBRA, 2 }, { 139, 25, TIPO_SOMBRA, 0 },
    { 149, 25, TIPO_INSECTO, 1 }, { 155, 25, TIPO_CIEMPIES, 2 }, { 166, 25, TIPO_CIEMPIES, 0 },
    { 175, 25, TIPO_INSECTO, 2 }, { 182, 25, TIPO_SOMBRA, 1 }, { 188, 25, TIPO_SOMBRA, 0 },
    { 193, 25, TIPO_SOMBRA, 0 }, { 197, 25, TIPO_INSECTO, 2 }, { 210, 25, TIPO_SOMBRA, 0 },
    { 221, 25, TIPO_SOMBRA, 1 }, { 225, 25, TIPO_SOMBRA, 2 }, { 230, 25, TIPO_SOMBRA, 0 },
    { 234, 25, TIPO_INSECTO, 2 }, { 240, 25, TIPO_SOMBRA, 1 }, { 260, 25, TIPO_INSECTO, 0 },
    { 274, 19, TIPO_SOMBRA, 0 }, { 280, 25, TIPO_SOMBRA, 2 }, { 295, 19, TIPO_SOMBRA, 0 },
    { 299, 19, TIPO_INSECTO, 1 }, { 307, 19, TIPO_SOMBRA, 2 }, { 323, 25, TIPO_INSECTO, 0 },
    { 330, 25, TIPO_SOMBRA, 2 }, { 342, 25, TIPO_INSECTO, 1 }, { 349, 25, TIPO_INSECTO, 0 }
};

#define COL_CONTROL_1 125     /* puntos de control (columnas) */
#define COL_CONTROL_2 250
#define COL_META      (NIVEL_COLS - 4)

/* --- NIVEL 3: CARRETERA ---
   x en px desde el inicio, carril (0 = arriba, 1 = medio, 2 = abajo), tipo de enemigo (0-5) y
   dificultad minima en la que aparece (0 = siempre, 1 = normal y dificil, 2 = solo dificil).
   Sin enemigos cerca de los puntos de control (2000 y 4000). */
static const u16 obstaculos3[][4] =
{
    {  360, 1, 0, 2 }, {  500, 1, 0, 0 }, {  675, 2, 0, 1 }, {  850, 0, 1, 0 },
    { 1025, 1, 1, 1 }, { 1060, 0, 0, 2 }, { 1200, 2, 2, 0 }, { 1375, 0, 3, 1 },
    { 1410, 2, 1, 2 }, { 1550, 1, 3, 0 }, { 1700, 2, 3, 2 }, { 1850, 0, 4, 0 },
    { 2300, 1, 5, 0 }, { 2335, 2, 3, 2 }, { 2475, 0, 2, 1 }, { 2650, 2, 0, 0 },
    { 2685, 0, 2, 2 }, { 2825, 1, 0, 1 }, { 3000, 0, 1, 0 }, { 3035, 1, 0, 2 },
    { 3175, 2, 1, 1 }, { 3350, 1, 2, 0 }, { 3385, 2, 1, 2 }, { 3525, 0, 3, 1 },
    { 3700, 2, 4, 0 }, { 3735, 0, 3, 2 }, { 4300, 1, 3, 0 }, { 4475, 2, 2, 1 },
    { 4510, 1, 2, 2 }, { 4650, 0, 5, 0 }, { 4825, 1, 0, 1 }, { 4860, 0, 0, 2 },
    { 5000, 2, 0, 0 }, { 5175, 0, 1, 1 }, { 5210, 2, 1, 2 }, { 5350, 1, 1, 0 },
    { 5650, 0, 2, 0 }
};
#define NUM_OBST_3 ((u16)(sizeof(obstaculos3) / sizeof(obstaculos3[0])))

static const s16 carrilY[3] = { 172, 194, 216 };
/* cuantos px por frame avanza cada enemigo hacia el taxi (viene de frente) */
static const u8 velCarretera[6] = { 1, 2, 0, 1, 1, 2 };

/* decoracion de la vereda (columna del plano, que se repite cada 1024 px) */
static const u8 palmeras3[] = { 6, 34, 60, 92, 118 };
static const u8 faroles3[]  = { 20, 48, 76, 104 };

#define MAX_MONEDAS 64
#define MAX_ENEMIGOS 16         /* enemigos activos a la vez (los demas se activan al acercarse) */
#define MAX_LISTA_ENEM 48       /* tamano maximo de la lista de enemigos de un nivel */

static u8 monedaViva[MAX_MONEDAS];
static u8 monedas = 0;

typedef struct
{
    s16 x;
    s16 y;
    s16 dir;
    u8 tipo;
    u8 vivo;
    u8 frame;
    u8 tick;
    s16 base;   /* nivel 3: y de los pies (profundidad en la calle); nivel 2: altura de vuelo */
    u8 aux;     /* fase para el movimiento (nivel 3 y vuelo del nivel 2) */
    s16 x0;     /* nivel 2: punto de origen del patrullaje en vuelo */
    u8 idx;     /* niveles 1 y 2: indice en la lista del nivel (255 = casillero libre) */
    Sprite* spr;
} Enemigo;

static Enemigo enemigos[MAX_ENEMIGOS];

static u8 sueloTop[NIVEL_COLS];     /* fila del suelo de cada columna (0 = hueco) */
static u8 platFila[NIVEL_COLS];     /* fila de la plataforma de cada columna (0 = no hay) */
static u8 enemigoMuerto[MAX_LISTA_ENEM];
static s16 colIzqDib = 0, colDerDib = -1;   /* columnas del nivel que estan dibujadas en el plano */

/* ---------- Estado del jugador y Nivel ---------- */
Sprite* jugador = NULL;
s16 plx = 16;
s16 ply = 100;
s16 ply16;
s16 vx = 0;
s16 vy = 0;
bool enSuelo = FALSE;
bool mirandoIzq = FALSE;
u8 estado = ESTADO_TITULO;
u8 nivelActual = 1;

/* Dificultad: cambia la cantidad de enemigos. Cada enemigo de las listas lleva la dificultad
   minima en la que aparece: 0 = en todas, 1 = en normal y dificil, 2 = solo en dificil. */
#define DIF_FACIL    0
#define DIF_NORMAL   1
#define DIF_DIFICIL  2
static u8 dificultad = DIF_NORMAL;
u8 animActual = 255;
u8 frameAnim = 0;
u8 tickAnim = 0;
s16 camx = 0;
u16 frame = 0;
s16 tiempo = TIEMPO_INICIAL;
u8 contTiempo = 0;
u8 vidas = MAX_VIDAS;
static u8 vidasIniciales = MAX_VIDAS;   /* se elige en OPTIONS (1..9) */
s16 puntoControlX = 16;
static u16 timerTransicion = 0;

/* ---------- Estado del nivel 3 ---------- */
static s16 distancia = 0;               /* px recorridos */
static s16 velTaxi = VEL_TAXI_NORMAL;
static s16 taxiX = 60;                  /* posicion en pantalla */
static s16 taxiBase = 194;              /* y de las ruedas */
static u16 invul = 0;
static u16 sigObst = 0;
static u8 metaDibujada = 0;
static s16 distControl = 0;

static void hudActualizar(void);
static void hudCrear(void);
static void resetEnemigos(void);
static void morir(void);
static void reaparecer3(void);
static void prepararCarretera(void);
static void mostrarFinal(void);

/* ---------- Menu de personajes ---------- */
static Sprite* menuSpr[2];
static u8 seleccion = 0;

/* ---------- Entrada ---------- */
static volatile u16 joyEstado = 0;
static volatile u8 saltoPedido = 0;
static volatile u8 startPedido = 0;
static volatile u8 izqPedido = 0;
static volatile u8 derPedido = 0;
static volatile u8 arribaPedido = 0;
static volatile u8 abajoPedido = 0;

static void joyEvento(u16 joy, u16 cambio, u16 botones)
{
    if (joy != JOY_1) return;
    joyEstado = botones;
    if ((cambio & BOTON_SALTO) && (botones & BOTON_SALTO))   saltoPedido = 1;
    if ((cambio & BUTTON_START) && (botones & BUTTON_START)) startPedido = 1;
    if ((cambio & BUTTON_LEFT) && (botones & BUTTON_LEFT))   izqPedido = 1;
    if ((cambio & BUTTON_RIGHT) && (botones & BUTTON_RIGHT)) derPedido = 1;
    if ((cambio & BUTTON_UP) && (botones & BUTTON_UP))       arribaPedido = 1;
    if ((cambio & BUTTON_DOWN) && (botones & BUTTON_DOWN))   abajoPedido = 1;
}

static void limpiarPedidos(void)
{
    saltoPedido = 0;
    startPedido = 0;
    izqPedido = 0;
    derPedido = 0;
    arribaPedido = 0;
    abajoPedido = 0;
}

/* ------------------------------------------------------------------ */
/* CONSTRUCCION DE NIVEL                                              */
/* ------------------------------------------------------------------ */
static void crearNivel(void)
{
    u16 x = 0, i, k;
    memset(platFila, 0, sizeof(platFila));
    memset(sueloTop, 0, sizeof(sueloTop));
    memset(monedaViva, 0, sizeof(monedaViva));

    if (nivelActual == 1)
    {
        for (i = 0; i < NUM_TRAMOS_1; i++)
            while (x <= tramos1[i][0] && x < NIVEL_COLS)
                sueloTop[x++] = (u8)tramos1[i][1];
        for (i = 0; i < NUM_PLAT_1; i++)
            for (k = 0; k < plataformas1[i][2]; k++)
                if (plataformas1[i][0] + k < NIVEL_COLS)
                    platFila[plataformas1[i][0] + k] = (u8)plataformas1[i][1];
    }
    else
    {
        for (i = 0; i < NUM_TRAMOS_2; i++)
            while (x <= tramos2[i][0] && x < NIVEL_COLS)
                sueloTop[x++] = (u8)tramos2[i][1];
        for (i = 0; i < NUM_PLAT_2; i++)
            for (k = 0; k < plataformas2[i][2]; k++)
                if (plataformas2[i][0] + k < NIVEL_COLS)
                    platFila[plataformas2[i][0] + k] = (u8)plataformas2[i][1];
    }
}

static u16 tileDeMapa(u8 v, u16 x, u16 y)
{
    if (nivelActual == 1)
    {
        switch (v)
        {
            case 1:  return (x & 1) ? T_TOPE1 : T_TOPE0;
            case 2:  return (((x * 3) + (y * 5)) % 4 == 0) ? T_LADR1 : T_LADR0;
            case 3:  return T_PLAT_L;
            case 4:  return T_PLAT_M;
            default: return T_PLAT_R;
        }
    }
    else
    {
        switch (v)
        {
            case 1:  return (x & 1) ? TS_TOPE1 : TS_TOPE0;
            case 2:  return (((x * 3) + (y * 5)) % 4 == 0) ? TS_PIED1 : TS_PIED0;
            case 3:  return TS_PLAT_L;
            case 4:  return TS_PLAT_M;
            default: return TS_PLAT_R;
        }
    }
}

static void poner(u16 x, u16 y, u16 id)
{
    VDP_setTileMapXY(BG_A, ATTR(id), x, y);
}

/* una columna de vereda + calle (BG_A) */
static void dibujarColumnaRuta(u16 x)
{
    u16 y, t, h;
    poner(x, 16, (x & 3) < 2 ? TC_ACERA_A : TC_ACERA_B);
    poner(x, 17, TC_CORDON);
    for (y = 18; y < ALTO_T; y++)
    {
        t = TC_ASFALTO_A;
        h = (x * 7 + y * 13) % 11;
        if (h == 0) t = TC_ASFALTO_B; else if (h == 5) t = TC_ASFALTO_C;
        if (y == 22 && (x & 3) < 2) t = TC_DASH_A;
        if (y == 25 && (x & 3) < 2) t = TC_DASH_B;
        poner(x, y, t);
    }
}

static void dibujarCarretera(void)
{
    u16 x, y, i, c;

    for (y = 0; y < ALTO_T; y++)
        for (x = 0; x < ANCHO_T; x++)
            VDP_setTileMapXY(BG_B, ATTR(fondoCarretera[y][x & 63]), x, y);

    for (x = 0; x < ANCHO_T; x++)
        dibujarColumnaRuta(x);

    for (i = 0; i < sizeof(palmeras3); i++)
    {
        c = palmeras3[i];
        for (y = 0; y < 4; y++)
        {
            poner(c,     12 + y, TC_PALMA_00 + y * 2);
            poner(c + 1, 12 + y, TC_PALMA_00 + y * 2 + 1);
        }
    }
    for (i = 0; i < sizeof(faroles3); i++)
    {
        c = faroles3[i];
        for (y = 0; y < 3; y++)
            poner(c, 13 + y, TC_FAROL_0 + y);
    }
}

static void dibujarMeta(void)
{
    u16 x = (DIST_META >> 3) & 127, y;
    for (y = 18; y < ALTO_T; y++)
    {
        poner(x,     y, (y & 1) ? TC_META_B : TC_META_A);
        poner(x + 1, y, (y & 1) ? TC_META_A : TC_META_B);
    }
    metaDibujada = 1;
}

static void borrarMeta(void)
{
    u16 x = (DIST_META >> 3) & 127;
    dibujarColumnaRuta(x);
    dibujarColumnaRuta(x + 1);
    metaDibujada = 0;
}

/* ------------------------------------------------------------------ */
/* NIVELES 1 Y 2: ESCENARIO POR COLUMNAS                              */
/* ------------------------------------------------------------------ */
/* El plano de la Genesis mide como maximo 128 tiles, pero los niveles tienen 720 columnas.
   Entonces el plano A se usa como un buffer circular: la columna `x` del nivel se dibuja en la
   columna `x & 127` del plano justo antes de que entre en pantalla. El scroll del hardware ya
   da la vuelta solo cada 1024 px. El fondo (plano B) se repite cada 64 columnas, asi que no
   hace falta redibujarlo. */
static s16 camDesdeX(s16 x)
{
    s16 c = x + HB_ANCHO / 2 - PANTALLA_W / 2;
    if (c < 0) c = 0;
    if (c > NIVEL_PX - PANTALLA_W) c = NIVEL_PX - PANTALLA_W;
    return c;
}

/* decoracion que cae en la columna x (las de 2 tiles ocupan la columna c y la c+1) */
static void ponerDecoColumna(u16* id, s16 x)
{
    u16 i;
    u16 n = (nivelActual == 1) ? NUM_DECORACIONES_1 : NUM_DECORACIONES_2;

    for (i = 0; i < n; i++)
    {
        u16 c = (nivelActual == 1) ? decoraciones1[i][0] : decoraciones2[i][0];
        u16 k = (nivelActual == 1) ? decoraciones1[i][1] : decoraciones2[i][1];
        s16 d = x - (s16)c;
        u16 f;
        if (d < 0 || d > 1) continue;
        f = sueloTop[c];
        if (f < 2) continue;

        if (nivelActual == 1)
        {
            switch (k)
            {
                case 0: id[f - 1] = d ? T_FUEGO_R : T_FUEGO_L; break;
                case 1: id[f - 1] = d ? T_ESCOMB_R : T_ESCOMB_L; break;
                case 2: if (!d) id[f - 1] = T_LLAMA; break;
                case 3: if (!d) id[f - 1] = T_BARRIL; break;
                default: if (!d) { id[f - 2] = T_FAROL_T; id[f - 1] = T_FAROL_B; } break;
            }
        }
        else
        {
            switch (k)
            {
                case 0: id[f - 1] = TS_CERCA; break;
                case 1: if (!d) id[f - 1] = TS_MATOR; break;
                default: if (!d) { id[f - 2] = TS_FAROL_T; id[f - 1] = TS_FAROL_B; } break;
            }
        }
    }
}

/* dibuja la columna x del nivel (suelo, plataformas, decoracion y monedas vivas) */
static void dibujarColumna(s16 x)
{
    u16 id[ALTO_T];
    u16 y, i;
    u16 px = (u16)x & (ANCHO_T - 1);
    u8 g = sueloTop[x];
    u8 pf = platFila[x];
    u16 nMon = (nivelActual == 1) ? NUM_MONEDAS_1 : NUM_MONEDAS_2;

    for (y = 0; y < ALTO_T; y++)
    {
        u8 v = 0;
        if (g && y >= g)
            v = (y == g) ? 1 : 2;
        else if (pf && y == pf)
        {
            if (x == 0 || platFila[x - 1] != pf) v = 3;                              /* borde izquierdo */
            else if (x == NIVEL_COLS - 1 || platFila[x + 1] != pf) v = 5;            /* borde derecho */
            else v = 4;
        }
        id[y] = v ? tileDeMapa(v, (u16)x, y) : 0;
    }

    ponerDecoColumna(id, x);

    for (i = 0; i < nMon; i++)
    {
        u16 mx = (nivelActual == 1) ? monedasPos1[i][0] : monedasPos2[i][0];
        u16 my;
        if (!monedaViva[i] || mx != (u16)x) continue;
        my = (nivelActual == 1) ? monedasPos1[i][1] : monedasPos2[i][1];
        id[my]     = (nivelActual == 1) ? T_MONEDA_T : TS_MONEDA_T;
        id[my + 1] = (nivelActual == 1) ? T_MONEDA_B : TS_MONEDA_B;
    }

    for (y = 0; y < ALTO_T; y++)
        VDP_setTileMapXY(BG_A, id[y] ? ATTR(id[y]) : 0, px, y);
}

/* dibuja lo que falta para cubrir la pantalla actual (y 1 columna de margen a cada lado).
   Las columnas dibujadas siempre ocupan menos de 128, asi que ninguna pisa a otra. */
static void streamAvanzar(s16 camPx)
{
    s16 c0 = (camPx >> 3) - 1;
    s16 c1 = (camPx >> 3) + 41;
    if (c0 < 0) c0 = 0;
    if (c1 > NIVEL_COLS - 1) c1 = NIVEL_COLS - 1;

    while (colDerDib < c1)
    {
        dibujarColumna(++colDerDib);
        if (colDerDib - colIzqDib > 100) colIzqDib = colDerDib - 100;
    }
    while (colIzqDib > c0)
    {
        dibujarColumna(--colIzqDib);
        if (colDerDib - colIzqDib > 100) colDerDib = colIzqDib + 100;
    }
}

/* limpia el plano A y lo vuelve a armar desde la camara dada (inicio de nivel, reaparicion) */
static void streamIniciar(s16 camPx)
{
    s16 c0 = (camPx >> 3) - 1;
    if (c0 < 0) c0 = 0;
    VDP_clearPlane(BG_A, TRUE);
    colIzqDib = c0;
    colDerDib = c0 - 1;
    streamAvanzar(camPx);
}

static void dibujarEscenario(void)
{
    u16 x, y;

    if (nivelActual == 3)
    {
        dibujarCarretera();
        return;
    }

    for (y = 0; y < ALTO_T; y++)
    {
        for (x = 0; x < ANCHO_T; x++)
        {
            u16 tileFondo = (nivelActual == 1) ? fondoMapa[y][x & 63] : fondoSuburbio[y][x & 63];
            if (tileFondo)
                VDP_setTileMapXY(BG_B, ATTR(tileFondo), x, y);
        }
    }

    streamIniciar(0);   /* los niveles siempre arrancan con la camara en 0 */
}

/* ------------------------------------------------------------------ */
/* COLISIONES                                                         */
/* ------------------------------------------------------------------ */
static u8 celda(s16 tx, s16 ty)
{
    u8 g, pf;
    if (tx < 0 || tx >= NIVEL_COLS) return 1;
    if (ty < 0 || ty >= ALTO_T) return 0;
    g = sueloTop[tx];
    if (g && ty >= g) return (ty == g) ? 1 : 2;
    pf = platFila[tx];
    if (pf && ty == pf) return 3;
    return 0;
}

static bool solido(s16 px, s16 py)
{
    return celda(px >> 3, py >> 3) != 0;
}

static bool solidoColumna(s16 x)
{
    s16 yy;
    for (yy = ply; yy < ply + HB_ALTO - 1; yy += 8)
        if (solido(x, yy)) return TRUE;
    return solido(x, ply + HB_ALTO - 1);
}

static bool solidoFila(s16 y)
{
    return solido(plx + 1, y) || solido(plx + HB_ANCHO - 2, y);
}

static void moverX(void)
{
    plx += vx;

    if (vx > 0)
    {
        s16 d = plx + HB_ANCHO - 1;
        if (solidoColumna(d))
            plx = ((d >> 3) << 3) - HB_ANCHO;
    }
    else if (vx < 0)
    {
        if (solidoColumna(plx))
            plx = ((plx >> 3) + 1) << 3;
    }
}

static void moverY(void)
{
    if (!enSuelo)
    {
        vy += GRAVEDAD;
        if (vy > CAIDA_MAX) vy = CAIDA_MAX;
    }

    ply16 += vy;
    ply = ply16 >> 4;

    if (vy > 0)
    {
        s16 pie = ply + HB_ALTO - 1;
        if (solidoFila(pie))
        {
            ply = ((pie >> 3) << 3) - HB_ALTO;
            ply16 = ply << 4;
            vy = 0;
        }
    }
    else if (vy < 0)
    {
        if (solidoFila(ply))
        {
            ply = ((ply >> 3) + 1) << 3;
            ply16 = ply << 4;
            vy = 0;
        }
    }

    enSuelo = (vy >= 0) && solidoFila(ply + HB_ALTO);
    if (enSuelo) vy = 0;
}

static void reaparecer(void)
{
    plx = puntoControlX;
    ply = 60;
    ply16 = ply << 4;
    vx = 0;
    vy = 0;
    enSuelo = FALSE;
}

/* ------------------------------------------------------------------ */
/* HUD                                                                */
/* ------------------------------------------------------------------ */
static void hudActualizar(void)
{
    char buf[8];

    if (nivelActual == 3)
    {
        s16 pct = distancia / (DIST_META / 100);
        if (pct > 100) pct = 100;
        intToStr(pct, buf, 3);
        VDP_drawTextBG(WINDOW, buf, 18, 1);
    }
    else
    {
        intToStr(monedas, buf, 2);
        VDP_drawTextBG(WINDOW, buf, 2, 1);
    }

    intToStr(vidas, buf, 1);
    VDP_drawTextBG(WINDOW, buf, 10, 1);

    intToStr(tiempo, buf, 3);
    VDP_drawTextBG(WINDOW, buf, 31, 1);
}

static void hudCrear(void)
{
    VDP_setWindowHPos(FALSE, 0);
    VDP_setWindowVPos(FALSE, 2);
    VDP_clearTileMapRect(WINDOW, 0, 0, 40, 2);

    if (nivelActual == 3)
    {
        VDP_drawTextBG(WINDOW, "TAXI", 1, 0);
        VDP_drawTextBG(WINDOW, "DIST", 18, 0);
        VDP_drawTextBG(WINDOW, "%", 21, 1);
    }
    else
    {
        VDP_drawTextBG(WINDOW, seleccion == 0 ? NOMBRE_1 : NOMBRE_2, 1, 0);
        VDP_drawTextBG(WINDOW, "x", 1, 1);
    }
    VDP_drawTextBG(WINDOW, "LIVES", 9, 0);
    VDP_drawTextBG(WINDOW, "x", 9, 1);

    VDP_drawTextBG(WINDOW, "TIME", 31, 0);
    hudActualizar();
}

static void hudOcultar(void)
{
    VDP_setWindowVPos(FALSE, 0);
}

/* ------------------------------------------------------------------ */
/* MONEDAS                                                            */
/* ------------------------------------------------------------------ */
static void reiniciarMonedas(void)
{
    u8 i;
    u8 maxM = (nivelActual == 1) ? NUM_MONEDAS_1 : NUM_MONEDAS_2;

    monedas = 0;
    for (i = 0; i < MAX_MONEDAS; i++)
        monedaViva[i] = (i < maxM) ? 1 : 0;   /* se dibujan solas con el escenario */
}

static void recogerMonedas(void)
{
    u8 i;
    u8 maxM = (nivelActual == 1) ? NUM_MONEDAS_1 : NUM_MONEDAS_2;

    for (i = 0; i < maxM; i++)
    {
        s16 cx, cy;
        u16 mx, my;
        if (!monedaViva[i]) continue;

        mx = (nivelActual == 1) ? monedasPos1[i][0] : monedasPos2[i][0];
        cx = (s16)mx * 8;
        if (cx > plx + 40 || cx < plx - 24) continue;   /* solo las que estan cerca */

        my = (nivelActual == 1) ? monedasPos1[i][1] : monedasPos2[i][1];
        cy = (s16)my * 8;
        if (plx + HB_ANCHO - 2 > cx && plx + 2 < cx + 8 &&
            ply + HB_ALTO > cy && ply < cy + 16)
        {
            monedaViva[i] = 0;
            VDP_clearTileMapRect(BG_A, mx & (ANCHO_T - 1), my, 1, 2);
            if (monedas < 99) monedas++;
            hudActualizar();
        }
    }
}

/* ------------------------------------------------------------------ */
/* ENEMIGOS                                                           */
/* ------------------------------------------------------------------ */
/* Ciempies e insecto comparten una paleta propia (verde/naranja; los dos PNG llevan la misma).
   En el nivel 2 usan la linea de paleta que no ocupa el personaje elegido: Dexter usa PAL1,
   Noodles usa PAL3. */
static u16 paletaBichos(void)
{
    return (seleccion == 0) ? PAL3 : PAL1;
}

/* Los niveles tienen decenas de enemigos pero solo MAX_ENEMIGOS estan "activos" a la vez:
   cada uno se activa (con su sprite) cuando se acerca a la camara y se libera cuando queda
   lejos. Los que se derrotaron quedan marcados en enemigoMuerto hasta que se reinicia el nivel. */
#define ENEM_ACTIVAR_IZQ   64    /* px a la izquierda de la pantalla */
#define ENEM_ACTIVAR_DER   96    /* px a la derecha de la pantalla */
#define ENEM_SOLTAR       224    /* a esta distancia se libera el sprite */

static void gestionarEnemigos(void)
{
    u8 i, n, altas = 0;
    u8 total = (nivelActual == 1) ? NUM_ENEMIGOS_1 : NUM_ENEMIGOS_2;
    s16 cam = camDesdeX(plx);

    /* liberar los que murieron o quedaron lejos */
    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        Enemigo* e = &enemigos[i];
        if (e->idx == 255) continue;
        if (!e->vivo || e->x + (s16)anchoEnemigo[e->tipo] < cam - ENEM_SOLTAR || e->x > cam + PANTALLA_W + ENEM_SOLTAR)
        {
            if (e->spr) { SPR_releaseSprite(e->spr); e->spr = NULL; }
            e->vivo = 0;
            e->idx = 255;
        }
    }

    /* activar los que entran en la zona cercana */
    for (n = 0; n < total && altas < 2; n++)
    {
        u8 tipo, fil;
        u16 col;
        s16 ex;
        Enemigo* e;

        if (enemigoMuerto[n]) continue;
        if (((nivelActual == 1) ? enemigosInicio1[n][3] : enemigosInicio2[n][3]) > dificultad) continue;   /* no aparece en esta dificultad */
        for (i = 0; i < MAX_ENEMIGOS; i++)
            if (enemigos[i].idx == n) break;
        if (i < MAX_ENEMIGOS) continue;                       /* ya esta activo */

        col  = (nivelActual == 1) ? enemigosInicio1[n][0] : enemigosInicio2[n][0];
        fil  = (nivelActual == 1) ? enemigosInicio1[n][1] : enemigosInicio2[n][1];
        tipo = (nivelActual == 1) ? enemigosInicio1[n][2] : enemigosInicio2[n][2];
        ex = (s16)col * 8;
        if (ex + (s16)anchoEnemigo[tipo] < cam - ENEM_ACTIVAR_IZQ || ex > cam + PANTALLA_W + ENEM_ACTIVAR_DER) continue;

        for (i = 0; i < MAX_ENEMIGOS; i++)
            if (enemigos[i].idx == 255) break;
        if (i == MAX_ENEMIGOS) break;                         /* no hay casillero libre */

        e = &enemigos[i];
        e->spr = SPR_addSprite(defsEnemigo[tipo], 0, 0,
                               TILE_ATTR((tipo == TIPO_CIEMPIES || tipo == TIPO_INSECTO) ? paletaBichos() : PAL2, 0, FALSE, FALSE));
        if (!e->spr) continue;                                /* sin memoria de video: se intenta mas tarde */
        SPR_setVisibility(e->spr, HIDDEN);

        e->idx = n;
        e->tipo = tipo;
        e->x = ex;
        e->y = (s16)fil * 8 - alturaEnemigo[tipo];
        e->x0 = e->x;
        e->aux = n * 7;
        if (volarEnemigo[tipo])
        {
            e->y -= ALTURA_VUELO;
            e->base = e->y;   /* altura central del vuelo */
        }
        e->dir = -1;
        e->vivo = 1;
        e->frame = 0;
        e->tick = 0;
        altas++;
    }
}

static void resetEnemigos(void)
{
    u8 i;

    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (enemigos[i].spr)
        {
            SPR_releaseSprite(enemigos[i].spr);
            enemigos[i].spr = NULL;
        }
        enemigos[i].vivo = 0;
        enemigos[i].idx = 255;
    }
    memset(enemigoMuerto, 0, sizeof(enemigoMuerto));

    if (nivelActual == 3) return;
    for (i = 0; i < 5; i++)
        gestionarEnemigos();   /* cada llamada activa hasta 2: al empezar se activan todos los cercanos */
}

static void ocultarEnemigos(void)
{
    u8 i;
    for (i = 0; i < MAX_ENEMIGOS; i++)
        if (enemigos[i].spr) SPR_setVisibility(enemigos[i].spr, HIDDEN);
}

static void moverEnemigos(void)
{
    u8 i;

    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        Enemigo* e = &enemigos[i];
        s16 nx, frente, alto, ancho;
        if (!e->vivo) continue;

        if (volarEnemigo[e->tipo])
        {
            /* vuelo: patrulla en horizontal alrededor de su origen y sube y baja en onda */
            if ((frame & 1) == 0)
            {
                nx = e->x + e->dir;
                frente = (e->dir > 0) ? nx + anchoEnemigo[e->tipo] - 1 : nx;
                if (nx < e->x0 - RADIO_VUELO || nx > e->x0 + RADIO_VUELO ||
                    solido(frente, e->y + alturaEnemigo[e->tipo] / 2))
                    e->dir = -e->dir;
                else
                    e->x = nx;
            }
            e->aux++;
            e->y = e->base + ondaVuelo[(e->aux >> 1) & 31];
            continue;
        }

        if (movEnemigo[e->tipo] == 0) continue;
        if (movEnemigo[e->tipo] == 2 && (frame & 1)) continue;

        ancho = anchoEnemigo[e->tipo];
        alto = alturaEnemigo[e->tipo];
        nx = e->x + e->dir;
        frente = (e->dir > 0) ? nx + ancho - 1 : nx;
        if (solido(frente, e->y + alto / 2) || !solido(frente, e->y + alto))
            e->dir = -e->dir;
        else
            e->x = nx;
    }
}

/* ------------------------------------------------------------------ */
/* VIDAS Y GAME OVER                                                  */
/* ------------------------------------------------------------------ */
static void gameOver(void)
{
    u16 x, y;

    estado = ESTADO_GAMEOVER;
    limpiarPedidos();
    MUSICA_STOP();

    hudOcultar();
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    if (jugador) SPR_setVisibility(jugador, HIDDEN);
    ocultarEnemigos();
    if (nivelActual != 3) VDP_clearPlane(BG_A, TRUE);   /* el plano A tiene columnas de cualquier parte del nivel */

    for (y = 0; y < GAMEOVER_ALTO_T; y++)
        for (x = 0; x < GAMEOVER_ANCHO_T; x++)
            if (gameoverMapa[y][x])
                poner(GO_X + x, GO_Y + y, gameoverMapa[y][x]);

    VDP_drawText("START: play again", 11, 14);
    VDP_drawText("A/B/C: change character", 8, 16);
}

static s16 tiempoNivel(void)
{
    return (nivelActual == 3) ? TIEMPO_INICIAL : TIEMPO_NIVEL12;
}

static void morir(void)
{
    if (vidas > 0) vidas--;
    if (vidas == 0)
    {
        gameOver();
        return;
    }
    if (nivelActual == 3)
    {
        reaparecer3();
    }
    else
    {
        reaparecer();
        resetEnemigos();
        streamIniciar(camDesdeX(plx));   /* el plano se vuelve a armar alrededor del punto de control */
    }
    tiempo = tiempoNivel();
    contTiempo = 0;
    hudActualizar();
}

static void iniciarIntro(u8 n);   /* definida mas abajo */

/* Arranque real del nivel 1 (se llama al terminar la pantalla de intro) */
static void arrancarNivel1(void)
{
    puntoControlX = 16;
    tiempo = tiempoNivel();
    contTiempo = 0;
    animActual = 255;
    if (jugador) SPR_setVisibility(jugador, VISIBLE);
    crearNivel();
    reaparecer();
    reiniciarMonedas();   /* antes de dibujarEscenario: las monedas vivas se dibujan con el escenario */
    resetEnemigos();
    dibujarEscenario();
    hudCrear();
    limpiarPedidos();
    estado = ESTADO_JUEGO;

    MUSICA_STOP();
    MUSICA_PLAY(musicaNivel1);
}

/* Partida nueva (desde el menu) o reintento tras game over: vidas completas + intro */
static void nuevaPartida(void)
{
    vidas = vidasIniciales;
    iniciarIntro(nivelActual);
}

static void chocarEnemigos(void)
{
    u8 i;

    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        Enemigo* e = &enemigos[i];
        s16 ancho, alto, izq, der, arriba, abajo;
        if (!e->vivo) continue;

        ancho = anchoEnemigo[e->tipo];
        alto = alturaEnemigo[e->tipo];
        izq = e->x + 5;
        der = e->x + ancho - 5;
        abajo = e->y + alto;
        if (e->tipo == 2)
            arriba = (e->frame == 0) ? e->y + alto - 12 : e->y + 3;
        else
            arriba = e->y + 4;

        if (plx + HB_ANCHO - 3 > izq && plx + 3 < der &&
            ply + HB_ALTO > arriba && ply < abajo)
        {
            if (pisableEnemigo[e->tipo] && vy > 0 && ply + HB_ALTO - 1 < e->y + alto / 2 + 2)
            {
                e->vivo = 0;
                if (e->idx < MAX_LISTA_ENEM) enemigoMuerto[e->idx] = 1;
                if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                vy = REBOTE;
                enSuelo = FALSE;
            }
            else
            {
                morir();
                return;
            }
        }
    }
}

static void dibujarEnemigos(void)
{
    u8 i;

    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        Enemigo* e = &enemigos[i];
        s16 sx = e->x - camx;
        u8 duracion;
        if (!e->vivo || !e->spr) continue;

        e->tick++;
        duracion = (e->tipo == 2 && e->frame == 0) ? 60 : velFrameEnemigo[e->tipo];
        if (e->tick >= duracion)
        {
            e->tick = 0;
            e->frame++;
            if (e->frame >= framesEnemigo[e->tipo]) e->frame = 0;
            SPR_setAnimAndFrame(e->spr, 0, e->frame);
        }
        if (flipEnemigo[e->tipo]) SPR_setHFlip(e->spr, e->dir > 0);

        if (sx > -(s16)anchoEnemigo[e->tipo] && sx < PANTALLA_W)
        {
            SPR_setVisibility(e->spr, VISIBLE);
            SPR_setPosition(e->spr, sx, e->y);
        }
        else
            SPR_setVisibility(e->spr, HIDDEN);
    }
}

/* ------------------------------------------------------------------ */
/* NIVEL 3: CARRETERA (taxi)                                          */
/* ------------------------------------------------------------------ */

/* texto fijo en pantalla sobre el plano A que scrollea (col/fila de pantalla) */
static void textoRuta(const char* txt, u16 col, u16 fila)
{
    u16 base = ((distancia & 1023) >> 3) + col;
    char c[2];
    c[1] = 0;
    while (*txt)
    {
        c[0] = *txt++;
        VDP_drawText(c, base & 127, fila);
        base++;
    }
}

static void borrarTextoRuta(u16 n, u16 col, u16 fila)
{
    u16 base = ((distancia & 1023) >> 3) + col;
    while (n--)
    {
        VDP_clearTileMapRect(BG_A, base & 127, fila, 1, 1);
        base++;
    }
}

static void spawnObstaculos(void)
{
    while (sigObst < NUM_OBST_3 && (s16)obstaculos3[sigObst][0] <= distancia + SPAWN_ADELANTE)
    {
        u8 i, tipo;
        Enemigo* e = NULL;

        if (obstaculos3[sigObst][3] > dificultad) { sigObst++; continue; }   /* este no aparece en esta dificultad */

        for (i = 0; i < MAX_ENEMIGOS; i++)
            if (!enemigos[i].vivo) { e = &enemigos[i]; break; }
        if (!e) return;

        tipo = obstaculos3[sigObst][2];
        if (tipo == TIPO_CIEMPIES || tipo == TIPO_INSECTO)
            tipo = TIPO_SOMBRA;   /* en el nivel 3 no queda paleta libre para los bichos */
        e->spr = SPR_addSprite(defsEnemigo[tipo], 0, 0,
                               TILE_ATTR(tipo >= TIPO_SOMBRA ? PAL3 : PAL2, 0, FALSE, FALSE));
        if (e->spr)
        {
            SPR_setVisibility(e->spr, HIDDEN);
            e->tipo = tipo;
            e->x = obstaculos3[sigObst][0];
            e->base = carrilY[obstaculos3[sigObst][1]];
            e->y = e->base - alturaEnemigo[tipo];
            e->dir = -1;
            e->vivo = 1;
            e->frame = 0;
            e->tick = 0;
            e->aux = sigObst & 15;
        }
        sigObst++;
    }
}

static void moverEnemigos3(void)
{
    u8 i;
    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        Enemigo* e = &enemigos[i];
        if (!e->vivo) continue;

        e->x -= velCarretera[e->tipo];

        if (e->tipo == TIPO_SOMBRA)
        {
            /* la sombra persigue lentamente el carril del taxi (solo antes de pasarlo) */
            if ((frame % 6) == 0 && e->x > distancia + taxiX + 20)
            {
                if (taxiBase > e->base + 2) e->base++;
                else if (taxiBase < e->base - 2) e->base--;
            }
        }
        else if (e->tipo == TIPO_INSECTO)
        {
            /* el insecto zigzaguea cruzando la calle */
            s16 fase = (frame + e->aux * 9) % 128;
            s16 tri = (fase < 64) ? fase : 128 - fase;
            e->base = 194 + ((tri - 32) * 22) / 32;
        }
        if (e->base < CARRIL_MIN) e->base = CARRIL_MIN;
        if (e->base > CARRIL_MAX) e->base = CARRIL_MAX;
        e->y = e->base - alturaEnemigo[e->tipo];

        if (e->x - distancia < -48)
        {
            SPR_releaseSprite(e->spr);
            e->spr = NULL;
            e->vivo = 0;
        }
    }
}

static bool tocaTaxi(void)
{
    u8 i;
    s16 tx = distancia + taxiX;
    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        Enemigo* e = &enemigos[i];
        s16 d;
        if (!e->vivo) continue;
        if (e->x + 4 < tx + 66 && e->x + anchoEnemigo[e->tipo] - 4 > tx + 6)
        {
            d = taxiBase - e->base;
            if (d < 0) d = -d;
            if (d < BANDA_COLISION) return TRUE;
        }
    }
    return FALSE;
}

static void dibujarEnemigos3(void)
{
    u8 i;
    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        Enemigo* e = &enemigos[i];
        s16 sx;
        u8 duracion;
        if (!e->vivo || !e->spr) continue;

        e->tick++;
        duracion = (e->tipo == 2 && e->frame == 0) ? 60 : velFrameEnemigo[e->tipo];
        if (e->tick >= duracion)
        {
            e->tick = 0;
            e->frame++;
            if (e->frame >= framesEnemigo[e->tipo]) e->frame = 0;
            SPR_setAnimAndFrame(e->spr, 0, e->frame);
        }

        sx = e->x - distancia;
        if (sx > -(s16)anchoEnemigo[e->tipo] && sx < PANTALLA_W)
        {
            SPR_setVisibility(e->spr, VISIBLE);
            SPR_setPosition(e->spr, sx, e->y);
            SPR_setDepth(e->spr, -e->base);
        }
        else
            SPR_setVisibility(e->spr, HIDDEN);
    }
}

static void dibujarTaxi(void)
{
    SPR_setPosition(jugador, taxiX, taxiBase - TAXI_ALTO + ((frame >> 3) & 1));
    SPR_setDepth(jugador, -taxiBase);
    if (invul > 0 && ((frame >> 2) & 1))
        SPR_setVisibility(jugador, HIDDEN);
    else
        SPR_setVisibility(jugador, VISIBLE);
}

static void actualizarCarretera(void)
{
    VDP_setHorizontalScroll(BG_A, -(distancia & 1023));
    VDP_setHorizontalScroll(BG_B, -((distancia >> 1) & 1023));
    dibujarTaxi();
    dibujarEnemigos3();
}

static void reaparecer3(void)
{
    resetEnemigos();    /* en el nivel 3 solo libera los sprites */
    {
        u8 i;
        for (i = 0; i < MAX_ENEMIGOS; i++)
            if (enemigos[i].spr) { SPR_releaseSprite(enemigos[i].spr); enemigos[i].spr = NULL; }
    }
    distancia = distControl;
    velTaxi = VEL_TAXI_NORMAL;
    taxiX = 60;
    taxiBase = carrilY[1];
    invul = INVUL_FRAMES;
    if (metaDibujada) borrarMeta();

    sigObst = 0;
    while (sigObst < NUM_OBST_3 && (s16)obstaculos3[sigObst][0] <= distancia + 120) sigObst++;
    spawnObstaculos();
    actualizarCarretera();
}

static void prepararCarretera(void)
{
    distControl = 0;
    metaDibujada = 0;
    VDP_clearPlane(BG_A, TRUE);
    dibujarEscenario();
    tiempo = TIEMPO_INICIAL;
    contTiempo = 0;
    reaparecer3();      /* distancia = 0, taxi al centro, primeros enemigos */
    invul = 0;
    hudCrear();
    limpiarPedidos();
}

static void juegoCarretera(void)
{
    u16 botones = joyEstado;
    s16 objX;

    /* velocidad: DERECHA = turbo, IZQUIERDA = freno */
    if (botones & BUTTON_RIGHT)     velTaxi = VEL_TAXI_TURBO;
    else if (botones & BUTTON_LEFT) velTaxi = VEL_TAXI_FRENO;
    else                            velTaxi = VEL_TAXI_NORMAL;

    /* ARRIBA / ABAJO = cambiar de carril */
    if (botones & BUTTON_UP)   taxiBase -= 2;
    if (botones & BUTTON_DOWN) taxiBase += 2;
    if (taxiBase < CARRIL_MIN) taxiBase = CARRIL_MIN;
    if (taxiBase > CARRIL_MAX) taxiBase = CARRIL_MAX;

    objX = 24 + velTaxi * 24;
    if (taxiX < objX) taxiX += 2;
    else if (taxiX > objX) taxiX -= 2;

    distancia += velTaxi;
    spawnObstaculos();
    moverEnemigos3();

    if (invul > 0) invul--;
    else if (tocaTaxi())
    {
        morir();
        return;
    }

    contTiempo++;
    if (contTiempo >= 60)
    {
        contTiempo = 0;
        tiempo--;
        if (tiempo <= 0)
        {
            morir();
            return;
        }
    }
    if ((frame & 7) == 0) hudActualizar();

    if (distancia >= DIST_CONTROL_1 && distControl < DIST_CONTROL_1) distControl = DIST_CONTROL_1;
    if (distancia >= DIST_CONTROL_2 && distControl < DIST_CONTROL_2) distControl = DIST_CONTROL_2;

    if (!metaDibujada && distancia + PANTALLA_W + 16 >= DIST_META) dibujarMeta();

    actualizarCarretera();

    if (distancia + taxiX + 40 >= DIST_META)
    {
        invul = 0;
        SPR_setVisibility(jugador, VISIBLE);
        mostrarFinal();
        limpiarPedidos();
        timerTransicion = 180;
        estado = ESTADO_FIN;
    }
}

/* ------------------------------------------------------------------ */
/* CONTROLES                                                          */
/* ------------------------------------------------------------------ */
static void leerControles(void)
{
    u16 botones = joyEstado;

    vx = 0;
    if (botones & BUTTON_RIGHT)       { vx =  VEL_X; mirandoIzq = FALSE; }
    else if (botones & BUTTON_LEFT) { vx = -VEL_X; mirandoIzq = TRUE;  }

    if (saltoPedido)
    {
        saltoPedido = 0;
        if (enSuelo)
        {
            vy = VEL_SALTO;
            enSuelo = FALSE;
        }
    }
    if (!(botones & BOTON_SALTO) && vy < CORTE_SALTO)
        vy = CORTE_SALTO;
}

/* ------------------------------------------------------------------ */
/* TITULO, MENU, PAUSA, FINAL Y CREDITOS                              */
/* ------------------------------------------------------------------ */
static void dibujarTitulo(void)
{
    u16 x, y;
    for (y = 0; y < TITULO_ALTO_T; y++)
        for (x = 0; x < TITULO_ANCHO_T; x++)
            if (tituloMapa[y][x])
                poner(TIT_X + x, TIT_Y + y, tituloMapa[y][x]);
}

static void borrarTitulo(void)
{
    VDP_clearTileMapRect(BG_A, TIT_X, TIT_Y, TITULO_ANCHO_T, TITULO_ALTO_T);
    VDP_clearTileMapRect(BG_A, 12, 14, 18, 3);
}

/* menu del titulo: START GAME / OPTIONS (con el cursor ">") */
static u8 itemTitulo = 0;

static void dibujarMenuTitulo(void)
{
    VDP_clearTileMapRect(BG_A, 12, 14, 18, 3);
    VDP_drawText("START GAME", 15, 14);
    VDP_drawText("OPTIONS", 15, 16);
    VDP_drawText(">", 13, 14 + itemTitulo * 2);
}

static void dibujarNombres(void)
{
    VDP_drawText(seleccion == 0 ? "> " NOMBRE_1 " <" : "  " NOMBRE_1 "  ", 7, 19);
    VDP_drawText(seleccion == 1 ? "> " NOMBRE_2 " <" : "  " NOMBRE_2 "  ", 23, 19);
}

static void animarMenu(void)
{
    SPR_setAnim(menuSpr[0], seleccion == 0 ? 1 : 0);
    SPR_setAnim(menuSpr[1], seleccion == 1 ? 1 : 0);
}

static void entrarMenu(void)
{
    borrarTitulo();
    limpiarPedidos();
    MUSICA_STOP();

    nivelActual = 1;

    PAL_setPalette(PAL0, paletaCiudad, CPU);
    PAL_setPalette(PAL1, defsPersonaje[0]->palette->data, CPU);   /* el nivel 3 las pisa con las del taxi */
    PAL_setPalette(PAL3, defsPersonaje[1]->palette->data, CPU);
    PAL_setPalette(PAL2, sprEnemigo.palette->data, CPU);   /* enemigos del nivel 1 */
    VDP_loadTileData(tilesCiudad, TILE_BASE, NUM_TILES_CIUDAD, CPU);

    camx = 0;
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    crearNivel();
    dibujarEscenario();

    if (jugador)
    {
        SPR_releaseSprite(jugador);
        jugador = NULL;
    }
    ocultarEnemigos();

    VDP_drawText("SELECT PLAYER", 13, 6);

    menuSpr[0] = SPR_addSprite(&sprDexter,  80, 168, TILE_ATTR(PAL1, 0, FALSE, FALSE));
    menuSpr[1] = SPR_addSprite(&sprNoodles, 208, 168, TILE_ATTR(PAL3, 0, FALSE, FALSE));
    animarMenu();
    dibujarNombres();

    estado = ESTADO_MENU;
}

static void volverAlMenu(void)
{
    hudOcultar();
    ocultarEnemigos();

    VDP_clearTileMapRect(BG_A, COL_PANT_MAX + 8, 8, 24, 12);
    VDP_clearTileMapRect(BG_A, GO_X, GO_Y, GAMEOVER_ANCHO_T, GAMEOVER_ALTO_T);
    VDP_clearTileMapRect(BG_A, 8, 16, 24, 1);

    if (jugador)
    {
        SPR_releaseSprite(jugador);
        jugador = NULL;
    }

    entrarMenu();
}

static void iniciarJuego(void)
{
    jugador = menuSpr[seleccion];
    SPR_releaseSprite(menuSpr[1 - seleccion]);

    VDP_clearTileMapRect(BG_A, 11, 6, 18, 1);
    VDP_clearTileMapRect(BG_A, 5, 8, 30, 1);
    VDP_clearTileMapRect(BG_A, 7, 19, 11, 1);
    VDP_clearTileMapRect(BG_A, 23, 19, 11, 1);

    nuevaPartida();
}

static void pasarSiguienteNivel(void)
{
    nivelActual = 2;
    puntoControlX = 16;
    tiempo = tiempoNivel();
    contTiempo = 0;

    PAL_setPalette(PAL0, paletaSuburbio, CPU);
    PAL_setPalette(PAL2, sprSombra.palette->data, CPU);    /* sombra del nivel 2 */
    PAL_setPalette(paletaBichos(), sprCiempies.palette->data, CPU);   /* ciempies e insecto (misma paleta) */
    VDP_loadTileData(tilesSuburbio, TILE_BASE, NUM_TILES_SUBURBIO, CPU);

    crearNivel();
    reaparecer();
    reiniciarMonedas();   /* antes de dibujarEscenario: las monedas vivas se dibujan con el escenario */
    resetEnemigos();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    dibujarEscenario();
    hudCrear();

    MUSICA_STOP();
    MUSICA_PLAY(musicaNivel2);

    estado = ESTADO_JUEGO;
}

static void pasarNivel3(void)
{
    nivelActual = 3;

    PAL_setPalette(PAL0, paletaCarretera, CPU);
    PAL_setPalette(PAL1, sprTaxi.palette->data, CPU);
    PAL_setPalette(PAL2, sprEnemigo.palette->data, CPU);   /* enemigos del nivel 1 */
    PAL_setPalette(PAL3, sprSombra.palette->data, CPU);    /* enemigos del nivel 2 */
    VDP_loadTileData(tilesCarretera, TILE_BASE, NUM_TILES_CARRETERA, CPU);

    if (jugador)
    {
        SPR_releaseSprite(jugador);
        jugador = NULL;
    }
    jugador = SPR_addSprite(&sprTaxi, 60, 150, TILE_ATTR(PAL1, 0, FALSE, FALSE));

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    prepararCarretera();

    MUSICA_STOP();
    MUSICA_PLAY(MUSICA_NIVEL3);

    estado = ESTADO_JUEGO;
}

/* texto en el plano A que scrollea (niveles 1 y 2): `col` es la columna del nivel y el plano
   da la vuelta cada 128 columnas, asi que se dibuja letra por letra con ese ajuste */
static void textoPlano(const char* txt, u16 col, u16 fila)
{
    char c[2];
    c[1] = 0;
    while (*txt)
    {
        c[0] = *txt++;
        VDP_drawText(c, col & (ANCHO_T - 1), fila);
        col++;
    }
}

static void mostrarPausa(void)
{
    if (nivelActual == 3)
    {
        textoRuta("PAUSE", 17, 9);
    }
    else
    {
        textoPlano("PAUSE", (camx >> 3) + 17, 12);
    }
    MUSICA_PAUSE();
}

static void borrarPausa(void)
{
    if (nivelActual == 3)
    {
        borrarTextoRuta(5, 17, 9);
    }
    else
    {
        u16 posX = (camx >> 3) + 17;
        u8 k;
        for (k = 0; k < 5; k++)
            VDP_clearTileMapRect(BG_A, (posX + k) & (ANCHO_T - 1), 12, 1, 1);
    }
    MUSICA_RESUME();
}

static void mostrarFinal(void)
{
    char buf[20];

    hudOcultar();
    ocultarEnemigos();

    strcpy(buf, "LIVES LEFT: ");
    intToStr(vidas, buf + strlen(buf), 1);
    textoRuta(buf, 13, 9);

    strcpy(buf, "TIME LEFT: ");
    intToStr(tiempo, buf + strlen(buf), 3);
    textoRuta(buf, 13, 10);
}

static void mostrarCreditos(void)
{
    hudOcultar();
    ocultarEnemigos();
    if (jugador) SPR_setVisibility(jugador, HIDDEN);

    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    VDP_drawText("--- CREDITS ---", 12, 3);

    VDP_drawText("GAME DESIGN", 14, 6);
    VDP_drawText("Ramon Urchipia", 13, 8);

    VDP_drawText("PROGRAMMING", 14, 10);
    VDP_drawText("Ramon Urchipia", 13, 12);

    VDP_drawText("GRAPHICS & ART", 13, 14);
    VDP_drawText("Ramon Urchipia", 13, 16);

    VDP_drawText("MUSIC", 17, 18);
    VDP_drawText("The Offspring", 13, 20);

    VDP_drawText("THANKS FOR PLAYING!", 10, 24);

    limpiarPedidos();
    timerTransicion = 300;
    estado = ESTADO_CREDITOS;
}

/* ------------------------------------------------------------------ */
/* PANTALLAS DE INTRO Y RESUMEN DE NIVEL                              */
/* ------------------------------------------------------------------ */
#define INTRO_FRAMES    150
#define RESUMEN_FRAMES  240
#define MAX_VIDAS_TOPE  9      /* el HUD muestra las vidas con 1 digito */

static const char* const nombresNivel[3] = { "THE CITY", "THE SUBURBS", "THE HIGHWAY" };

static u8  nivelIntro = 1;
static u16 timerPantalla = 0;

static void textoCentrado(const char* txt, u16 fila)
{
    VDP_drawText(txt, (40 - (u16)strlen(txt)) / 2, fila);
}

/* deja la pantalla en negro y sin HUD, sprites ni musica */
static void pantallaNegra(void)
{
    hudOcultar();
    ocultarEnemigos();
    if (jugador) SPR_setVisibility(jugador, HIDDEN);
    MUSICA_STOP();
    limpiarPedidos();

    camx = 0;
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    PAL_setColor(16, 0x000);        /* color 0 de PAL1 (transparente en sprites) => fondo negro */
    VDP_setBackgroundColor(16);
}

static void dibujarLineaVidas(u16 fila)
{
    char buf[16];
    strcpy(buf, "LIVES x ");
    intToStr(vidas, buf + strlen(buf), 1);
    textoCentrado(buf, fila);
}

static void iniciarIntro(u8 n)
{
    char buf[16];

    nivelIntro = n;
    pantallaNegra();

    strcpy(buf, "LEVEL ");
    intToStr(n, buf + strlen(buf), 1);
    textoCentrado(buf, 10);
    textoCentrado(nombresNivel[n - 1], 12);
    dibujarLineaVidas(16);

    timerPantalla = INTRO_FRAMES;
    estado = ESTADO_INTRO;
}

/* termina la intro y arranca el nivel de verdad */
static void comenzarNivel(u8 n)
{
    VDP_setBackgroundColor(4);
    limpiarPedidos();

    if (n == 1)
    {
        arrancarNivel1();
    }
    else if (n == 2)
    {
        if (jugador) SPR_setVisibility(jugador, VISIBLE);
        pasarSiguienteNivel();
    }
    else
    {
        pasarNivel3();
    }
}

/* al llegar a la meta de los niveles 1 y 2: monedas juntadas (y vida extra si estan todas) */
static void mostrarResumen(void)
{
    char buf[24];
    u8 total = (nivelActual == 1) ? NUM_MONEDAS_1 : NUM_MONEDAS_2;

    pantallaNegra();

    strcpy(buf, "LEVEL ");
    intToStr(nivelActual, buf + strlen(buf), 1);
    strcat(buf, " CLEAR!");
    textoCentrado(buf, 8);

    strcpy(buf, "COINS: ");
    intToStr(monedas, buf + strlen(buf), 1);
    strcat(buf, "/");
    intToStr(total, buf + strlen(buf), 1);
    textoCentrado(buf, 12);

    timerPantalla = RESUMEN_FRAMES;
    estado = ESTADO_RESUMEN;
}

/* ------------------------------------------------------------------ */
/* MENU DE OPCIONES (se entra desde el titulo)                        */
/* ------------------------------------------------------------------ */
static const char* const nombreDificultad[3] = { "< EASY   >", "< NORMAL >", "< HARD   >" };

static u8 itemOpcion = 0;   /* 0 = dificultad, 1 = vidas */

static void dibujarOpciones(void)
{
    char buf[8];

    VDP_clearTileMapRect(BG_A, 0, 12, 40, 7);
    VDP_drawText(itemOpcion == 0 ? ">" : " ", 7, 12);
    VDP_drawText("DIFFICULTY", 9, 12);
    VDP_drawText(nombreDificultad[dificultad], 22, 12);

    VDP_drawText(itemOpcion == 1 ? ">" : " ", 7, 17);
    VDP_drawText("LIVES", 9, 17);
    strcpy(buf, "< ");
    intToStr(vidasIniciales, buf + strlen(buf), 1);
    strcat(buf, " >");
    VDP_drawText(buf, 22, 17);
}

static void entrarOpciones(void)
{
    pantallaNegra();
    itemOpcion = 0;
    textoCentrado("OPTIONS", 7);
    dibujarOpciones();
    textoCentrado("START: BACK TO MENU", 23);
    estado = ESTADO_OPCIONES;
}

/* vuelve a armar la pantalla de titulo (el fondo es el principio del nivel 1) */
static void volverATitulo(void)
{
    limpiarPedidos();
    VDP_setBackgroundColor(4);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    crearNivel();
    dibujarEscenario();
    dibujarTitulo();
    dibujarMenuTitulo();
    estado = ESTADO_TITULO;
}

/* un segundo despues: bonus (si corresponde) y vidas */
static void revelarBonusResumen(void)
{
    u8 total = (nivelActual == 1) ? NUM_MONEDAS_1 : NUM_MONEDAS_2;

    if (monedas >= total)
    {
        textoCentrado("ALL COINS!  +1 LIFE", 14);
        if (vidas < MAX_VIDAS_TOPE) vidas++;
    }
    dibujarLineaVidas(17);
}

/* ------------------------------------------------------------------ */
/* ANIMACION + CAMARA                                                 */
/* ------------------------------------------------------------------ */
static void actualizarSprite(void)
{
    u8 anim;
    if (!enSuelo)       anim = (vy < 0) ? ANIM_SALTO : ANIM_CAIDA;
    else if (vx != 0)   anim = ANIM_CORRER;
    else                anim = ANIM_QUIETO;

    if (anim != animActual)
    {
        animActual = anim;
        frameAnim = 0;
        tickAnim = 0;
        SPR_setAnimAndFrame(jugador, anim, 0);
    }
    else if (numFramesAnim[anim] > 1)
    {
        tickAnim++;
        if (tickAnim >= velAnim[anim])
        {
            tickAnim = 0;
            frameAnim++;
            if (frameAnim >= numFramesAnim[anim]) frameAnim = 0;
            SPR_setAnimAndFrame(jugador, anim, frameAnim);
        }
    }
    SPR_setHFlip(jugador, mirandoIzq);

    camx = camDesdeX(plx);
    streamAvanzar(camx);   /* dibuja las columnas del nivel que estan por entrar en pantalla */

    VDP_setHorizontalScroll(BG_A, -camx);
    VDP_setHorizontalScroll(BG_B, -(camx >> 1));

    SPR_setPosition(jugador, plx - camx - SPR_OFF_X, ply - SPR_OFF_Y);
    dibujarEnemigos();
}

/* ------------------------------------------------------------------ */
/* PANTALLA DE INICIO "SEGA" (brillo en las letras)                   */
/* ------------------------------------------------------------------ */
/* El logo se dibuja UNA vez con colores indexados: 1 = borde blanco y 2..15 = bandas
   diagonales del relleno. El brillo no redibuja nada: en cada cuadro se recalculan los
   colores de la paleta, y una franja clara va pasando de banda en banda (palette cycling). */
#define SEGA_F_ENTRADA   20     /* fundido desde negro */
#define SEGA_F_ESPERA    10
#define SEGA_F_BARRIDO   70     /* la franja de brillo cruza el logo */
#define SEGA_F_FIN       50     /* queda quieto */
#define SEGA_F_SALIDA    24     /* fundido a negro */

static const u8 sega_tonoBanda[SEGA_NUM_BANDAS] = { 1, 1, 0, 1, 2, 1, 1, 0, 1, 2, 1, 1, 0, 1 };
static const u8 sega_tonos[3][3] = { { 0, 0, 170 }, { 0, 70, 255 }, { 20, 140, 255 } };   /* oscuro, medio, claro */
static const u8 sega_brillo[3]   = { 190, 250, 255 };

static u16 sega_color(u16 r, u16 g, u16 b)   /* r,g,b en 0..255 -> color de la Genesis */
{
    return (u16)(((b >> 5) << 9) | ((g >> 5) << 5) | ((r >> 5) << 1));
}

/* fade: 0..256 (brillo general), pos: posicion de la franja en 1/16 de banda */
static void sega_paleta(u16 fade, s16 pos)
{
    u16 pal[16];
    u8 i, k;

    pal[0] = 0;
    pal[1] = sega_color(255 * fade >> 8, 255 * fade >> 8, 255 * fade >> 8);

    for (i = 0; i < SEGA_NUM_BANDAS; i++)
    {
        s16 d = (s16)i * 16 - pos;
        u16 h, c[3];
        if (d < 0) d = -d;
        h = (d >= 40) ? 0 : (u16)(256 - d * 256 / 40);   /* franja de ~5 bandas de ancho */
        h = (h * h) >> 8;                                /* borde suave */
        for (k = 0; k < 3; k++)
        {
            u16 t = sega_tonos[sega_tonoBanda[i]][k];
            u16 v = t + (((s16)sega_brillo[k] - (s16)t) * (s16)h >> 8);
            c[k] = v * fade >> 8;
        }
        pal[2 + i] = sega_color(c[0], c[1], c[2]);
    }
    PAL_setColors(0, pal, 16, CPU);
}

static void pantallaSega(void)
{
    u16 f = 0;
    const u16 total = SEGA_F_ENTRADA + SEGA_F_ESPERA + SEGA_F_BARRIDO + SEGA_F_FIN + SEGA_F_SALIDA;

    sega_paleta(0, -64);                 /* arranca en negro */
    VDP_setBackgroundColor(0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_loadTileData((const u32*)tilesSega, TILE_BASE, SEGA_NUM_TILES, CPU);   /* despues lo pisan los tiles del nivel */
    VDP_fillTileMapRectInc(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_BASE),
                           (40 - SEGA_ANCHO_T) / 2, 11, SEGA_ANCHO_T, SEGA_ALTO_T);

    limpiarPedidos();
    while (f < total && !startPedido)
    {
        u16 fade = 256;
        s16 pos = -64;                   /* franja fuera del logo (izquierda) */

        if (f < SEGA_F_ENTRADA)
            fade = f * 256 / SEGA_F_ENTRADA;
        else if (f >= total - SEGA_F_SALIDA)
            fade = (total - f) * 256 / SEGA_F_SALIDA;

        if (f >= SEGA_F_ENTRADA + SEGA_F_ESPERA && f < SEGA_F_ENTRADA + SEGA_F_ESPERA + SEGA_F_BARRIDO)
        {
            /* de antes del primer a despues del ultimo band */
            pos = -48 + (s16)((u32)(f - SEGA_F_ENTRADA - SEGA_F_ESPERA) * (SEGA_NUM_BANDAS * 16 + 96) / SEGA_F_BARRIDO);
        }
        else if (f >= SEGA_F_ENTRADA + SEGA_F_ESPERA + SEGA_F_BARRIDO)
            pos = SEGA_NUM_BANDAS * 16 + 64;   /* ya paso: sin brillo */

        sega_paleta(fade, pos);
        SYS_doVBlankProcess();
        f++;
    }

    /* dejar todo limpio para lo que sigue */
    VDP_clearPlane(BG_A, TRUE);
    sega_paleta(0, -64);
    limpiarPedidos();
}

/* ------------------------------------------------------------------ */
/* PANTALLA "RELAX" (justo despues del logo SEGA)                     */
/* ------------------------------------------------------------------ */
/* Imagen en BG_B (PAL0 = fondo, PAL1 = lo que se ve en la tele) y el texto en BG_A (PAL2),
   que se escribe letra por letra. A/B/C completa la pagina o pasa a la siguiente; START
   se saltea toda la pantalla. */
#define RELAX_F_FUNDIDO   20    /* fundido de entrada y de salida */
#define RELAX_F_PAGINA    100   /* pausa con la pagina completa (cuadros, 60 = 1 seg) */
#define RELAX_LETRAS      1     /* letras que aparecen cada vez */
#define RELAX_F_LETRA     2     /* cuadros entre letra y letra */
#define RELAX_FILA_TEXTO  23
#define RELAX_NUM_PAG     4

typedef struct { u8 n; const char* l[4]; } PaginaRelax;

static const PaginaRelax relaxPaginas[RELAX_NUM_PAG] =
{
    { 4, { "Ah, it's time to relax", "You know what that means", "A glass of wine,", "your favorite easy chair" } },
    { 2, { "And of course, this game", "Playing on your Sega Genesis", "", "" } },
    { 4, { "So, go on, and indulge yourself", "That's right, kick off your shoes", "Put your feet up", "Lean back and just enjoy the stages" } },
    { 2, { "After all, videogames soothes even", "the savage beast", "", "" } }
};

static u16 relaxColor(u16 c, u16 fade)      /* fade 0..256 */
{
    u16 r = (u16)((((c >> 1) & 7) * fade) >> 8);
    u16 g = (u16)((((c >> 5) & 7) * fade) >> 8);
    u16 b = (u16)((((c >> 9) & 7) * fade) >> 8);
    return (u16)((b << 9) | (g << 5) | (r << 1));
}

static void relaxPaleta(u16 fade)
{
    u16 pal[16];
    u8 i;

    for (i = 0; i < 16; i++) pal[i] = relaxColor(paletaIntroFondo[i], fade);
    PAL_setColors(0, pal, 16, CPU);
    for (i = 0; i < 16; i++) pal[i] = relaxColor(paletaIntroTele[i], fade);
    PAL_setColors(16, pal, 16, CPU);
    pal[0] = 0;                                              /* PAL2: fondo negro y letras crema */
    for (i = 1; i < 16; i++) pal[i] = relaxColor(0x0EEE, fade);
    PAL_setColors(32, pal, 16, CPU);
}

/* dibuja las primeras 'chars' letras de la pagina, linea por linea y centradas */
static void relaxDibujarPagina(const PaginaRelax* p, u16 chars)
{
    char buf[44];
    u8 i;

    for (i = 0; i < p->n && chars > 0; i++)
    {
        u16 len = (u16)strlen(p->l[i]);
        u16 n = (chars < len) ? chars : len;
        memcpy(buf, p->l[i], n);
        buf[n] = 0;
        VDP_drawText(buf, (40 - len) / 2, RELAX_FILA_TEXTO + i);
        chars -= n;
    }
}

static void pantallaRelax(void)
{
    u16 f, x, y;
    u8 pag;

    relaxPaleta(0);
    VDP_setBackgroundColor(32);          /* indice 0 de PAL2 = negro */
    VDP_setTextPalette(PAL2);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    VDP_loadTileData(tilesIntro, TILE_USER_INDEX, INTRO_NUM_TILES, CPU);   /* despues lo pisa SPR_init */
    for (y = 0; y < INTRO_ALTO_T; y++)
    {
        for (x = 0; x < INTRO_ANCHO_T; x++)
        {
            u16 m = mapaIntro[y * INTRO_ANCHO_T + x];
            VDP_setTileMapXY(BG_B,
                             TILE_ATTR_FULL((m & 0x1000) ? PAL1 : PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX + (m & 0x07FF)),
                             (40 - INTRO_ANCHO_T) / 2 + x, y);
        }
    }

    limpiarPedidos();
    for (f = 0; f <= RELAX_F_FUNDIDO; f++)
    {
        relaxPaleta(f * 256 / RELAX_F_FUNDIDO);
        SYS_doVBlankProcess();
    }

    for (pag = 0; pag < RELAX_NUM_PAG && !startPedido; pag++)
    {
        const PaginaRelax* p = &relaxPaginas[pag];
        u16 total = 0, chars = 0, dibujado = 0xFFFF, espera = 0, sub = 0;
        u8 i;

        for (i = 0; i < p->n; i++) total += (u16)strlen(p->l[i]);
        VDP_clearTileMapRect(BG_A, 0, RELAX_FILA_TEXTO, 40, 5);

        while (!startPedido)
        {
            if (saltoPedido)
            {
                saltoPedido = 0;
                if (chars < total) chars = total;      /* completa la pagina */
                else break;                            /* ya estaba completa: siguiente */
            }
            else if (chars < total)
            {
                if (++sub >= RELAX_F_LETRA)
                {
                    sub = 0;
                    chars += RELAX_LETRAS;
                    if (chars > total) chars = total;
                }
            }
            else if (++espera >= RELAX_F_PAGINA)
                break;

            if (chars != dibujado)
            {
                relaxDibujarPagina(p, chars);
                dibujado = chars;
            }
            SYS_doVBlankProcess();
        }
    }

    for (f = 0; f <= RELAX_F_FUNDIDO; f++)
    {
        relaxPaleta((RELAX_F_FUNDIDO - f) * 256 / RELAX_F_FUNDIDO);
        SYS_doVBlankProcess();
    }

    /* dejar todo limpio para lo que sigue */
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    relaxPaleta(0);

    /* esperar a que se suelte START: si sigue apretado al llegar al titulo, el START del
       skip se cuenta de nuevo y entra al menu antes de que el titulo termine de armarse */
    while (joyEstado & (BUTTON_START | BOTON_SALTO))
        SYS_doVBlankProcess();
    limpiarPedidos();
}

/* ------------------------------------------------------------------ */
/* PANTALLA "CONGRATULATIONS!" (al completar el nivel 3)               */
/* ------------------------------------------------------------------ */
/* Imagen de 34x28 tiles en BG_B con las 4 paletas (PAL0..PAL3), centrada (24 px de borde negro a
   cada lado). Los dos guitarristas rasguean: la mano de cada uno es una zona de tiles que se vuelve
   a cargar en VRAM con 4 cuadros distintos. Despues de 2 segundos, A/B/C/START la saltean.
   La imagen y la animacion salen de congrats.h (generado con gen_congrats.py). */
#define CONG_COL0        ((40 - CONG_ANCHO_T) / 2)
#define CONG_F_FUNDIDO   24     /* fundido de entrada y de salida */
#define CONG_F_MIN       120    /* hasta aca los botones no la saltean */
#define CONG_F_TOTAL     720    /* si no se aprieta nada dura 12 segundos */
#define CONG_VEL_ANIM    6      /* cuadros de video por cada cuadro de la animacion */

static const u32* const congAnim[CONG_NUM_REG] = { (const u32*)congAnimR0, (const u32*)congAnimR1 };
static u8 congPaso = 1;         /* cuadro actual de la animacion (1 = mano en reposo) */
static u8 congCuenta = 0;

/* carga una paleta apagada hacia negro: fade 0..256 (usa relaxColor, de la pantalla anterior) */
static void congPaleta(u16 idx, const u16* pal, u16 fade)
{
    u16 tmp[16];
    u8 i;

    for (i = 0; i < 16; i++) tmp[i] = relaxColor(pal[i], fade);
    PAL_setColors(idx, tmp, 16, CPU);
}

static void congPaletas(u16 fade)
{
    u8 i;

    for (i = 0; i < CONG_NUM_PAL; i++) congPaleta(i * 16, paletaCongrats[i], fade);
}

/* funde a negro lo que se ve del nivel 3 (sus 4 paletas) */
static void congFundirNivel(u16 fade)
{
    congPaleta(0,  paletaCarretera,          fade);
    congPaleta(16, sprTaxi.palette->data,    fade);
    congPaleta(32, sprEnemigo.palette->data, fade);
    congPaleta(48, sprSombra.palette->data,  fade);
}

/* recarga en VRAM los tiles de las dos manos con el cuadro 'paso' (0..3) */
static void congAnimar(u8 paso)
{
    u8 r;

    for (r = 0; r < CONG_NUM_REG; r++)
    {
        u16 n = (u16)congRegW[r] * congRegH[r];
        VDP_loadTileData(congAnim[r] + (u16)paso * n * 8, TILE_USER_INDEX + congRegBase[r], n, CPU);
    }
}

static void congTick(void)
{
    if (++congCuenta >= CONG_VEL_ANIM)
    {
        congCuenta = 0;
        congPaso = (congPaso + 1) & 3;
        congAnimar(congPaso);
    }
}

static void pantallaCongrats(void)
{
    u16 f, x, y;

    limpiarPedidos();

    /* la pantalla del nivel se funde a negro */
    for (f = 0; f <= CONG_F_FUNDIDO; f++)
    {
        congFundirNivel((CONG_F_FUNDIDO - f) * 256 / CONG_F_FUNDIDO);
        SYS_doVBlankProcess();
    }

    /* sin HUD ni sprites (despues la imagen pisa la VRAM donde estaban sus tiles) */
    hudOcultar();
    ocultarEnemigos();
    if (jugador) SPR_setVisibility(jugador, HIDDEN);
    SPR_update();
    SYS_doVBlankProcess();

    congPaletas(0);
    VDP_setBackgroundColor(0);           /* indice 0 de PAL0 = negro */
    camx = 0;
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    VDP_loadTileData(tilesCongrats, TILE_USER_INDEX, CONG_NUM_TILES, CPU);
    congPaso = 1;
    congCuenta = 0;
    congAnimar(congPaso);
    for (y = 0; y < CONG_ALTO_T; y++)
    {
        for (x = 0; x < CONG_ANCHO_T; x++)
        {
            u16 m = mapaCongrats[y * CONG_ANCHO_T + x];
            VDP_setTileMapXY(BG_B,
                             TILE_ATTR_FULL((m >> 13) & 3, FALSE, FALSE, FALSE, TILE_USER_INDEX + (m & 0x1FFF)),
                             CONG_COL0 + x, y);
        }
    }

    limpiarPedidos();
    for (f = 0; f <= CONG_F_FUNDIDO; f++)
    {
        congPaletas(f * 256 / CONG_F_FUNDIDO);
        congTick();
        SYS_doVBlankProcess();
    }

    for (f = 0; f < CONG_F_TOTAL; f++)
    {
        if (f >= CONG_F_MIN && (startPedido || saltoPedido)) break;
        congTick();
        SYS_doVBlankProcess();
    }

    for (f = 0; f <= CONG_F_FUNDIDO; f++)
    {
        congPaletas((CONG_F_FUNDIDO - f) * 256 / CONG_F_FUNDIDO);
        congTick();
        SYS_doVBlankProcess();
    }

    /* todo como lo dejaba el nivel 3, para que sigan los creditos */
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, paletaCarretera, CPU);
    PAL_setPalette(PAL1, sprTaxi.palette->data, CPU);
    PAL_setPalette(PAL2, sprEnemigo.palette->data, CPU);
    PAL_setPalette(PAL3, sprSombra.palette->data, CPU);
    VDP_setBackgroundColor(4);
    limpiarPedidos();
}

/* ------------------------------------------------------------------ */
/* PANTALLA DE AVISO (disclaimer), justo despues del logo SEGA         */
/* ------------------------------------------------------------------ */
#define DISC_F_FUNDIDO   20     /* fundido de entrada y de salida */
#define DISC_F_PAUSA     420    /* tiempo con el texto completo (60 = 1 seg) */
#define DISC_FILA        3      /* fila donde empieza el texto (sube para dejar lugar a la foto) */
#define DISC_NUM_LINEAS  13
#define DISC_FOTO_FILA   17     /* fila donde empieza la foto, justo debajo de la ultima linea (7x7 tiles) */

static const char* const discLineas[DISC_NUM_LINEAS] =
{
    "DISCLAIMER",
    "",
    "This game was developed by",
    "Ramon Urchipia.",
    "",
    "Made for educational purposes only,",
    "as a tribute to my favorite band",
    "and my favorite console.",
    "",
    "This is a non-commercial project.",
    "Its commercialization is prohibited.",
    "",
    "contact me here! urchi_87@hotmail.com"
};

static void discPaleta(u16 fade)
{
    u16 pal[16];
    u8 i;

    pal[0] = 0;                                  /* PAL2: fondo negro y letras crema */
    for (i = 1; i < 16; i++) pal[i] = relaxColor(0x0EEE, fade);
    PAL_setColors(32, pal, 16, CPU);

    pal[0] = 0;                                  /* PAL1: colores de la foto, con el mismo fundido */
    for (i = 1; i < 16; i++) pal[i] = relaxColor(paletaFoto[i], fade);
    PAL_setColors(16, pal, 16, CPU);
}

static void pantallaDisclaimer(void)
{
    u16 f, total, x, y;
    u8 i;

    discPaleta(0);
    VDP_setBackgroundColor(32);                  /* indice 0 de PAL2 = negro */
    VDP_setTextPalette(PAL2);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);

    for (i = 0; i < DISC_NUM_LINEAS; i++)
        if (discLineas[i][0]) textoCentrado(discLineas[i], DISC_FILA + i);

    /* foto del autor en BG_B (PAL1), centrada debajo del texto; despues la pisa SPR_init */
    VDP_loadTileData((const u32*)tilesFoto, TILE_USER_INDEX, FOTO_NUM_TILES, CPU);
    for (y = 0; y < FOTO_ALTO_T; y++)
        for (x = 0; x < FOTO_ANCHO_T; x++)
            VDP_setTileMapXY(BG_B,
                             TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX + y * FOTO_ANCHO_T + x),
                             (40 - FOTO_ANCHO_T) / 2 + x, DISC_FOTO_FILA + y);

    VDP_setHorizontalScroll(BG_B, 4);            /* 7 tiles es impar: 4 px a la derecha para centrar la foto */
    limpiarPedidos();
    total = DISC_F_FUNDIDO + DISC_F_PAUSA;
    for (f = 0; f < total && !startPedido && !saltoPedido; f++)
    {
        discPaleta(f < DISC_F_FUNDIDO ? f * 256 / DISC_F_FUNDIDO : 256);
        SYS_doVBlankProcess();
    }

    for (f = 0; f <= DISC_F_FUNDIDO; f++)
    {
        discPaleta((DISC_F_FUNDIDO - f) * 256 / DISC_F_FUNDIDO);
        SYS_doVBlankProcess();
    }

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    discPaleta(0);

    /* esperar a que se suelte el boton usado para saltear */
    while (joyEstado & (BUTTON_START | BOTON_SALTO))
        SYS_doVBlankProcess();
    limpiarPedidos();
}

int main(bool hard)
{
    u8 i;

    VDP_setPlaneSize(128, 32, TRUE);

    JOY_init();
    JOY_setEventHandler(&joyEvento);

    pantallaSega();   /* pantalla SEGA con brillo, antes de cargar nada del juego */
    pantallaDisclaimer();   /* aviso: autor, sin fines comerciales, tributo */
    pantallaRelax();  /* imagen + texto "relax", justo despues del logo SEGA */

    PAL_setPalette(PAL0, paletaCiudad, CPU);
    VDP_setBackgroundColor(4);

    SPR_init();
    PAL_setPalette(PAL1, defsPersonaje[0]->palette->data, CPU);
    PAL_setPalette(PAL3, defsPersonaje[1]->palette->data, CPU);
    PAL_setPalette(PAL2, sprEnemigo.palette->data, CPU);
    VDP_loadTileData(tilesCiudad, TILE_BASE, NUM_TILES_CIUDAD, CPU);

    for (i = 0; i < MAX_ENEMIGOS; i++) { enemigos[i].spr = NULL; enemigos[i].idx = 255; }

    crearNivel();
    dibujarEscenario();
    dibujarTitulo();
    dibujarMenuTitulo();
    reaparecer();
    /* Nota: no se llama a resetEnemigos() aquí para evitar enemigos flotando en el título */

    while (1)
    {
        switch (estado)
        {
            case ESTADO_TITULO:
                izqPedido = 0;
                derPedido = 0;
                if (arribaPedido)
                {
                    arribaPedido = 0;
                    if (itemTitulo != 0) { itemTitulo = 0; dibujarMenuTitulo(); }
                }
                if (abajoPedido)
                {
                    abajoPedido = 0;
                    if (itemTitulo != 1) { itemTitulo = 1; dibujarMenuTitulo(); }
                }
                if (startPedido || saltoPedido)
                {
                    if (itemTitulo == 0) entrarMenu();
                    else entrarOpciones();
                }
                break;

            case ESTADO_OPCIONES:
                if (arribaPedido)
                {
                    arribaPedido = 0;
                    if (itemOpcion != 0) { itemOpcion = 0; dibujarOpciones(); }
                }
                if (abajoPedido)
                {
                    abajoPedido = 0;
                    if (itemOpcion != 1) { itemOpcion = 1; dibujarOpciones(); }
                }
                if (izqPedido)
                {
                    izqPedido = 0;
                    if (itemOpcion == 0)
                    {
                        if (dificultad > DIF_FACIL) { dificultad--; dibujarOpciones(); }
                    }
                    else if (vidasIniciales > 1) { vidasIniciales--; dibujarOpciones(); }
                }
                if (derPedido)
                {
                    derPedido = 0;
                    if (itemOpcion == 0)
                    {
                        if (dificultad < DIF_DIFICIL) { dificultad++; dibujarOpciones(); }
                    }
                    else if (vidasIniciales < MAX_VIDAS_TOPE) { vidasIniciales++; dibujarOpciones(); }
                }
                if (startPedido || saltoPedido)
                    volverATitulo();
                break;

            case ESTADO_MENU:
                if (izqPedido)
                {
                    izqPedido = 0;
                    if (seleccion != 0) { seleccion = 0; animarMenu(); dibujarNombres(); }
                }
                if (derPedido)
                {
                    derPedido = 0;
                    if (seleccion != 1) { seleccion = 1; animarMenu(); dibujarNombres(); }
                }
                if (startPedido || saltoPedido)
                    iniciarJuego();
                break;

            case ESTADO_JUEGO:
                if (startPedido)
                {
                    startPedido = 0;
                    mostrarPausa();
                    estado = ESTADO_PAUSA;
                    break;
                }

                if (nivelActual == 3)
                {
                    juegoCarretera();
                    break;
                }

                leerControles();
                moverX();
                moverY();
                gestionarEnemigos();
                moverEnemigos();
                chocarEnemigos();
                if (estado != ESTADO_JUEGO) break;
                recogerMonedas();

                contTiempo++;
                if (contTiempo >= 60)
                {
                    contTiempo = 0;
                    tiempo--;
                    hudActualizar();
                    if (tiempo <= 0) morir();
                }
                if (estado != ESTADO_JUEGO) break;

                if (ply > PANTALLA_H + 32)
                    morir();
                if (estado != ESTADO_JUEGO) break;

                if (plx > COL_CONTROL_1 * 8 && puntoControlX < COL_CONTROL_1 * 8)
                    puntoControlX = COL_CONTROL_1 * 8;
                if (plx > COL_CONTROL_2 * 8 && puntoControlX < COL_CONTROL_2 * 8)
                    puntoControlX = COL_CONTROL_2 * 8;

                if (plx > (COL_META - 1) * 8)
                {
                    vx = 0;
                    mostrarResumen();
                    break;
                }
                actualizarSprite();
                break;

            case ESTADO_INTRO:
                if (timerPantalla > 0) timerPantalla--;
                if (timerPantalla == 0 || (startPedido && timerPantalla < INTRO_FRAMES - 20))
                    comenzarNivel(nivelIntro);
                break;

            case ESTADO_RESUMEN:
                if (timerPantalla > 0) timerPantalla--;
                if (timerPantalla == RESUMEN_FRAMES - 60)
                    revelarBonusResumen();
                if (timerPantalla == 0 || (startPedido && timerPantalla < RESUMEN_FRAMES - 90))
                    iniciarIntro(nivelActual + 1);
                break;

            case ESTADO_PAUSA:
                if (startPedido)
                {
                    startPedido = 0;
                    borrarPausa();
                    estado = ESTADO_JUEGO;
                }
                break;

            case ESTADO_FIN:
                if (nivelActual == 3)
                {
                    if (taxiX < PANTALLA_W + 8) taxiX += 3;   /* el taxi se va de pantalla */
                    dibujarTaxi();
                }
                else
                {
                    vx = 0;
                    moverX();
                    moverY();
                    actualizarSprite();
                }

                if (timerTransicion > 0)
                {
                    timerTransicion--;
                }
                else
                {
                    if (nivelActual == 3) pantallaCongrats();   /* imagen CONGRATULATIONS! con los guitarristas */
                    mostrarCreditos();
                }
                break;

            case ESTADO_CREDITOS:
                if (timerTransicion > 0)
                {
                    timerTransicion--;
                }

                if (timerTransicion == 0 || startPedido || saltoPedido)
                {
                    SYS_hardReset();   /* el juego termino: reinicio total, vuelve a empezar desde el logo de SEGA */
                }
                break;

            default: /* ESTADO_GAMEOVER */
                if (startPedido)
                {
                    startPedido = 0;
                    VDP_clearTileMapRect(BG_A, GO_X, GO_Y, GAMEOVER_ANCHO_T, GAMEOVER_ALTO_T);
                    VDP_clearTileMapRect(BG_A, 11, 14, 17, 1);
                    VDP_clearTileMapRect(BG_A, 8, 16, 24, 1);
                    nuevaPartida();
                }
                else if (saltoPedido)
                {
                    saltoPedido = 0;
                    volverAlMenu();
                }
                break;
        }

        SPR_update();
        SYS_doVBlankProcess();
        frame++;
    }

    return 0;
}
