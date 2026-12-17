/* menu.h  -  Pantallas de los menus CONF_APP y CONF_PI (ver menu.c) */

#ifndef MENU_H
#define MENU_H

#include "config.h"

extern const char *nombre_pi[6];

void icono_modo(u32 modo, int x, int y);
void pantalla_elegir_modo(void);
void pantalla_parametros(void);
void pantalla_elegir_pi(void);
void pantalla_ajustar_pi(void);

#endif
