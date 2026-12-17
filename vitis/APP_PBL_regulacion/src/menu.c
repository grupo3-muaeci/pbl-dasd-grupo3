/*
 * menu.c  -  Pantallas de configuracion (switches 00 y 10).
 *   CONF_APP: elegir modo (icono, nombre y dos lineas de detalle que se
 *             alternan) o, con VIS, editar duty manual y consigna.
 *   CONF_PI:  elegir PI1..PI6 o, con VIS, editar Kp y Ki de PI6.
 * Los valores los cambia el IP de modos con los botones; aqui solo se dibujan.
 */

#include "config.h"
#include "control.h"
#include "oled.h"
#include "dibujo.h"

/* Las tildes van con su codigo: \xE1 a, \xF3 o, \xD3 O, \xF1 n con tilde (ver texto_color en dibujo.c) */
static const char *nombre_modo[6] = {
    "Parado", "Manual", "Botones", "Temperatura", "Distancia", "Potenci\xF3metro"
};
/* Dos textos por modo: en el menu se van alternando.
 * Los rangos se escriben con los valores de config.h, para que el menu
 * muestre siempre lo que de verdad hace el programa. */
static void detalle_modo(u32 modo, int segundo, char *s, int n)
{
    if (modo == MODO_STOP) {
        if (segundo == 0) snprintf(s, n, "Motor detenido");
        else              snprintf(s, n, "Duty 0 %%");
    } else if (modo == MODO_MANUAL) {
        if (segundo == 0) snprintf(s, n, "Lazo abierto");
        else              snprintf(s, n, "Duty con + y -");
    } else if (modo == MODO_BOTONES) {
        if (segundo == 0) snprintf(s, n, "Lazo cerrado");
        else              snprintf(s, n, "0 a %d rpm", (int)RPM_FONDO);
    } else if (segundo == 1) {      /* temperatura, distancia y potenciometro */
        snprintf(s, n, "%d a %d rpm", (int)CONSIGNA_MIN_RPM, (int)CONSIGNA_MAX_RPM);
    } else if (modo == MODO_TEMP) {
        snprintf(s, n, "De %d a %d C", (int)TEMP_MIN_C, (int)TEMP_MAX_C);
    } else if (modo == MODO_DIST) {
        snprintf(s, n, "De %d a %d cm", (int)DIST_MIN_CM, (int)DIST_MAX_CM);
    } else {
        snprintf(s, n, "De 0 a 100 %%");
    }
}
const char *nombre_pi[6] = {
    "\xD3ptimo", "Subamortiguado 1", "Subamortiguado 2",
    "Sobreamortiguado", "Libre en C", "Personalizado"
};

/* ---------- Iconos de 24x24 de cada modo ---------- */
void icono_modo(u32 modo, int x, int y)
{
    int f = (int)((cuadro / 4) % 3);
    int cx = x + 12, cy = y + 12, g, i;

    if (modo == MODO_STOP) {
        for (g = 0; g < 8; g++) {
            linea(polar_x(cx, 11, g * 45 + 22), polar_y(cy, 11, g * 45 + 22),
                  polar_x(cx, 11, g * 45 + 67), polar_y(cy, 11, g * 45 + 67));
        }
        relleno(cx - 5, cy - 5, 11, 11, 1);
    } else if (modo == MODO_MANUAL) {       /* onda PWM */
        for (i = 0; i < 2; i++) {
            linea(x + 2 + i * 10, y + 18, x + 2 + i * 10, y + 6);
            linea(x + 2 + i * 10, y + 6, x + 7 + i * 10, y + 6);
            linea(x + 7 + i * 10, y + 6, x + 7 + i * 10, y + 18);
            linea(x + 7 + i * 10, y + 18, x + 12 + i * 10, y + 18);
        }
    } else if (modo == MODO_BOTONES) {      /* + y - */
        marco(x, y + 5, 12, 14);
        marco(x + 12, y + 5, 12, 14);
        relleno(x + 3, y + 11, 6, 2, 1);
        relleno(x + 5, y + 9, 2, 6, 1);
        relleno(x + 15, y + 11, 6, 2, 1);
    } else if (modo == MODO_TEMP) {         /* termometro que sube */
        marco(cx - 4, y, 8, 18);
        disco(cx - 1, y + 18, 5, 1);
        relleno(cx - 2, y + 5 + f * 3, 4, 12 - f * 3, 1);
        linea(cx + 6, y + 3, cx + 8, y + 3);
        linea(cx + 6, y + 7, cx + 8, y + 7);
        linea(cx + 6, y + 11, cx + 8, y + 11);
    } else if (modo == MODO_DIST) {         /* ondas de ultrasonido */
        relleno(x, cy - 6, 4, 13, 1);
        for (i = 0; i <= f; i++) {
            arco(x + 4, cy, 6 + i * 6, -45, 45);
        }
    } else {                                /* mando giratorio */
        arco(cx, cy, 11, -45, 225);
        disco(cx, cy, 7, 1);
        g = 150 - f * 60;
        linea(cx, cy, polar_x(cx, 6, g), polar_y(cy, 6, g));
        for (i = 2; i < 7; i++) {
            punto(polar_x(cx, i, g), polar_y(cy, i, g), 0);
            punto(polar_x(cx, i, g) + 1, polar_y(cy, i, g), 0);
        }
    }
}

