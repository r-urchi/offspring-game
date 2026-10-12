#include <genesis.h>
#include <resources.h>
#include "ciudad.h"     /* tiles, paleta, fondo, titulo y game over (generado) */
#include "suburbio.h"   /* tiles, paleta y fondo del nivel 2 (generado) */
#include "carretera.h"   /* tiles, paleta y fondo del nivel 3 (generado) */

/* ------------------------------------------------------------------
   YOU'RE GONNA GO FAR, KID - plataformas para Sega Genesis (SGDK 2.x)
   Mundo 1-1 (Ciudad), 1-2 (Suburbio) y 1-3 (Carretera, estilo Crazy Taxi).
   ------------------------------------------------------------------ */

/* ---------- Nombres que aparecen en el menu y en el HUD ---------- */
#define NOMBRE_1 "DEXTER"
#define NOMBRE_2 "NOODLES"

/* ---------- Tamano del nivel (en tiles de 8x8) ---------- */
#define ANCHO_T     128             /* 128 tiles = 1024 px */
#define ALTO_T      28              /* 28 tiles = 224 px */
#define NIVEL_PX    (ANCHO_T * 8)
#define PANTALLA_W  320
#define PANTALLA_H  224
#define COL_PANT_MAX ((NIVEL_PX - PANTALLA_W) / 8)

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
#define ESTADO_INTRO    7   /* pantalla "WORLD 1-n + vidas" al empezar cada nivel */
#define ESTADO_RESUMEN  8   /* pantalla de monedas al terminar un nivel */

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

static const u8 anchoEnemigo[6]    = { 24, 24, 24, 24, 64, 40 };
static const u8 alturaEnemigo[6]   = { 24, 24, 32, 32, 24, 32 };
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

/* --- NIVEL 1: CIUDAD --- */
#define NUM_TRAMOS_1 10
static const u8 tramos1[NUM_TRAMOS_1][2] =
{
    { 30, 25 }, { 34, 0 }, { 60, 25 }, { 64, 0 }, { 88, 25 },
    { 92, 0 }, { 110, 25 }, { 114, 0 }, { 127, 23 }
};

#define NUM_PLAT_1 7
static const u8 plataformas1[NUM_PLAT_1][3] =
{
    { 12, 21, 4 }, { 31, 20, 4 }, { 45, 18, 5 }, { 61, 20, 4 },
    { 76, 19, 5 }, { 90, 20, 4 }, { 111, 19, 5 }
};

#define NUM_DECORACIONES_1 8
static const u8 decoraciones1[NUM_DECORACIONES_1][2] =
{
    { 8, 0 }, { 20, 1 }, { 38, 2 }, { 52, 3 }, { 70, 4 }, { 82, 0 }, { 98, 1 }, { 120, 2 }
};

#define NUM_MONEDAS_1 20
static const u8 monedasPos1[NUM_MONEDAS_1][2] =
{
    { 13, 19 }, { 14, 19 }, { 22, 23 }, { 23, 23 }, { 32, 18 }, { 33, 18 },
    { 46, 16 }, { 47, 16 }, { 55, 23 }, { 56, 23 }, { 62, 18 }, { 63, 18 },
    { 77, 17 }, { 78, 17 }, { 84, 23 }, { 85, 23 }, { 91, 18 }, { 92, 18 },
    { 112, 17 }, { 113, 17 }
};

#define NUM_ENEMIGOS_1 6
static const u8 enemigosInicio1[NUM_ENEMIGOS_1][3] =
{
    { 18, 25, 0 }, { 40, 25, 1 }, { 54, 25, 0 }, { 72, 25, 2 }, { 82, 25, 1 }, { 104, 25, 0 }
};

/* --- NIVEL 2: SUBURBIO --- */
#define NUM_TRAMOS_2 8
static const u8 tramos2[NUM_TRAMOS_2][2] =
{
    { 40, 25 }, { 44, 0 }, { 75, 25 }, { 79, 0 }, { 102, 25 }, { 106, 0 }, { 127, 23 }
};

#define NUM_PLAT_2 6
static const u8 plataformas2[NUM_PLAT_2][3] =
{
    { 18, 19, 5 }, { 41, 20, 4 }, { 58, 18, 5 }, { 76, 20, 4 }, { 92, 18, 5 }, { 103, 19, 5 }
};

