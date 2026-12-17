/* servo.h  -  Velocimetro con el servo (ver servo.c) */

#ifndef SERVO_H
#define SERVO_H

#include "config.h"

extern u32 servo_grados;

void servo_iniciar(void);
void servo_actualizar(void);
int servo_aguja(void);

#endif
