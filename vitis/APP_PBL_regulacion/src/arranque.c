/*
 * arranque.c  -  Puesta en marcha con pantalla de carga.
 * Primero para el motor (seguridad). Despues el telon con "GRUPO 3" y una
 * barra de carga: cada paso inicia de verdad su parte (filtros, motor y Hall,
 * gestor de modos y PI, servo, potenciometro y sensores). Al final, un
 * resumen con los sensores que responden.
 */

#include "config.h"
#include "base.h"
#include "sensores.h"
#include "control.h"
#include "servo.h"
#include "oled.h"
#include "dibujo.h"

/* Solo deja ver las columnas a menos de "medio" del centro (efecto telon) */
static void telon(int medio)
{
    if (medio < 64) {
        relleno(0, 0, 64 - medio, 32, 0);
        relleno(64 + medio, 0, 64 - medio, 32, 0);
        relleno(64 - medio, 0, 1, 32, 1);
        relleno(63 + medio, 0, 1, 32, 1);
    }
}

static void intro(void)
{
    int paso;

    /* Se abre el telon con el nombre del grupo */
    for (paso = 4; paso <= 64; paso = paso + 5) {
        borrar();
        texto_grande(9, 6, "GRUPO 3", 16);
        linea(9, 1, 118, 1);
        linea(9, 30, 118, 30);
        telon(paso);
        oled_enviar();
        usleep(10000);
    }
    borrar();
    texto_grande(9, 6, "GRUPO 3", 16);
    linea(9, 1, 118, 1);
    linea(9, 30, 118, 30);
    oled_enviar();
    usleep(1300000);
}

/* Anima la barra desde el porcentaje anterior hasta pct */
static void carga(const char *que, int pct)
{
    static int actual = 0;
    char s[24];

    while (actual < pct) {
        actual = actual + 3;
        if (actual > pct) {
            actual = pct;
        }
        borrar();
        reloj_aguja(22, 30, 22, (float)actual / 100.0f, 180);
        texto(50, 1, que);
        texto(50, 12, "Cargando");
        snprintf(s, sizeof(s), "%d%%", actual);
        texto(128 - 6 * (int)strlen(s), 12, s);
        barra(50, 23, 78, 9, (float)actual, 100.0f);
        oled_enviar();
        usleep(20000);
    }
}

/* Etiqueta OK si el sensor responde; FALTA si no */
static void fila_resumen(int y, const char *nombre, int bien)
{
    texto(2, y + 1, nombre);
    if (bien == 1) {
        relleno(102, y + 2, 26, 5, 1);      /* tres trozos: puntas redondeadas */
        relleno(103, y + 1, 24, 7, 1);
        relleno(104, y, 22, 9, 1);
        texto_color(109, y + 1, "OK", 0);
    } else {
        texto(98, y + 1, "FALTA");
    }
}

static void pantalla_resumen(void)
{
    borrar();
    fila_resumen(0, "Temperatura", temp.valido);
    fila_resumen(11, "Distancia", dist.valido);
    fila_resumen(22, "Potenci\xF3metro", pot.valido);
    oled_enviar();
    usleep(1800000);
}

/* Las barras no son de adorno: cada paso inicia de verdad su parte */
void arranque(void)
{
    int i;

    /* Lo primero, por seguridad: motor parado */
    motor_parar();
    /* Contador de tiempo en marcha (si ya lo estaba, no cambia nada) */
    Xil_Out32(GTIMER_BASE + 8, Xil_In32(GTIMER_BASE + 8) | 1);

    MY_IP_DISTANCIA_DIV_mWriteReg(ADDRESS_DIST, DIST_RESET, 1);
    usleep(10);
    MY_IP_DISTANCIA_DIV_mWriteReg(ADDRESS_DIST, DIST_RESET, 0);

    oled_iniciar();
    intro();

    iniciar_filtro(XPAR_MY_IP_FILTRO_4_0_BASEADDR, VENTANA_HALL_US);
    iniciar_filtro(XPAR_MY_IP_FILTRO_4_1_BASEADDR, VENTANA_HALL_US);
    iniciar_filtro(XPAR_MY_IP_FILTRO_4_2_BASEADDR, VENTANA_BTN_US);
    iniciar_filtro(XPAR_MY_IP_FILTRO_4_3_BASEADDR, VENTANA_BTN_US);
    iniciar_filtro(XPAR_MY_IP_FILTRO_4_4_BASEADDR, VENTANA_BTN_US);
    iniciar_filtro(XPAR_MY_IP_FILTRO_4_5_BASEADDR, VENTANA_BTN_US);
    carga("Filtros", 15);

    MY_IP_DC_REG_DIV_mWriteReg(ADDRESS_DC_REG, DIRECCION_DC_REG, DIR_MOTOR);
    MY_IP_DC_REG_DIV_mWriteReg(ADDRESS_DC_REG, FREQ_PWM_DC_REG, FREQ_PWM_HZ);
    MY_IP_HALL_REG_mWriteReg(ADDRESS_HALL_REG, RESET_HALL_REG, 1);
    usleep(10);
    MY_IP_HALL_REG_mWriteReg(ADDRESS_HALL_REG, RESET_HALL_REG, 0);
    carga("Motor y Hall", 30);

    MY_IP_MODOS_V2_mWriteReg(ADDRESS_MODOS, MODOS_INICIO, 1);
    usleep(100);
    MY_IP_MODOS_V2_mWriteReg(ADDRESS_MODOS, MODOS_INICIO, 0);
    leer_modos();
    elegir_kp_ki();
    carga("Regulador PI", 45);

    servo_iniciar();
    carga("Servomotor", 60);

    pot_buscar();
    carga("Potenci\xF3metro", 75);

    for (i = 0; i < 12; i++) {
        leer_sensores();
        usleep(60000);
    }
    carga("Sensores", 100);
    for (i = 0; i < 25 && temp.valido == 0; i++) {    /* el DS18B20 tarda en dar la 1a medida */
        leer_sensores();
        usleep(60000);
    }
    pantalla_resumen();
}