#define NUM_DECORACIONES_2 16
/* columna, tipo: 0 = cerca (2 tiles), 1 = matorral, 2 = farol */
static const u8 decoraciones2[NUM_DECORACIONES_2][2] =
{
    { 5, 0 }, { 8, 1 }, { 14, 2 }, { 24, 0 }, { 28, 1 }, { 34, 2 }, { 48, 0 }, { 54, 1 },
    { 62, 2 }, { 66, 0 }, { 84, 1 }, { 90, 0 }, { 98, 2 }, { 109, 1 }, { 111, 0 }, { 121, 2 }
};

#define NUM_MONEDAS_2 20
static const u8 monedasPos2[NUM_MONEDAS_2][2] =
{
    { 10, 23 }, { 11, 23 }, { 19, 17 }, { 20, 17 }, { 30, 23 }, { 31, 23 },
    { 42, 18 }, { 43, 18 }, { 50, 23 }, { 51, 23 }, { 59, 16 }, { 60, 16 },
    { 68, 23 }, { 69, 23 }, { 77, 18 }, { 78, 18 }, { 93, 16 }, { 94, 16 },
    { 115, 21 }, { 116, 21 }
};

#define NUM_ENEMIGOS_2 6
static const u8 enemigosInicio2[NUM_ENEMIGOS_2][3] =
{
    { 22, 25, TIPO_SOMBRA }, { 36, 25, TIPO_CIEMPIES }, { 52, 25, TIPO_INSECTO },
    { 70, 25, TIPO_SOMBRA }, { 88, 25, TIPO_CIEMPIES }, { 112, 23, TIPO_INSECTO }
};

#define COL_CONTROL_1 50
#define COL_CONTROL_2 90
#define COL_META      124

/* --- NIVEL 3: CARRETERA ---
   x en px desde el inicio, carril (0 = arriba, 1 = medio, 2 = abajo), tipo de enemigo (0-5).
   Sin enemigos cerca de los puntos de control (2000 y 4000). */
static const u16 obstaculos3[][3] =
{
    {  500, 1, 0 }, {  850, 0, 1 }, { 1200, 2, 2 }, { 1550, 1, 3 }, { 1850, 0, 4 },
    { 2300, 1, 5 }, { 2650, 2, 0 }, { 3000, 0, 1 }, { 3350, 1, 2 }, { 3700, 2, 4 },
    { 4300, 1, 3 }, { 4650, 0, 5 }, { 5000, 2, 0 }, { 5350, 1, 1 }, { 5650, 0, 2 }
};
#define NUM_OBST_3 ((u16)(sizeof(obstaculos3) / sizeof(obstaculos3[0])))

static const s16 carrilY[3] = { 172, 194, 216 };
/* cuantos px por frame avanza cada enemigo hacia el taxi (viene de frente) */
static const u8 velCarretera[6] = { 1, 2, 0, 1, 1, 2 };

/* decoracion de la vereda (columna del plano, que se repite cada 1024 px) */
static const u8 palmeras3[] = { 6, 34, 60, 92, 118 };
static const u8 faroles3[]  = { 20, 48, 76, 104 };

#define MAX_MONEDAS 20
#define MAX_ENEMIGOS 8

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
    Sprite* spr;
} Enemigo;

static Enemigo enemigos[MAX_ENEMIGOS];

static u8 mapa[ALTO_T][ANCHO_T];
static u8 sueloTop[ANCHO_T];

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
u8 animActual = 255;
u8 frameAnim = 0;
u8 tickAnim = 0;
s16 camx = 0;
u16 frame = 0;
s16 tiempo = TIEMPO_INICIAL;
u8 contTiempo = 0;
u8 vidas = MAX_VIDAS;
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

static void joyEvento(u16 joy, u16 cambio, u16 botones)
{
    if (joy != JOY_1) return;
    joyEstado = botones;
    if ((cambio & BOTON_SALTO) && (botones & BOTON_SALTO))   saltoPedido = 1;
    if ((cambio & BUTTON_START) && (botones & BUTTON_START)) startPedido = 1;
    if ((cambio & BUTTON_LEFT) && (botones & BUTTON_LEFT))   izqPedido = 1;
    if ((cambio & BUTTON_RIGHT) && (botones & BUTTON_RIGHT)) derPedido = 1;
}

static void limpiarPedidos(void)
{
    saltoPedido = 0;
    startPedido = 0;
    izqPedido = 0;
    derPedido = 0;
}

