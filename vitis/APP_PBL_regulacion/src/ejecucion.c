/*
 * ejecucion.c  -  Las 5 pantallas de EJECUCION (switches 11); VIS pasa de una a otra:
 *   0 modo       icono, valor del sensor y consigna (o duty) en grande
 *   1 velocim.   aguja de rpm, punto de consigna y valor en grande
 *   2 PI         preset, Kp, Ki y barra de error
 *   3 grafica    rpm (linea) y consigna (puntos) de los ultimos 7 s
 *   4 sensores   los tres sensores y el servo a la vez
 */

#include "config.h"
#include "control.h"
#include "sensores.h"
#include "servo.h"
#include "oled.h"
#include "dibujo.h"
#include "menu.h"

#define GRAF_N 72
static u8 graf_rpm[GRAF_N], graf_con[GRAF_N];
static int graf_pos = 0, graf_n = 0;

/* Iconos de 13x13: un numero por fila, el bit 12 es el punto de la izquierda */
static const u16 icono_mini[4][13] = {
    /* termometro */
    { 0x00C0, 0x012E, 0x0120, 0x012C, 0x0120, 0x01EE, 0x01E0,
      0x01E0, 0x03F0, 0x07F8, 0x07F8, 0x03F0, 0x01E0 },
    /* ondas de ultrasonido */
    { 0x0000, 0x1C04, 0x1C22, 0x1C12, 0x1C91, 0x1C49, 0x1C49,
      0x1C49, 0x1C91, 0x1C12, 0x1C22, 0x1C04, 0x0000 },
    /* mando giratorio */
    { 0x01F0, 0x060C, 0x0802, 0x09EA, 0x13D9, 0x13BD, 0x13FD,
      0x13FD, 0x13FD, 0x09FA, 0x08F2, 0x0404, 0x0000 },
    /* servomotor */
    { 0x0006, 0x000E, 0x0018, 0x0030, 0x0060, 0x01F0, 0x01B0,
      0x1FFF, 0x17FD, 0x1FFF, 0x07FC, 0x07FC, 0x07FC }
};

/* ---------- Ejecucion ---------- */
static void texto_sensor(char *s, size_t n)
{
    if (m.modo_app == MODO_TEMP) {
        snprintf(s, n, "%.1f C", temp.valor);
    } else if (m.modo_app == MODO_DIST) {
        snprintf(s, n, "%.1f cm", dist.valor);
    } else if (m.modo_app == MODO_POT) {
        snprintf(s, n, "%.0f %%", pot.valor);
    } else if (m.modo_app == MODO_MANUAL) {
        snprintf(s, n, "Duty %d %%", (int)m.duty_manual);
    } else if (m.modo_app == MODO_BOTONES) {
        snprintf(s, n, "Botones + y -");
    } else {
        snprintf(s, n, "Parado");
    }
}

void ejec_modo(void)
{
    char s[24];
    int v;

    borrar();
    marco(0, 0, 30, 32);
    icono_modo(m.modo_app, 3, 4);
    barra_vertical(118, 0, 10, 32, rpm, RPM_FONDO);
    if (falla_sensor == 1) {
        if ((cuadro / 8) % 2 == 0) {
            texto_grueso(34, 3, "SIN", 1);
            texto_grueso(62, 3, "SENSOR", 1);
        }
        texto(36, 19, "Consigna 0");
        return;
    }
    texto_sensor(s, sizeof(s));
    texto(34, 1, s);
    if (m.modo_app >= MODO_BOTONES) {
        v = (int)(objetivo_rpm + 0.5f);
    } else {
        v = duty_real;
    }
    snprintf(s, sizeof(s), "%d", v);
    texto_grande(36, 11, s, 16);
    if (m.modo_app >= MODO_BOTONES) {
        texto(36 + 16 * (int)strlen(s) + 2, 23, "rpm");
    } else {
        texto(36 + 16 * (int)strlen(s) + 2, 23, "%");
    }
}

void ejec_velocimetro(void)
{
    char s[24];
    int g, cx = 27, cy = 30;

    borrar();
    reloj_aguja(cx, cy, 27, rpm / RPM_FONDO, 180);
    if (m.modo_app >= MODO_BOTONES) {       /* punto = consigna */
        g = 180 - (int)(consigna_rpm / RPM_FONDO * 180.0f);
        disco(polar_x(cx, 22, g), polar_y(cy, 22, g), 1, 1);
    }
    snprintf(s, sizeof(s), "%3d", (int)(rpm + 0.5f));
    texto_grande(59, 0, s, 16);
    texto(109, 11, "rpm");
    if (falla_sensor == 1) {
        texto(62, 23, "Sin sensor");
    } else if (m.modo_app >= MODO_BOTONES && (cuadro / 45) % 2 == 0) {
        snprintf(s, sizeof(s), "Objetivo %d", (int)(consigna_rpm + 0.5f));
        texto(56, 23, s);
    } else {
        snprintf(s, sizeof(s), "Duty %d %%", duty_real);
        texto(56, 23, s);
    }
}

