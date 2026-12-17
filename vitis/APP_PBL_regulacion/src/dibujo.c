/*
 * dibujo.c  -  Funciones para pintar en la memoria de imagen (fb). No envian
 * nada: eso lo hace oled_enviar(). Coordenadas: x de 0 a 127, y de 0 a 31,
 * (0, 0) arriba a la izquierda. color 1 = pixel encendido.
 *   Basico: borrar, punto, relleno, linea, marco, barra
 *   Texto:  texto (6x8), texto_grueso (8x8), texto_grande (16x24), con las
 *           fuentes de fonts.c (del profesor)
 *   Curvas: polar_x/y, arco, disco (seno con tabla: sin libreria matematica)
 *   Piezas: barra_vertical, puntos_pagina, titulo, reloj_aguja (velocimetro)
 */

#include "config.h"
#include "oled.h"

extern unsigned char ucFont[];          /* 8x8 y 16x24, fonts.c */
extern unsigned char ucSmallFont[];     /* 6x8, fonts.c */

/* ---------- Dibujo basico ---------- */
void borrar(void)
{
    memset(fb, 0, sizeof(fb));
}

void punto(int x, int y, int color)
{
    if (x < 0 || x > 127 || y < 0 || y > 31) {
        return;
    }
    if (color == 1) {
        fb[y >> 3][x] = (u8)(fb[y >> 3][x] | (1 << (y & 7)));
    } else {
        fb[y >> 3][x] = (u8)(fb[y >> 3][x] & ~(1 << (y & 7)));
    }
}

void relleno(int x, int y, int ancho, int alto, int color)
{
    int i, j;

    for (j = 0; j < alto; j++) {
        for (i = 0; i < ancho; i++) {
            punto(x + i, y + j, color);
        }
    }
}

void linea(int x0, int y0, int x1, int y1)
{
    int dx = x1 - x0, dy = y1 - y0, sx = 1, sy = 1, err, e2;

    if (dx < 0) {
        dx = -dx;
        sx = -1;
    }
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    }
    err = dx - dy;
    while (1) {
        punto(x0, y0, 1);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        e2 = 2 * err;
        if (e2 > -dy) {
            err = err - dy;
            x0 = x0 + sx;
        }
        if (e2 < dx) {
            err = err + dx;
            y0 = y0 + sy;
        }
    }
}

/* Marco con las esquinas redondeadas */
void marco(int x, int y, int ancho, int alto)
{
    linea(x + 2, y, x + ancho - 3, y);
    linea(x + 2, y + alto - 1, x + ancho - 3, y + alto - 1);
    linea(x, y + 2, x, y + alto - 3);
    linea(x + ancho - 1, y + 2, x + ancho - 1, y + alto - 3);
    punto(x + 1, y + 1, 1);
    punto(x + ancho - 2, y + 1, 1);
    punto(x + 1, y + alto - 2, 1);
    punto(x + ancho - 2, y + alto - 2, 1);
}

void barra(int x, int y, int ancho, int alto, float valor, float maximo)
{
    int lleno;

    if (valor < 0.0f) {
        valor = 0.0f;
    }
    if (valor > maximo) {
        valor = maximo;
    }
    lleno = (int)((float)(ancho - 4) * valor / maximo);
    marco(x, y, ancho, alto);
    relleno(x + 2, y + 2, lleno, alto - 4, 1);
}

void texto_color(int x, int y, const char *s, int color)
{
    int i, j, c, marca;

    while (*s != '\0') {
        c = (int)(u8)*s;
        marca = 0;              /* 1 = tilde, 2 = la de la ene */
        if (c == 0xE1) {
            c = 'a';
            marca = 1;
        } else if (c == 0xF3) {
            c = 'o';
            marca = 1;
        } else if (c == 0xD3) {
            c = 'O';
            marca = 1;
        } else if (c == 0xF1) {
            c = 'n';
            marca = 2;
        }
        if (c < 32 || c > 126) {
            c = 32;
        }
        for (i = 0; i < 6; i++) {
            for (j = 0; j < 8; j++) {
                if ((ucSmallFont[c * 6 + i] & (1 << j)) != 0) {
                    punto(x + i, y + j, color);
                }
            }
        }
        if (marca == 1) {
            punto(x + 4, y - 1, color);
            punto(x + 3, y, color);
        }
        if (marca == 2) {
            punto(x + 1, y, color);
            punto(x + 2, y - 1, color);
            punto(x + 3, y, color);
            punto(x + 4, y - 1, color);
        }
        x = x + 6;
        s++;
    }
}

void texto(int x, int y, const char *s)
{
    texto_color(x, y, s, 1);
}

