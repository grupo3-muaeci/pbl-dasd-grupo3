/*
 * juego.c  -  Modo LIBRE (switches 01): Flappy Bird en el OLED. Motor parado.
 *
 * Adaptado de "oled-flappy-bird-arduino" (makerblog_ardu_bird_en.ino):
 *   https://github.com/adidax/oled-flappy-bird-arduino
 *   Copyright (c) 2025 Adi Dax / makerblog.at - Licencia MIT:
 *   Permission is hereby granted, free of charge, to any person obtaining a copy
 *   of this software and associated documentation files (the "Software"), to deal
 *   in the Software without restriction, including without limitation the rights
 *   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *   copies of the Software, and to permit persons to whom the Software is
 *   furnished to do so, subject to the following conditions:
 *   The above copyright notice and this permission notice shall be included in all
 *   copies or substantial portions of the Software.
 *   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *   SOFTWARE.
 *
 * Cambios respecto al original:
 *   - OLED de 128x32 (el original es 128x64): hueco, remates y fisica a escala.
 *   - Se salta al PULSAR + (el original sube mientras se mantiene pulsado).
 *   - La velocidad de los tubos la marca el potenciometro, no la puntuacion.
 *   - La separacion entre tubos la marca el sensor de distancia y la gravedad,
 *     el de temperatura (2026-12-14). Sin sensor, valores fijos (JUEGO_*_SIN_*).
 *   - Movimiento por tiempo real (dt en s) en vez de por cuadro, y float.
 *   - Records: los 3 mejores (no caben 5). Se pierden al apagar la placa.
 * El motor no se usa: en LIBRE esta parado (motor_parar al salir de EJECUCION).
 */

#include "config.h"
#include "base.h"
#include "sensores.h"
#include "oled.h"
#include "dibujo.h"

#define J_INICIO    0
#define J_JUGANDO   1
#define J_FIN       2       /* choque: cartel de GAME OVER */
#define J_RECORDS   3

#define J_PAJARO_X      15  /* columna del centro del pajaro (fija) */
#define J_PAJARO_ANCHO  10
#define J_PAJARO_ALTO   8
#define J_TUBO_ANCHO    10
#define J_REMATE        3   /* alto del remate de cada tubo */
#define J_TUBOS         3

typedef struct {
    float x;        /* borde izquierdo del tubo */
    int   arriba;   /* alto del tubo de arriba (el hueco empieza aqui) */
} tubo_t;

/* Pajaro de 10x8, dos dibujos para el aleteo (del original). Cada fila son
 * 2 bytes, el bit de mas peso es el pixel de la izquierda. */
static const u8 pajaro_bmp[2][16] = {
    { 0x0e, 0x00, 0x15, 0x00, 0x60, 0x80, 0x81, 0x80, 0xfc, 0xc0, 0xfb, 0x80, 0x71, 0x00, 0x1e, 0x00 },
    { 0x0e, 0x00, 0x15, 0x00, 0x70, 0x80, 0xf9, 0x80, 0xfc, 0xc0, 0x83, 0x80, 0x71, 0x00, 0x1e, 0x00 }
};

static int    j_estado = J_INICIO;
static float  j_y;              /* altura del centro del pajaro (0 = arriba) */
static float  j_vel;            /* velocidad vertical, px/s */
static tubo_t j_tubo[J_TUBOS];
static int    j_puntos = 0;
static int    j_records[3] = { 0, 0, 0 };
static int    j_nuevo_record = -1;  /* posicion del record recien hecho, -1 = ninguno */
static float  j_t_estado = 0.0f;    /* segundos en el estado actual */
static float  j_t_aleteo = 0.0f;
static u32    j_boton_ant = 0;
static int    j_semilla = 0;        /* 0 = falta iniciar rand() */

static int j_aleatorio(int min, int max)    /* entero entre min y max, ambos incluidos */
{
    return min + rand() % (max - min + 1);
}

static int j_altura_tubo(void)
{
    return j_aleatorio(J_REMATE, 32 - JUEGO_HUECO - J_REMATE);
}

static float j_tubo_mas_lejano(void)
{
    float mx = 0.0f;
    int i;

    for (i = 0; i < J_TUBOS; i++) {
        if (j_tubo[i].x > mx) {
            mx = j_tubo[i].x;
        }
    }
    return mx;
}