void ejec_pi(void)
{
    char s[24];
    float e = consigna_rpm - rpm;
    int largo;

    borrar();
    marco(0, 0, 30, 32);
    snprintf(s, sizeof(s), "%d", (int)(m.modo_pi + 1));
    texto_grande(8, 6, s, 16);
    titulo(nombre_pi[m.modo_pi]);
    snprintf(s, sizeof(s), "Kp %.1f  Ki %.0f", kp, ki);
    texto(34, 12, s);
    if (m.modo_app < MODO_BOTONES) {
        texto(34, 23, "Sin uso ahora");
        return;
    }
    /* Error: barra que sale del centro hacia el lado que toca (+-14 rpm) */
    snprintf(s, sizeof(s), "Error %+.0f", e);
    texto(34, 23, s);
    largo = (int)e;
    if (largo > 14) {
        largo = 14;
    }
    if (largo < -14) {
        largo = -14;
    }
    marco(95, 22, 33, 10);
    if (largo >= 0) {
        relleno(111, 24, largo, 6, 1);
    } else {
        relleno(111 + largo, 24, -largo, 6, 1);
    }
    linea(111, 22, 111, 31);
}

static u8 graf_escala(float v)          /* rpm -> pixeles de altura (0..30) */
{
    int p = (int)(v * 30.0f / RPM_FONDO + 0.5f);

    if (p < 0) {
        p = 0;
    }
    if (p > 30) {
        p = 30;
    }
    return (u8)p;
}

void graf_guardar(void)
{
    static int turno = 0;

    turno = 1 - turno;          /* un punto cada 2 vueltas: unos 7 s en pantalla */
    if (turno == 0) {
        return;
    }
    graf_rpm[graf_pos] = graf_escala(rpm);
    graf_con[graf_pos] = graf_escala(consigna_rpm);
    graf_pos = (graf_pos + 1) % GRAF_N;
    if (graf_n < GRAF_N) {
        graf_n++;
    }
}

/* Vacia la grafica: se llama al entrar en EJECUCION */
void graf_borrar(void)
{
    graf_pos = 0;
    graf_n = 0;
}

void ejec_grafica(void)
{
    char s[24];
    int i, k, y, y_ant = 0, x;

    borrar();
    texto(80, 0, "Real");
    snprintf(s, sizeof(s), "%d rpm", (int)(rpm + 0.5f));
    texto(80, 8, s);
    texto(80, 16, "Objetivo");
    snprintf(s, sizeof(s), "%d rpm", (int)(consigna_rpm + 0.5f));
    texto(80, 24, s);
    linea(0, 0, 0, 31);
    linea(0, 31, 75, 31);
    for (x = 4; x < 76; x = x + 8) {        /* rejilla: 120 y 60 rpm */
        punto(x, 1, 1);
        punto(x, 16, 1);
    }
    for (i = 0; i < graf_n; i++) {
        k = (graf_pos - graf_n + i + GRAF_N) % GRAF_N;
        x = 2 + i;
        y = 31 - (int)graf_rpm[k];
        if (i == 0) {
            y_ant = y;
        }
        linea(x, y_ant, x, y);
        y_ant = y;
        if (m.modo_app >= MODO_BOTONES && (i % 4) < 2) {
            punto(x, 31 - (int)graf_con[k], 1);
        }
    }
}

/* Un cuarto de pantalla: icono a la izquierda, valor arriba y barra debajo.
 * Icono sobre fondo blanco = sensor que da la consigna. */
static void cuarto(int x, int y, int icono, int valido, const char *txt,
                   float v, float maximo, int activo)
{
    int i, j, color = 1;

    if (activo == 1) {
        relleno(x, y, 15, 15, 1);
        color = 0;
    }
    for (j = 0; j < 13; j++) {
        for (i = 0; i < 13; i++) {
            if ((icono_mini[icono][j] & (0x1000 >> i)) != 0) {
                punto(x + 1 + i, y + 1 + j, color);
            }
        }
    }
    if (valido == 1) {
        texto(x + 18, y, txt);
        barra(x + 18, y + 8, 44, 7, v, maximo);
    } else {
        texto(x + 18, y, "Falla");
        barra(x + 18, y + 8, 44, 7, 0.0f, maximo);
    }
}

/* Los tres sensores y el servo, siempre a la vez */
void ejec_sensores(void)
{
    char s[16];
    int gx;

    borrar();
    snprintf(s, sizeof(s), "%.1f C", temp.valor);
    cuarto(0, 0, 0, temp.valido, s, temp.valor - TEMP_MIN_C, TEMP_MAX_C - TEMP_MIN_C,
           (int)(m.modo_app == MODO_TEMP));
    if (dist.valor < 99.9f) {
        snprintf(s, sizeof(s), "%.1f cm", dist.valor);
    } else {
        snprintf(s, sizeof(s), "%.0f cm", dist.valor);     /* sin decimal para que quepa */
    }
    cuarto(66, 0, 1, dist.valido, s, dist.valor - DIST_MIN_CM, DIST_MAX_CM - DIST_MIN_CM,
           (int)(m.modo_app == MODO_DIST));
    snprintf(s, sizeof(s), "%.0f %%", pot.valor);
    cuarto(0, 17, 2, pot.valido, s, pot.valor, 100.0f, (int)(m.modo_app == MODO_POT));
    snprintf(s, sizeof(s), "%d", servo_aguja());
    cuarto(66, 17, 3, 1, s, (float)servo_aguja(),
           (float)(SERVO_MAX_GRADOS - SERVO_MIN_GRADOS), 0);
    gx = 85 + 6 * (int)strlen(s);           /* simbolo de grados */
    punto(gx + 1, 17, 1);
    punto(gx, 18, 1);
    punto(gx + 2, 18, 1);
    punto(gx + 1, 19, 1);
}
