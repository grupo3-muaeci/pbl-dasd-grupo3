/*
 * control.c  -  El nucleo del control del motor.
 *   leer_modos()        copia los registros del IP de modos en "m"
 *   leer_motor()        rpm medidas (IP Hall, Q16.16) y duty aplicado
 *   elegir_kp_ki()      Kp y Ki del preset elegido (PI1..PI5) o los de PI6
 *   calcular_objetivo() rpm a las que hay que llegar segun el modo y su sensor
 *   aplicar_rampa()     acerca la consigna al objetivo poco a poco y la manda al PI
 *   motor_arrancar/parar al entrar y salir de EJECUCION
 * El duty lo elige el IP MUX_DUTY por hardware: modo 0 -> 0 %, modo 1 -> duty
 * manual, resto -> salida del PI.
 */

#include "config.h"
#include "sensores.h"

modos_t m;                      /* lo que dice el gestor de modos */
float kp, ki;                   /* los que se estan usando */
float objetivo_rpm;             /* a donde tiene que llegar la consigna */
float consigna_rpm;             /* la que se manda al PI (con rampa) */
float rpm;                      /* medidas por el IP Hall */
int   duty_real;                /* duty que aplica el driver, en % */
int   falla_sensor;             /* 1 = el sensor del modo activo no responde */

/* Kp y Ki de PI1 a PI5 (PI6 = los que se ajustan en el menu) */
const float presets_kp[5] = { 1.44f, 0.994f, 0.813f, 3.96f, 2.00f};
const float presets_ki[5] = { 16.0f, 10.6f, 18.6f, 2.36f, 10.00f};

/* Reparte [x_min, x_max] en [CONSIGNA_MIN, CONSIGNA_MAX], sin salirse */
static float escalar(float x, float x_min, float x_max)
{
    float f = (x - x_min) / (x_max - x_min);

    if (f < 0.0f) {
        f = 0.0f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    return CONSIGNA_MIN_RPM + f * (CONSIGNA_MAX_RPM - CONSIGNA_MIN_RPM);
}

static float consigna_de(const sensor_t *s, float x_min, float x_max)
{
    if (s->valido == 0) {
        falla_sensor = 1;
        return 0.0f;
    }
    return escalar(s->valor, x_min, x_max);
}

void calcular_objetivo(void)
{
    falla_sensor = 0;
    objetivo_rpm = 0.0f;
    if (m.modo_app == MODO_BOTONES) {
        objetivo_rpm = (float)m.consigna_raw / ESCALA_CONSIGNA;
    } else if (m.modo_app == MODO_TEMP) {
        objetivo_rpm = consigna_de(&temp, TEMP_MIN_C, TEMP_MAX_C);
    } else if (m.modo_app == MODO_DIST) {
        objetivo_rpm = consigna_de(&dist, DIST_MIN_CM, DIST_MAX_CM);
    } else if (m.modo_app == MODO_POT) {
        objetivo_rpm = consigna_de(&pot, 0.0f, 100.0f);
    }
}

void aplicar_rampa(float dt)
{
    float paso = RAMPA_RPM_POR_S * dt;
    float dif = objetivo_rpm - consigna_rpm;

    if (dif > paso) {
        dif = paso;
    }
    if (dif < -paso) {
        dif = -paso;
    }
    consigna_rpm = consigna_rpm + dif;
    Xil_Out32(ADDRESS_REG_PI + CONSIGNA_REG_PI, (u32)(consigna_rpm * Q16));
}

void motor_parar(void)
{
    MY_IP_DC_REG_DIV_mWriteReg(ADDRESS_DC_REG, RESET_DC_REG, 1);
    Xil_Out32(ADDRESS_REG_PI + ENABLE_REG_PI, 0);
    Xil_Out32(ADDRESS_REG_PI + CONSIGNA_REG_PI, 0);
    consigna_rpm = 0.0f;
}

void motor_arrancar(void)
{
    /* Pulso de reset: vacia la integral del PI */
    Xil_Out32(ADDRESS_REG_PI + RESET_REG_PI, 1);
    usleep(10);
    Xil_Out32(ADDRESS_REG_PI + RESET_REG_PI, 0);
    Xil_Out32(ADDRESS_REG_PI + KP_REG_PI, (u32)(kp * Q16));
    Xil_Out32(ADDRESS_REG_PI + KI_REG_PI, (u32)(ki * Q16));
    consigna_rpm = 0.0f;        /* la rampa empieza siempre desde 0 */
    Xil_Out32(ADDRESS_REG_PI + CONSIGNA_REG_PI, 0);
    if (m.modo_app >= MODO_BOTONES) {
        Xil_Out32(ADDRESS_REG_PI + ENABLE_REG_PI, 1);
    } else {
        Xil_Out32(ADDRESS_REG_PI + ENABLE_REG_PI, 0);
    }
    MY_IP_DC_REG_DIV_mWriteReg(ADDRESS_DC_REG, RESET_DC_REG, 0);
}

void elegir_kp_ki(void)
{
    if (m.modo_pi < 5) {
        kp = presets_kp[m.modo_pi];
        ki = presets_ki[m.modo_pi];
    } else {
        kp = (float)m.kp_raw / 10.0f;
        ki = (float)m.ki_raw;
    }
    Xil_Out32(ADDRESS_REG_PI + KP_REG_PI, (u32)(kp * Q16));
    Xil_Out32(ADDRESS_REG_PI + KI_REG_PI, (u32)(ki * Q16));
}

void leer_modos(void)
{
    m.estado       = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_ESTADO) & 0x3;
    m.opcion       = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_OPCION) & 0x7;
    m.modo_app     = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_APP) & 0x7;
    m.modo_pi      = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_PI) & 0x7;
    m.menu_vis     = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_VIS) & 0x7;
    m.consigna_raw = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_CONSIGNA);
    m.duty_manual  = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_DUTY);
    m.kp_raw       = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_KP);
    m.ki_raw       = MY_IP_MODOS_V2_mReadReg(ADDRESS_MODOS, MODOS_KI);
    /* Estos tres indexan tablas: nunca pueden pasar de 5 */
    if (m.opcion > 5) {
        m.opcion = 5;
    }
    if (m.modo_app > 5) {
        m.modo_app = 0;
    }
    if (m.modo_pi > 5) {
        m.modo_pi = 5;
    }
}

void leer_motor(void)
{
    rpm = (float)MY_IP_HALL_REG_mReadReg(ADDRESS_HALL_REG, RPM_MEDIO_HALL_REG) / Q16;
    duty_real = 0;
    if (m.estado == EST_EJECUCION) {
        duty_real = (int)MY_IP_DC_REG_DIV_mReadReg(ADDRESS_DC_REG, DUTY_CYCLE_DC_REG);
    }
}
