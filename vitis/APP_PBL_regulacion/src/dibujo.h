/* dibujo.h  -  Pintar puntos, lineas, texto y figuras en fb (ver dibujo.c) */

#ifndef DIBUJO_H
#define DIBUJO_H

#include "config.h"

void borrar(void);
void punto(int x, int y, int color);
void relleno(int x, int y, int ancho, int alto, int color);
void linea(int x0, int y0, int x1, int y1);
void marco(int x, int y, int ancho, int alto);
void barra(int x, int y, int ancho, int alto, float valor, float maximo);
void texto_color(int x, int y, const char *s, int color);
void texto(int x, int y, const char *s);
void texto_grueso(int x, int y, const char *s, int color);
void texto_grande(int x, int y, const char *s, int avance);
int polar_x(int cx, int r, int g);
int polar_y(int cy, int r, int g);
void arco(int cx, int cy, int r, int g0, int g1);
void disco(int cx, int cy, int r, int color);
void barra_vertical(int x, int y, int ancho, int alto, float valor, float maximo);
void puntos_pagina(int x, int y, int total, int actual);
void titulo(const char *s);
void reloj_aguja(int cx, int cy, int r, float f, int hasta);

#endif