/* Lleva x de [x_min, x_max] a [y_min, y_max], sin salirse de ese rango */
static float j_escalar(float x, float x_min, float x_max, float y_min, float y_max)
{
    float f = (x - x_min) / (x_max - x_min);

    if (f < 0.0f) {
        f = 0.0f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    return y_min + f * (y_max - y_min);
}

/* Velocidad de los tubos (px/s): la marca el potenciometro */
static float j_velocidad_tubos(void)
{
    if (pot.valido == 0) {
        return JUEGO_VEL_SIN_POT;
    }
    return j_escalar(pot.valor, 0.0f, 100.0f, JUEGO_VEL_MIN_TUBO, JUEGO_VEL_MAX_TUBO);
}

/* Separacion entre tubos (px): la marca el sensor de distancia */
static float j_separacion(void)
{
    if (dist.valido == 0) {
        return JUEGO_SEP_SIN_DIST;
    }
    return j_escalar(dist.valor, JUEGO_DIST_MIN_CM, JUEGO_DIST_MAX_CM, JUEGO_SEP_MIN, JUEGO_SEP_MAX);
}

/* Gravedad (px/s2): la marca el sensor de temperatura */
static float j_gravedad(void)
{
    if (temp.valido == 0) {
        return JUEGO_GRAV_SIN_TEMP;
    }
    return j_escalar(temp.valor, JUEGO_TEMP_MIN_C, JUEGO_TEMP_MAX_C, JUEGO_GRAV_MIN, JUEGO_GRAV_MAX);
}

/* Posicion de un tubo nuevo: "despues" de x, a la separacion actual con +-20 % al azar */
static float j_siguiente_tubo(float x)
{
    float sep = j_separacion();
    int azar = (int)(sep / 5.0f);

    sep = sep + (float)j_aleatorio(-azar, azar);
    if (sep < (float)(J_TUBO_ANCHO + 20)) {     /* siempre cabe el pajaro entre dos tubos */
        sep = (float)(J_TUBO_ANCHO + 20);
    }
    return x + sep;
}

static void j_nueva_partida(void)
{
    int i;

    j_y = 32.0f / 5.0f;
    j_vel = 0.0f;
    j_puntos = 0;
    j_tubo[0].x = 128.0f;
    j_tubo[0].arriba = j_altura_tubo();
    for (i = 1; i < J_TUBOS; i++) {
        j_tubo[i].x = j_siguiente_tubo(j_tubo[i - 1].x);
        j_tubo[i].arriba = j_altura_tubo();
    }
    j_estado = J_JUGANDO;
    j_t_estado = 0.0f;
}

static void j_guardar_record(void)
{
    int i, k;

    j_nuevo_record = -1;
    for (i = 0; i < 3; i++) {
        if (j_puntos > j_records[i]) {
            for (k = 2; k > i; k--) {
                j_records[k] = j_records[k - 1];
            }
            j_records[i] = j_puntos;
            j_nuevo_record = i;
            break;
        }
    }
}

static void j_choque(void)
{
    j_estado = J_FIN;
    j_t_estado = 0.0f;
    j_guardar_record();
}

static void j_mover(float dt, int salto)
{
    float v;
    int i;

    if (salto == 1) {
        j_vel = JUEGO_SALTO;
    }
    j_vel = j_vel + j_gravedad() * dt;
    if (j_vel > JUEGO_VEL_MAX) {
        j_vel = JUEGO_VEL_MAX;
    }
    if (j_vel < -JUEGO_VEL_MAX) {
        j_vel = -JUEGO_VEL_MAX;
    }
    j_y = j_y + j_vel * dt;
    if (j_y < 0.0f) {           /* no se sale por arriba */
        j_y = 0.0f;
    }

    v = j_velocidad_tubos();
    for (i = 0; i < J_TUBOS; i++) {
        j_tubo[i].x = j_tubo[i].x - v * dt;
        if (j_tubo[i].x < (float)(-J_TUBO_ANCHO)) {   /* salio por la izquierda: otro a la derecha */
            j_tubo[i].x = j_siguiente_tubo(j_tubo_mas_lejano());
            if (j_tubo[i].x < 128.0f) {
                j_tubo[i].x = 128.0f;
            }
            j_tubo[i].arriba = j_altura_tubo();
            j_puntos++;
        }
    }

    /* Choque con 2 px de margen, como el original: el pajaro es redondeado */
    for (i = 0; i < J_TUBOS; i++) {
        if (j_tubo[i].x < (float)(J_PAJARO_X + 2) &&
            j_tubo[i].x + (float)J_TUBO_ANCHO > (float)(J_PAJARO_X - 2)) {
            if (j_y - 2.0f < (float)j_tubo[i].arriba ||
                j_y + 2.0f > (float)(j_tubo[i].arriba + JUEGO_HUECO)) {
                j_choque();
                return;
            }
        }
    }
    if (j_y >= 32.0f) {         /* se cayo por abajo */
        j_choque();
    }
}

/* Se llama en cada vuelta del bucle mientras los switches estan en LIBRE */
void juego_actualizar(float dt)
{
    u32 boton;
    int pulsa;

    if (j_semilla == 0) {
        srand((unsigned int)reloj());
        j_semilla = 1;
    }
    if (dt > 0.1f) {            /* tras una pausa larga, que no atraviese tubos */
        dt = 0.1f;
    }
    boton = MY_IP_FILTRO_4_mReadReg(ADDRESS_BTN_SALTO, SALIDA_FILTRO) & 1;
    pulsa = 0;
    if (boton == 1 && j_boton_ant == 0) {     /* flanco de subida: se acaba de pulsar */
        pulsa = 1;
    }
    j_boton_ant = boton;
    j_t_estado = j_t_estado + dt;
    j_t_aleteo = j_t_aleteo + dt;

    if (j_estado == J_INICIO) {
        if (pulsa == 1) {
            j_nueva_partida();
        }
    } else if (j_estado == J_JUGANDO) {
        j_mover(dt, pulsa);
    } else if (j_estado == J_FIN) {
        if (j_t_estado > 1.0f && pulsa == 1) {          /* 1 s de pausa antes de poder seguir */
            j_nueva_partida();
        } else if (j_t_estado > 3.0f) {
            j_estado = J_RECORDS;
            j_t_estado = 0.0f;
        }
    } else {
        if (pulsa == 1) {
            j_nueva_partida();
        } else if (j_t_estado > 8.0f) {
            j_estado = J_INICIO;
            j_t_estado = 0.0f;
        }
    }
}

/* Al salir de LIBRE: la proxima vez empieza en la pantalla de inicio */
void juego_salir(void)
{
    j_estado = J_INICIO;
    j_t_estado = 0.0f;
    j_boton_ant = 1;            /* si se entra con + pulsado, no arranca solo */
}

static int j_px(float x)        /* float -> pixel, redondeando hacia abajo */
{
    int i = (int)x;

    if ((float)i > x) {
        i--;
    }
    return i;
}

static void j_dibujar_pajaro(int cx, int cy)
{
    int i, j, d;
    const u8 *b;

    d = (int)(j_t_aleteo / 0.2f) % 2;     /* cambia de dibujo cada 0,2 s */
    b = pajaro_bmp[d];
    for (j = 0; j < J_PAJARO_ALTO; j++) {
        for (i = 0; i < J_PAJARO_ANCHO; i++) {
            if ((b[j * 2 + i / 8] & (0x80 >> (i % 8))) != 0) {
                punto(cx - J_PAJARO_ANCHO / 2 + i, cy - J_PAJARO_ALTO / 2 + j, 1);
            }
        }
    }
}

static void j_dibujar_tubos(void)
{
    int i, x, a, abajo;

    for (i = 0; i < J_TUBOS; i++) {
        x = j_px(j_tubo[i].x);
        a = j_tubo[i].arriba;
        abajo = a + JUEGO_HUECO;
        relleno(x, 0, J_TUBO_ANCHO, a - J_REMATE, 1);                     /* tubo de arriba */
        relleno(x - 2, a - J_REMATE, J_TUBO_ANCHO + 4, J_REMATE, 1);      /* su remate */
        relleno(x - 2, abajo, J_TUBO_ANCHO + 4, J_REMATE, 1);             /* remate de abajo */
        relleno(x, abajo + J_REMATE, J_TUBO_ANCHO, 32 - abajo - J_REMATE, 1);  /* tubo de abajo */
    }
}

static const char *j_marca_fallo(int valido)
{
    if (valido == 1) {
        return "";
    }
    return "*";
}

static void j_dibujar_puntos(void)
{
    char s[8];
    int n;

    snprintf(s, sizeof(s), "%d", j_puntos);
    n = (int)strlen(s) * 6;
    relleno(126 - n, 0, n + 2, 9, 0);   /* fondo negro para que se lea sobre los tubos */
    texto(127 - n, 0, s);
}

void juego_dibujar(void)
{
    char s[24];
    int y;

    borrar();
    if (j_estado == J_INICIO) {
        texto_grueso(0, 0, "FLAPPY G3", 1);
        j_dibujar_pajaro(112, 6 + (int)(j_t_aleteo * 4.0f) % 4);
        texto(0, 12, "Pulsa + para jugar");
        /* Lo que se aplica ahora: velocidad (px/s, pot), separacion (px,
         * distancia) y gravedad (px/s2, temperatura). '*' = sensor sin
         * respuesta, se usa el valor fijo. */
        snprintf(s, sizeof(s), "V%.0f%s S%.0f%s G%.0f%s",
                 j_velocidad_tubos(), j_marca_fallo(pot.valido),
                 j_separacion(), j_marca_fallo(dist.valido),
                 j_gravedad(), j_marca_fallo(temp.valido));
        texto(0, 23, s);
    } else if (j_estado == J_RECORDS) {
        texto_grueso(0, 0, "RECORDS", 1);
        snprintf(s, sizeof(s), "Ultima: %d", j_puntos);
        texto(64, 0, s);
        for (y = 0; y < 3; y++) {
            if (y == j_nuevo_record && ((int)(j_t_estado * 5.0f) % 2) == 1) {
                continue;               /* el record nuevo parpadea */
            }
            snprintf(s, sizeof(s), "%d. %d", y + 1, j_records[y]);
            texto(4 + 42 * y, 18, s);
        }
    } else {
        j_dibujar_tubos();
        j_dibujar_pajaro(J_PAJARO_X, j_px(j_y));
        j_dibujar_puntos();
        if (j_estado == J_FIN) {
            relleno(20, 2, 88, 28, 1);
            texto_color(37, 5, "GAME OVER", 0);
            snprintf(s, sizeof(s), "Puntos: %d", j_puntos);
            texto_color(64 - 3 * (int)strlen(s), 18, s, 0);
        }
    }
}
