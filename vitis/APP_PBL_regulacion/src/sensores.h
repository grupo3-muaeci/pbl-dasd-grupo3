/* sensores.h  -  Temperatura, distancia y potenciometro (ver sensores.c) */

#ifndef SENSORES_H
#define SENSORES_H

#include "config.h"

extern sensor_t temp, dist, pot;
extern u32 pot_dir;

void pot_buscar(void);
void leer_sensores(void);

#endif
