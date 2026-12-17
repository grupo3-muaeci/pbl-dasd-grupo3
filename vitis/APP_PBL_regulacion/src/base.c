/*
 * base.c  -  Utilidades de bajo nivel que usan varios modulos:
 *   reloj()          tiempo en tics del contador de 64 bits del ARM (GTIMER_MHZ tics = 1 us)
 *   iic_libre/enviar envio por I2C que no se queda colgado si el bus falla
 *   iniciar_filtro() reset y ventana de un MY_IP_FILTRO_4 (Hall y botones)
 */

#include "config.h"

u64 reloj(void)
{
    u32 alto, bajo, alto2;

    do {
        alto  = Xil_In32(GTIMER_BASE + 4);
        bajo  = Xil_In32(GTIMER_BASE);
        alto2 = Xil_In32(GTIMER_BASE + 4);
    } while (alto != alto2);
    return ((u64)alto << 32) | bajo;
}

int iic_libre(u32 base)
{
    if ((XIic_ReadReg(base, XIIC_SR_REG_OFFSET) & XIIC_SR_BUS_BUSY_MASK) != 0) {
        return 0;
    }
    return 1;
}

int iic_enviar(u32 base, u8 dir, u8 *buf, unsigned n, u8 opcion)
{
    if (opcion == XIIC_STOP && iic_libre(base) == 0) {
        return 0;
    }
    if (XIic_Send(base, dir, buf, n, opcion) == n) {
        return 1;
    }
    /* El dato no enviado se queda en la cola del IP: se vacia con un reset */
    XIic_WriteReg(base, XIIC_RESETR_OFFSET, XIIC_RESET_MASK);
    return 0;
}

void iniciar_filtro(u32 base, u32 ventana_us)
{
    MY_IP_FILTRO_4_mWriteReg(base, RESET_FILTRO, 1);
    usleep(100);
    MY_IP_FILTRO_4_mWriteReg(base, RESET_FILTRO, 0);
    usleep(100);
    MY_IP_FILTRO_4_mWriteReg(base, VENTANA_FILTRO, ventana_us);
    usleep(100);
}
