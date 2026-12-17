/* control.h  -  Modos, consigna, PI y motor (ver control.c) */

#ifndef CONTROL_H
#define CONTROL_H

#include "config.h"

extern modos_t m;
extern float kp, ki, objetivo_rpm, consigna_rpm, rpm;
extern int duty_real, falla_sensor;
extern const float presets_kp[5], presets_ki[5];

void calcular_objetivo(void);
void aplicar_rampa(float dt);
void motor_parar(void);
void motor_arrancar(void);
void elegir_kp_ki(void);
void leer_modos(void);
void leer_motor(void);

#endif
