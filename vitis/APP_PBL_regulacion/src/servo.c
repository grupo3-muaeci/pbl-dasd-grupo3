/*
 * servo.c  -  Servo SG90 (MY_IP_SERVO) como velocimetro: 0 rpm a la izquierda,
 * RPM_FONDO a la derecha (SERVO_MIN_GRADOS..SERVO_MAX_GRADOS, ver config.h).
 *
 * El IP my_servo.vhd captura pwm_tope al principio de cada periodo de 20 ms y
 * compara con >=, asi que se puede escribir SERVO_POS en cualquier momento
 * sin esperas ni riesgo de pulsos largos.
 */

#include "config.h"
#include "control.h"

u32 servo_grados = SERVO_MIN_GRADOS;    /* lo ultimo escrito en el IP */

static u32 servo_limitar(int grados)
{
    if (grados < SERVO_MIN_GRADOS) {
        grados = SERVO_MIN_GRADOS;
    }
    if (grados > SERVO_MAX_GRADOS) {
        grados = SERVO_MAX_GRADOS;
    }
    return (u32)grados;
}

/* Unica funcion que cambia la posicion del servo una vez arrancado */
static void servo_escribir(int grados)
{
    u32 g = servo_limitar(grados);

    if (g == servo_grados) {
        return;
    }
    MY_IP_SERVO_mWriteReg(ADDRESS_SERVO, SERVO_POS, g);
    servo_grados = g;
}

static int servo_angulo_de_rpm(float r)
{
    float f = r / RPM_FONDO;

    if (f < 0.0f) {
        f = 0.0f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    if (SERVO_INVERTIR == 1) {
        f = 1.0f - f;
    }
    return SERVO_MIN_GRADOS + (int)(f * (float)(SERVO_MAX_GRADOS - SERVO_MIN_GRADOS) + 0.5f);
}

void servo_iniciar(void)
{
    MY_IP_SERVO_mWriteReg(ADDRESS_SERVO, SERVO_RESET, 1);
    MY_IP_SERVO_mWriteReg(ADDRESS_SERVO, SERVO_TIPO, SERVO_TIPO_SG90);
    servo_grados = servo_limitar(servo_angulo_de_rpm(0.0f));
    MY_IP_SERVO_mWriteReg(ADDRESS_SERVO, SERVO_POS, servo_grados);
    usleep(25000);
    MY_IP_SERVO_mWriteReg(ADDRESS_SERVO, SERVO_RESET, 0);
}

/* Acerca la aguja a las rpm actuales, poco a poco */
void servo_actualizar(void)
{
    int destino = servo_angulo_de_rpm(rpm);
    int actual = (int)servo_grados;
    int dif = destino - actual;

    if (dif > SERVO_PASO_MAX) {
        dif = SERVO_PASO_MAX;
    }
    if (dif < -SERVO_PASO_MAX) {
        dif = -SERVO_PASO_MAX;
    }
    if (dif > 1 || dif < -1 || destino == SERVO_MIN_GRADOS || destino == SERVO_MAX_GRADOS) {
        servo_escribir(actual + dif);
    }
}

/* Angulo de la aguja contado desde la izquierda (0 = 0 rpm): para la pantalla */
int servo_aguja(void)
{
    if (SERVO_INVERTIR == 1) {
        return SERVO_MAX_GRADOS - (int)servo_grados;
    }
    return (int)servo_grados - SERVO_MIN_GRADOS;
}