/* Letra gruesa de 8x8 */
void texto_grueso(int x, int y, const char *s, int color)
{
    int i, j;

    while (*s != '\0') {
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 8; j++) {
                if ((ucFont[(u8)*s * 8 + i] & (1 << j)) != 0) {
                    punto(x + i, y + j, color);
                }
            }
        }
        x = x + 8;
        s++;
    }
}

/* Letra grande de 16x24; avance = separacion entre letras */
void texto_grande(int x, int y, const char *s, int avance)
{
    int i, j;

    while (*s != '\0') {
        for (i = 0; i < 16; i++) {
            for (j = 0; j < 24; j++) {
                if ((ucFont[9728 + (u8)*s * 64 + 16 * (j >> 3) + i] & (1 << (j & 7))) != 0) {
                    punto(x + i, y + j, 1);
                }
            }
        }
        x = x + avance;
        s++;
    }
}

/* seno(grados) x 1024, con tabla: asi no hace falta la libreria matematica */
static int seno(int g)
{
    static const int tabla[19] = {
        0, 89, 178, 265, 350, 433, 512, 587, 658, 724,
        784, 839, 887, 928, 962, 989, 1008, 1020, 1024
    };
    int signo = 1;

    g = g % 360;
    if (g < 0) {
        g = g + 360;
    }
    if (g >= 180) {
        g = g - 180;
        signo = -1;
    }
    if (g > 90) {
        g = 180 - g;
    }
    if (g == 90) {
        return signo * 1024;
    }
    return signo * (tabla[g / 5] + (tabla[g / 5 + 1] - tabla[g / 5]) * (g % 5) / 5);
}

static int coseno(int g)
{
    return seno(g + 90);
}

static int redondeo(int v)      /* v / 1024 redondeando */
{
    if (v >= 0) {
        return (v + 512) / 1024;
    }
    return -((-v + 512) / 1024);
}

/* Punto a distancia r del centro; 0 grados = derecha, 90 = arriba */
int polar_x(int cx, int r, int g)
{
    return cx + redondeo(r * coseno(g));
}

int polar_y(int cy, int r, int g)
{
    return cy - redondeo(r * seno(g));
}

void arco(int cx, int cy, int r, int g0, int g1)
{
    int g;

    for (g = g0; g <= g1; g++) {
        punto(polar_x(cx, r, g), polar_y(cy, r, g), 1);
    }
}

void disco(int cx, int cy, int r, int color)
{
    int x, y;

    for (y = -r; y <= r; y++) {
        for (x = -r; x <= r; x++) {
            if (x * x + y * y <= r * r + r / 2) {
                punto(cx + x, cy + y, color);
            }
        }
    }
}

/* Barra de pie, que se llena hacia arriba */
void barra_vertical(int x, int y, int ancho, int alto, float valor, float maximo)
{
    int lleno;

    if (valor < 0.0f) {
        valor = 0.0f;
    }
    if (valor > maximo) {
        valor = maximo;
    }
    lleno = (int)((float)(alto - 4) * valor / maximo);
    marco(x, y, ancho, alto);
    relleno(x + 2, y + alto - 2 - lleno, ancho - 4, lleno, 1);
}

void puntos_pagina(int x, int y, int total, int actual)
{
    int i;

    for (i = 0; i < total; i++) {
        if (i == actual) {
            relleno(x + i * 6, y - 1, 4, 4, 1);
        } else {
            relleno(x + i * 6 + 1, y, 2, 2, 1);
        }
    }
}

/* Franja blanca con el titulo: caben 16 letras */
void titulo(const char *s)
{
    relleno(31, 0, 97, 10, 1);
    texto_color(31 + (97 - 6 * (int)strlen(s)) / 2, 1, s, 0);
}

/* Velocimetro de radio r. f = posicion de la aguja (0 a 1), hasta = trozo de
 * esfera dibujado (0 a 180 grados) */
void reloj_aguja(int cx, int cy, int r, float f, int hasta)
{
    int i, g;

    if (f < 0.0f) {
        f = 0.0f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    arco(cx, cy, r, 180 - hasta, 180);
    for (i = 0; i <= 6; i++) {
        g = 180 - i * 30;
        if (i * 30 <= hasta) {
            linea(polar_x(cx, r - 3, g), polar_y(cy, r - 3, g), polar_x(cx, r - 1, g), polar_y(cy, r - 1, g));
        }
    }
    g = 180 - (int)(f * 180.0f);
    linea(cx, cy, polar_x(cx, r - 9, g), polar_y(cy, r - 9, g));
    linea(cx - 1, cy, polar_x(cx, r - 9, g), polar_y(cy, r - 9, g));
    linea(cx, cy - 1, polar_x(cx, r - 9, g), polar_y(cy, r - 9, g));
    disco(cx, cy, 3, 1);
}
