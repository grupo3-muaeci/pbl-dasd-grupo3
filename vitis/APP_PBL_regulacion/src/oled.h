/* oled.h  -  Memoria de imagen y envio al OLED (ver oled.c) */

#ifndef OLED_H
#define OLED_H

#include "config.h"

extern u8 fb[4][128];
extern int oled_ok;
extern u32 cuadro;

void oled_iniciar(void);
void oled_enviar(void);

#endif
