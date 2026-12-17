/* base.h  -  Reloj, I2C e inicio de filtros (ver base.c) */

#ifndef BASE_H
#define BASE_H

#include "config.h"

u64 reloj(void);
int iic_libre(u32 base);
int iic_enviar(u32 base, u8 dir, u8 *buf, unsigned n, u8 opcion);
void iniciar_filtro(u32 base, u32 ventana_us);

#endif