/* ------------------------------------------------------------------ */
/* CONSTRUCCION DE NIVEL                                              */
/* ------------------------------------------------------------------ */
static void crearNivel(void)
{
    u16 x = 0, y, i, k;
    memset(mapa, 0, sizeof(mapa));
    memset(sueloTop, 0, sizeof(sueloTop));

    if (nivelActual == 1)
    {
        for (i = 0; i < NUM_TRAMOS_1; i++)
        {
            while (x <= tramos1[i][0] && x < ANCHO_T)
            {
                u8 t = tramos1[i][1];
                sueloTop[x] = t;
                if (t)
                {
                    mapa[t][x] = 1;
                    for (y = t + 1; y < ALTO_T; y++) mapa[y][x] = 2;
                }
                x++;
            }
        }
        for (i = 0; i < NUM_PLAT_1; i++)
        {
            u8 largo = plataformas1[i][2];
            for (k = 0; k < largo; k++)
                mapa[plataformas1[i][1]][plataformas1[i][0] + k] = (k == 0) ? 3 : ((k == largo - 1) ? 5 : 4);
        }
    }
    else
    {
        for (i = 0; i < NUM_TRAMOS_2; i++)
        {
            while (x <= tramos2[i][0] && x < ANCHO_T)
            {
                u8 t = tramos2[i][1];
                sueloTop[x] = t;
                if (t)
                {
                    mapa[t][x] = 1;
                    for (y = t + 1; y < ALTO_T; y++) mapa[y][x] = 2;
                }
                x++;
            }
        }
        for (i = 0; i < NUM_PLAT_2; i++)
        {
            u8 largo = plataformas2[i][2];
            for (k = 0; k < largo; k++)
                mapa[plataformas2[i][1]][plataformas2[i][0] + k] = (k == 0) ? 3 : ((k == largo - 1) ? 5 : 4);
        }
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

static void dibujarEscenario(void)
{
    u16 x, y, i;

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

    for (y = 0; y < ALTO_T; y++)
        for (x = 0; x < ANCHO_T; x++)
            if (mapa[y][x])
                poner(x, y, tileDeMapa(mapa[y][x], x, y));

    if (nivelActual == 1)
    {
        for (i = 0; i < NUM_DECORACIONES_1; i++)
        {
            u16 c = decoraciones1[i][0];
            u16 f = sueloTop[c];
            if (f < 2) continue;
            switch (decoraciones1[i][1])
            {
                case 0:
                    poner(c, f - 1, T_FUEGO_L); poner(c + 1, f - 1, T_FUEGO_R);
                    break;
                case 1:
                    poner(c, f - 1, T_ESCOMB_L); poner(c + 1, f - 1, T_ESCOMB_R);
                    break;
                case 2:
                    poner(c, f - 1, T_LLAMA);
                    break;
                case 3:
                    poner(c, f - 1, T_BARRIL);
                    break;
                default:
                    poner(c, f - 2, T_FAROL_T);
                    poner(c, f - 1, T_FAROL_B);
                    break;
            }
        }
    }
    else
    {
        for (i = 0; i < NUM_DECORACIONES_2; i++)
        {
            u16 c = decoraciones2[i][0];
            u16 f = sueloTop[c];
            if (f < 2) continue;
            switch (decoraciones2[i][1])
            {
                case 0:
                    poner(c, f - 1, TS_CERCA); poner(c + 1, f - 1, TS_CERCA);
                    break;
                case 1:
                    poner(c, f - 1, TS_MATOR);
                    break;
                default:
                    poner(c, f - 2, TS_FAROL_T);
                    poner(c, f - 1, TS_FAROL_B);
                    break;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* COLISIONES                                                         */
/* ------------------------------------------------------------------ */
static u8 celda(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= ANCHO_T) return 1;
    if (ty < 0 || ty >= ALTO_T) return 0;
    return mapa[ty][tx];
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
    monedas = 0;
    u8 maxM = (nivelActual == 1) ? NUM_MONEDAS_1 : NUM_MONEDAS_2;

    for (i = 0; i < maxM; i++)
    {
        monedaViva[i] = 1;
        u8 mx = (nivelActual == 1) ? monedasPos1[i][0] : monedasPos2[i][0];
        u8 my = (nivelActual == 1) ? monedasPos1[i][1] : monedasPos2[i][1];
        poner(mx, my,     (nivelActual == 1) ? T_MONEDA_T : TS_MONEDA_T);
        poner(mx, my + 1, (nivelActual == 1) ? T_MONEDA_B : TS_MONEDA_B);
    }
}

static void recogerMonedas(void)
{
    u8 i;
    u8 maxM = (nivelActual == 1) ? NUM_MONEDAS_1 : NUM_MONEDAS_2;

    for (i = 0; i < maxM; i++)
    {
        s16 cx, cy;
        if (!monedaViva[i]) continue;

        u8 mx = (nivelActual == 1) ? monedasPos1[i][0] : monedasPos2[i][0];
        u8 my = (nivelActual == 1) ? monedasPos1[i][1] : monedasPos2[i][1];

        cx = mx * 8;
        cy = my * 8;
        if (plx + HB_ANCHO - 2 > cx && plx + 2 < cx + 8 &&
            ply + HB_ALTO > cy && ply < cy + 16)
        {
            monedaViva[i] = 0;
            VDP_clearTileMapRect(BG_A, mx, my, 1, 2);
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

static void resetEnemigos(void)
{
    u8 i;
    u8 maxE = (nivelActual == 1) ? NUM_ENEMIGOS_1 : NUM_ENEMIGOS_2;

    for (i = 0; i < MAX_ENEMIGOS; i++)
    {
        if (enemigos[i].spr)
        {
            SPR_releaseSprite(enemigos[i].spr);
            enemigos[i].spr = NULL;
        }
    }

    if (nivelActual == 3)
    {
        for (i = 0; i < MAX_ENEMIGOS; i++) enemigos[i].vivo = 0;
        return;
    }

    for (i = 0; i < maxE; i++)
    {
        u8 tipo = (nivelActual == 1) ? enemigosInicio1[i][2] : enemigosInicio2[i][2];
        u8 col  = (nivelActual == 1) ? enemigosInicio1[i][0] : enemigosInicio2[i][0];
        u8 fil  = (nivelActual == 1) ? enemigosInicio1[i][1] : enemigosInicio2[i][1];

        enemigos[i].tipo = tipo;
        enemigos[i].x = col * 8;
        enemigos[i].y = fil * 8 - alturaEnemigo[tipo];
        enemigos[i].x0 = enemigos[i].x;
        enemigos[i].aux = i * 7;
        if (volarEnemigo[tipo])
        {
            enemigos[i].y -= ALTURA_VUELO;
            enemigos[i].base = enemigos[i].y;   /* altura central del vuelo */
        }
        enemigos[i].dir = -1;
        enemigos[i].vivo = 1;
        enemigos[i].frame = 0;
        enemigos[i].tick = 0;

        enemigos[i].spr = SPR_addSprite(defsEnemigo[tipo], 0, 0,
                                        TILE_ATTR((tipo == TIPO_CIEMPIES || tipo == TIPO_INSECTO) ? paletaBichos() : PAL2, 0, FALSE, FALSE));
        SPR_setVisibility(enemigos[i].spr, HIDDEN);
    }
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
    u8 maxE = (nivelActual == 1) ? NUM_ENEMIGOS_1 : NUM_ENEMIGOS_2;

    for (i = 0; i < maxE; i++)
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

    for (y = 0; y < GAMEOVER_ALTO_T; y++)
        for (x = 0; x < GAMEOVER_ANCHO_T; x++)
            if (gameoverMapa[y][x])
                poner(GO_X + x, GO_Y + y, gameoverMapa[y][x]);

    VDP_drawText("START: play again", 11, 14);
    VDP_drawText("A/B/C: change character", 8, 16);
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
    }
    tiempo = TIEMPO_INICIAL;
    contTiempo = 0;
    hudActualizar();
}

static void iniciarIntro(u8 n);   /* definida mas abajo */

/* Arranque real del nivel 1 (se llama al terminar la pantalla de intro) */
static void arrancarNivel1(void)
{
    puntoControlX = 16;
    tiempo = TIEMPO_INICIAL;
    contTiempo = 0;
    animActual = 255;
    if (jugador) SPR_setVisibility(jugador, VISIBLE);
    crearNivel();
    reaparecer();
    resetEnemigos();
    dibujarEscenario();
    reiniciarMonedas();   /* despues de dibujarEscenario, con los planos recien limpiados */
    hudCrear();
    limpiarPedidos();
    estado = ESTADO_JUEGO;

    MUSICA_STOP();
    MUSICA_PLAY(musicaNivel1);
}

/* Partida nueva (desde el menu) o reintento tras game over: vidas completas + intro */
static void nuevaPartida(void)
{
    vidas = MAX_VIDAS;
    iniciarIntro(nivelActual);
}

static void chocarEnemigos(void)
{
    u8 i;
    u8 maxE = (nivelActual == 1) ? NUM_ENEMIGOS_1 : NUM_ENEMIGOS_2;

    for (i = 0; i < maxE; i++)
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
                SPR_setVisibility(e->spr, HIDDEN);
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
    u8 maxE = (nivelActual == 1) ? NUM_ENEMIGOS_1 : NUM_ENEMIGOS_2;

    for (i = 0; i < maxE; i++)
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
    VDP_clearTileMapRect(BG_A, 13, 14, 14, 1);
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
    tiempo = TIEMPO_INICIAL;
    contTiempo = 0;

    PAL_setPalette(PAL0, paletaSuburbio, CPU);
    PAL_setPalette(PAL2, sprSombra.palette->data, CPU);    /* sombra del nivel 2 */
    PAL_setPalette(paletaBichos(), sprCiempies.palette->data, CPU);   /* ciempies e insecto (misma paleta) */
    VDP_loadTileData(tilesSuburbio, TILE_BASE, NUM_TILES_SUBURBIO, CPU);

    crearNivel();
    reaparecer();
    resetEnemigos();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    dibujarEscenario();
    reiniciarMonedas();   /* tiene que ir despues de limpiar BG_A, si no las monedas se borran */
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

static void mostrarPausa(void)
{
    if (nivelActual == 3)
    {
        textoRuta("PAUSE", 17, 9);
    }
    else
    {
        u16 posX = (camx / 8) + 17;
        VDP_drawText("PAUSE", posX, 12);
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
        u16 posX = (camx / 8) + 17;
        VDP_clearTileMapRect(BG_A, posX, 12, 5, 1);
    }
    MUSICA_RESUME();
}

static void mostrarFinal(void)
{
    char buf[20];

    hudOcultar();
    ocultarEnemigos();

    textoRuta("CONGRATULATIONS!", 12, 7);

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

    VDP_drawText("--- CREDITS ---", 12, 4);

    VDP_drawText("GAME DESIGN", 14, 8);
    VDP_drawText("urchi87", 16, 10);

    VDP_drawText("PROGRAMMING", 14, 13);
    VDP_drawText("urchi87", 16, 15);

    VDP_drawText("GRAPHICS & ART", 13, 18);
    VDP_drawText("urchi87", 16, 20);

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

    strcpy(buf, "WORLD 1-");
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

    strcpy(buf, "WORLD 1-");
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

    camx = plx + HB_ANCHO / 2 - PANTALLA_W / 2;
    if (camx < 0) camx = 0;
    if (camx > NIVEL_PX - PANTALLA_W) camx = NIVEL_PX - PANTALLA_W;

    VDP_setHorizontalScroll(BG_A, -camx);
    VDP_setHorizontalScroll(BG_B, -(camx >> 1));

    SPR_setPosition(jugador, plx - camx - SPR_OFF_X, ply - SPR_OFF_Y);
    dibujarEnemigos();
}

int main(bool hard)
{
    bool mostrarStart = FALSE;
    u8 i;

    VDP_setPlaneSize(128, 32, TRUE);

    JOY_init();
    JOY_setEventHandler(&joyEvento);

    PAL_setPalette(PAL0, paletaCiudad, CPU);
    VDP_setBackgroundColor(4);

    SPR_init();
    PAL_setPalette(PAL1, defsPersonaje[0]->palette->data, CPU);
    PAL_setPalette(PAL3, defsPersonaje[1]->palette->data, CPU);
    PAL_setPalette(PAL2, sprEnemigo.palette->data, CPU);
    VDP_loadTileData(tilesCiudad, TILE_BASE, NUM_TILES_CIUDAD, CPU);

    for (i = 0; i < MAX_ENEMIGOS; i++) enemigos[i].spr = NULL;

    crearNivel();
    dibujarEscenario();
    dibujarTitulo();
    reaparecer();
    /* Nota: no se llama a resetEnemigos() aquí para evitar enemigos flotando en el título */

    while (1)
    {
        switch (estado)
        {
            case ESTADO_TITULO:
                saltoPedido = 0;
                izqPedido = 0;
                derPedido = 0;
                if ((frame & 31) == 0)
                {
                    mostrarStart = !mostrarStart;
                    if (mostrarStart) VDP_drawText("PRESS START", 13, 14);
                    else VDP_clearTileMapRect(BG_A, 13, 14, 14, 1);
                }
                if (startPedido)
                {
                    entrarMenu();
                }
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
                    volverAlMenu();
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
