/*
 * sensores.c  -  Lee los tres sensores en cada vuelta del bucle.
 *   temp  DS18B20 (MY_IP_TEMPERATURA), en C
 *   dist  HC-SR04 (MY_IP_DISTANCIA_DIV), en cm, con mediana de 5 contra ecos falsos
 *   pot   potenciometro con el ADC Grove por I2C (axi_iic_2), en %
 * Cada sensor guarda su valor, si es valido y cuantas lecturas malas lleva:
 * tras FALLOS_MAX seguidas se da por perdido (valido = 0).
 */

#include "config.h"
#include "base.h"

sensor_t temp, dist, pot;
u32 pot_dir = 0;                /* direccion I2C del ADC; 0 = no encontrado */

static void sensor_bien(sensor_t *s, float nuevo, float peso)
{
    if (s->valido == 0) {
        s->valor = nuevo;
    } else {
        s->valor = s->valor + peso * (nuevo - s->valor);
    }
    s->valido = 1;
    s->fallos = 0;
}

static void sensor_mal(sensor_t *s)
{
    s->fallos++;
    if (s->fallos >= FALLOS_MAX) {
        s->fallos = FALLOS_MAX;
        s->valido = 0;
    }
}

/* DS18B20. Sin sensor da 255/15; antes de la primera medida da 0; recien
 * encendido da 85. Todo eso queda fuera del margen admitido. */
static void leer_temperatura(void)
{
    u32 ent  = MY_IP_TEMPERATURA_mReadReg(ADDRESS_TEMP, TEMP_ENTERO) & 0xFF;
    u32 dec  = MY_IP_TEMPERATURA_mReadReg(ADDRESS_TEMP, TEMP_DECIMAL) & 0xF;
    u32 ent2 = MY_IP_TEMPERATURA_mReadReg(ADDRESS_TEMP, TEMP_ENTERO) & 0xFF;

    if (ent != ent2) {
        return;     /* ha cambiado a mitad de lectura: se espera a la siguiente */
    }
    if (ent >= 1 && ent <= 80) {
        sensor_bien(&temp, (float)ent + (float)dec / 16.0f, 1.0f);
    } else {
        sensor_mal(&temp);
    }
}

/* HC-SR04. Se queda con el valor central de las 5 ultimas medidas, que quita
 * los ecos falsos sueltos, y despues suaviza. */
static void leer_distancia(void)
{
    static float ultimas[5];
    static int n = 0, pos = 0;
    float orden[5], aux;
    int i, j;
    u32 us = MY_IP_DISTANCIA_DIV_mReadReg(ADDRESS_DIST, DIST_US);
    float cm = (float)MY_IP_DISTANCIA_DIV_mReadReg(ADDRESS_DIST, DIST_CM_Q16) / Q16;

    if (us == 0 || cm < 2.0f || cm > 400.0f) {
        sensor_mal(&dist);
        return;
    }
    ultimas[pos] = cm;
    pos = (pos + 1) % 5;
    if (n < 5) {
        n++;
    }
    for (i = 0; i < n; i++) {
        orden[i] = ultimas[i];
    }
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            if (orden[j] < orden[i]) {
                aux = orden[i];
                orden[i] = orden[j];
                orden[j] = aux;
            }
        }
    }
    sensor_bien(&dist, orden[n / 2], 0.4f);
}

/* Escribe la configuracion y la vuelve a leer: asi se sabe que es el ADC */
static int pot_probar(u8 dir)
{
    u8 buf[2];

    buf[0] = ADC_REG_CONFIG;
    buf[1] = ADC_CONFIG_AUTO;
    if (iic_enviar(IIC_POT, dir, buf, 2, XIIC_STOP) == 0) {
        return 0;
    }
    buf[0] = ADC_REG_CONFIG;
    if (iic_libre(IIC_POT) == 0 ||
        iic_enviar(IIC_POT, dir, buf, 1, XIIC_REPEATED_START) == 0) {
        return 0;
    }
    if (XIic_Recv(IIC_POT, dir, buf, 1, XIIC_STOP) != 1) {
        XIic_WriteReg(IIC_POT, XIIC_RESETR_OFFSET, XIIC_RESET_MASK);
        return 0;
    }
    if (buf[0] == ADC_CONFIG_AUTO) {
        return 1;
    }
    return 0;
}

void pot_buscar(void)
{
    u32 d;

    pot_dir = 0;
    for (d = POT_DIR_INI; d <= POT_DIR_FIN; d++) {
        if (iic_libre(IIC_POT) == 0) {
            return;     /* bus sin pull-ups o mal cableado */
        }
        if (pot_probar((u8)d) == 1) {
            pot_dir = d;
            return;
        }
    }
}

static void leer_potenciometro(void)
{
    static int espera = 0;
    u8 buf[2];
    float pct;

    if (pot_dir == 0) {
        sensor_mal(&pot);
        espera++;
        if (espera >= 50) {     /* se vuelve a buscar cada pocos segundos */
            espera = 0;
            pot_buscar();
        }
        return;
    }
    buf[0] = ADC_REG_RESULT;
    if (iic_libre(IIC_POT) == 0 ||
        iic_enviar(IIC_POT, (u8)pot_dir, buf, 1, XIIC_REPEATED_START) == 0) {
        sensor_mal(&pot);
    } else if (XIic_Recv(IIC_POT, (u8)pot_dir, buf, 2, XIIC_STOP) != 2) {
        XIic_WriteReg(IIC_POT, XIIC_RESETR_OFFSET, XIIC_RESET_MASK);
        sensor_mal(&pot);
    } else {
        pct = (float)(((buf[0] & 0x0F) << 8) | buf[1]) * 100.0f / POT_RAW_MAX;
        if (pct > 100.0f) {
            pct = 100.0f;
        }
        sensor_bien(&pot, pct, 0.4f);
    }
    if (pot.valido == 0) {
        pot_dir = 0;
    }
}

void leer_sensores(void)
{
    leer_temperatura();
    leer_distancia();
    leer_potenciometro();
}