/* Puntos de posicion y si la opcion que se mira es la que esta en uso */
static void pie_menu(int activo)
{
    puntos_pagina(32, 26, 6, (int)m.opcion);
    if (activo == 1) {
        relleno(80, 22, 48, 10, 1);
        texto_color(86, 23, "Activo", 0);
    } else {
        texto(74, 23, "Pulsa REG");
    }
}

void pantalla_elegir_modo(void)
{
    char s[24];

    borrar();
    marco(0, 0, 30, 32);
    icono_modo(m.opcion, 3, 4);
    titulo(nombre_modo[m.opcion]);
    detalle_modo(m.opcion, (int)((cuadro / 35) % 2), s, sizeof(s));
    texto(34, 12, s);
    pie_menu((int)(m.opcion == m.modo_app));
}

/* Un parametro con su barra; si esta elegido, el nombre va en blanco */
static void deslizador(int y, const char *nombre, const char *valor,
                       float v, float maximo, int elegido)
{
    if (elegido == 1) {
        relleno(0, y, 128, 9, 1);
        texto_color(4, y + 1, nombre, 0);
        texto_color(124 - 6 * (int)strlen(valor), y + 1, valor, 0);
    } else {
        texto(4, y + 1, nombre);
        texto(124 - 6 * (int)strlen(valor), y + 1, valor);
    }
    barra(2, y + 10, 124, 6, v, maximo);
}

void pantalla_parametros(void)
{
    char a[16], b[16];
    float c = (float)m.consigna_raw / ESCALA_CONSIGNA;

    snprintf(a, sizeof(a), "%d %%", (int)m.duty_manual);
    snprintf(b, sizeof(b), "%d rpm", (int)(c + 0.5f));
    borrar();
    deslizador(0, "Duty manual", a, (float)m.duty_manual, 100.0f, (int)(m.opcion == 0));
    deslizador(16, "Consigna", b, c, RPM_FONDO, (int)(m.opcion == 1));
}

void pantalla_elegir_pi(void)
{
    char s[24];

    borrar();
    marco(0, 0, 30, 32);
    snprintf(s, sizeof(s), "%d", (int)(m.opcion + 1));
    texto_grande(8, 6, s, 16);
    titulo(nombre_pi[m.opcion]);
    if (m.opcion < 5) {
        snprintf(s, sizeof(s), "Kp %.1f  Ki %.0f", presets_kp[m.opcion], presets_ki[m.opcion]);
    } else {
        snprintf(s, sizeof(s), "Kp %.1f  Ki %d", (float)m.kp_raw / 10.0f, (int)m.ki_raw);
    }
    texto(34, 12, s);
    pie_menu((int)(m.opcion == m.modo_pi));
}

void pantalla_ajustar_pi(void)
{
    char a[16], b[16];

    snprintf(a, sizeof(a), "%.1f", (float)m.kp_raw / 10.0f);
    snprintf(b, sizeof(b), "%d", (int)m.ki_raw);
    borrar();
    deslizador(0, "Personalizado Kp", a, (float)m.kp_raw, 50.0f, (int)(m.opcion == 0));
    deslizador(16, "Personalizado Ki", b, (float)m.ki_raw, 100.0f, (int)(m.opcion == 1));
}
