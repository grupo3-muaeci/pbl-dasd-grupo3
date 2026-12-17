/*
 * config.h  -  Grupo 3, DASD. Lo que comparten todos los modulos.
 *
 *   1. AJUSTES: lo normal es querer cambiar algo de aqui (rangos, servo, juego).
 *   2. DIRECCIONES: base de cada IP (de xparameters.h) y offsets de sus registros.
 *   3. TIPOS: sensor_t (un sensor) y modos_t (lo que dice el IP de modos).
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xil_types.h"
#include "xil_io.h"
#include "xparameters.h"
#include "xiic_l.h"
#include "sleep.h"

#include "MY_IP_DC_REG_DIV.h"
#include "MY_IP_DISTANCIA_DIV.h"
#include "MY_IP_FILTRO_4.h"
#include "MY_IP_HALL_REG.h"
#include "MY_IP_MODOS_V2.h"
#include "MY_IP_SERVO.h"
#include "MY_IP_TEMPERATURA.h"

/* =====================================================================
 * 1. AJUSTES
 * ===================================================================== */
#define CONSIGNA_MIN_RPM    20.0f   /* consigna cuando el sensor esta en su minimo */
#define CONSIGNA_MAX_RPM    100.0f  /* consigna cuando el sensor esta en su maximo */
#define RAMPA_RPM_POR_S     40.0f   /* la consigna cambia como mucho a este ritmo */

#define TEMP_MIN_C          22.0f
#define TEMP_MAX_C          32.0f
#define DIST_MIN_CM         3.0f
#define DIST_MAX_CM         180.0f

/* Tension que alimenta el potenciometro, en mV (3300 o 5000). El modulo Grove
 * divide la senal entre 2 y el ADC llega a 3,0 V, asi que el tope depende de ella. */
#define POT_ALIM_MV         3300

/* Servo (velocimetro): 0 rpm -> izquierda, RPM_FONDO -> derecha, 180 grados.
 * Si el SG90 zumba o se atasca en un extremo, cerrar un poco (p. ej. 5 y 175). */
#define SERVO_MIN_GRADOS    0
#define SERVO_MAX_GRADOS    145
#define SERVO_PASO_MAX      8       /* grados por vuelta de bucle, para ir suave */
#define SERVO_INVERTIR      1       /* 1 = 0 rpm en 180 grados; asi la aguja va de izquierda a derecha */

#define RPM_FONDO           120.0f  /* fondo de escala del velocimetro y las graficas */
#define DIR_MOTOR           1
#define FREQ_PWM_HZ         500
#define VENTANA_HALL_US     100
#define VENTANA_BTN_US      10000
#define ESCALA_CONSIGNA     25.0f   /* registro 0..3000 -> 0..120 rpm */
#define Q16                 65536.0f
#define PERIODO_BUCLE_US    40000
#define FALLOS_MAX          10      /* lecturas malas seguidas para dar el sensor por perdido */

/* Juego del modo LIBRE (juego.c). Distancias en pixeles, tiempos en s. */
#define JUEGO_SALTO         -45.0f  /* px/s: velocidad al pulsar + (negativo = sube) */
#define JUEGO_VEL_MAX       70.0f   /* px/s: tope de la velocidad vertical */
#define JUEGO_HUECO         16      /* alto del hueco entre el tubo de arriba y el de abajo */
/* Velocidad de los tubos: la da el potenciometro (0 a 100 %) */
#define JUEGO_VEL_MIN_TUBO  10.0f   /* px/s con el potenciometro a 0 % */
#define JUEGO_VEL_MAX_TUBO  200.0f  /* px/s con el potenciometro a 100 % (90 era muy lento) */
#define JUEGO_VEL_SIN_POT   30.0f   /* px/s si el potenciometro no responde */
/* Separacion entre tubos: la da el sensor de distancia (mano cerca = tubos juntos) */
#define JUEGO_DIST_MIN_CM   10.0f
#define JUEGO_DIST_MAX_CM   40.0f
#define JUEGO_SEP_MIN       40.0f   /* px entre tubos con la mano a JUEGO_DIST_MIN_CM o menos */
#define JUEGO_SEP_MAX       100.0f  /* px entre tubos a JUEGO_DIST_MAX_CM o mas */
#define JUEGO_SEP_SIN_DIST  60.0f   /* px si el sensor de distancia no responde */
/* Gravedad: la da el sensor de temperatura (mas calor = cae mas rapido).
 * Con el dedo, el DS18B20 sube 1 o 2 C en unos segundos: el efecto es lento. */
#define JUEGO_TEMP_MIN_C    25.0f
#define JUEGO_TEMP_MAX_C    32.0f
#define JUEGO_GRAV_MIN      120.0f  /* px/s2 a JUEGO_TEMP_MIN_C o menos */
#define JUEGO_GRAV_MAX      260.0f  /* px/s2 a JUEGO_TEMP_MAX_C o mas */
#define JUEGO_GRAV_SIN_TEMP 170.0f  /* px/s2 si el sensor de temperatura no responde */

/* =====================================================================
 * 2. DIRECCIONES Y REGISTROS
 * ===================================================================== */
#define ADDRESS_DC_REG      XPAR_MY_IP_DC_REG_DIV_0_BASEADDR
#define RESET_DC_REG        MY_IP_DC_REG_DIV_S00_AXI_SLV_REG0_OFFSET
#define DIRECCION_DC_REG    MY_IP_DC_REG_DIV_S00_AXI_SLV_REG1_OFFSET
#define FREQ_PWM_DC_REG     MY_IP_DC_REG_DIV_S00_AXI_SLV_REG3_OFFSET
#define DUTY_CYCLE_DC_REG   MY_IP_DC_REG_DIV_S00_AXI_SLV_REG5_OFFSET

#define ADDRESS_HALL_REG    XPAR_MY_IP_HALL_REG_0_BASEADDR
#define RESET_HALL_REG      MY_IP_HALL_REG_S00_AXI_SLV_REG0_OFFSET
#define RPM_MEDIO_HALL_REG  MY_IP_HALL_REG_S00_AXI_SLV_REG1_OFFSET

#define RESET_FILTRO        MY_IP_FILTRO_4_S00_AXI_SLV_REG0_OFFSET
#define VENTANA_FILTRO      MY_IP_FILTRO_4_S00_AXI_SLV_REG1_OFFSET
#define SALIDA_FILTRO       MY_IP_FILTRO_4_S00_AXI_SLV_REG2_OFFSET     /* 1 = pulsado */
#define ADDRESS_BTN_SALTO   XPAR_MY_IP_FILTRO_4_2_BASEADDR  /* boton + (btn_mas, BTN2) */

#define ADDRESS_REG_PI      XPAR_REG_PI_G3_AW_0_BASEADDR
#define RESET_REG_PI        0x000
#define ENABLE_REG_PI       0x004
#define CONSIGNA_REG_PI     0x100
#define KP_REG_PI           0x104
#define KI_REG_PI           0x108

#define ADDRESS_MODOS       XPAR_MY_IP_MODOS_V2_0_BASEADDR
#define MODOS_INICIO        0x00
#define MODOS_ESTADO        0x04
#define MODOS_OPCION        0x08
#define MODOS_APP           0x0C
#define MODOS_PI            0x10
#define MODOS_VIS           0x14
#define MODOS_CONSIGNA      0x18
#define MODOS_DUTY          0x1C
#define MODOS_KP            0x20
#define MODOS_KI            0x24

#define ADDRESS_SERVO       XPAR_MY_IP_SERVO_0_BASEADDR
#define SERVO_RESET         MY_IP_SERVO_S00_AXI_SLV_REG0_OFFSET
#define SERVO_POS           MY_IP_SERVO_S00_AXI_SLV_REG1_OFFSET
#define SERVO_TIPO          MY_IP_SERVO_S00_AXI_SLV_REG3_OFFSET
#define SERVO_TIPO_SG90     1

#define ADDRESS_TEMP        XPAR_MY_IP_TEMPERATURA_0_BASEADDR
#define TEMP_ENTERO         MY_IP_TEMPERATURA_S00_AXI_SLV_REG0_OFFSET
#define TEMP_DECIMAL        MY_IP_TEMPERATURA_S00_AXI_SLV_REG1_OFFSET

#define ADDRESS_DIST        XPAR_MY_IP_DISTANCIA_DIV_0_BASEADDR
#define DIST_RESET          MY_IP_DISTANCIA_DIV_S00_AXI_SLV_REG0_OFFSET
#define DIST_US             MY_IP_DISTANCIA_DIV_S00_AXI_SLV_REG1_OFFSET
#define DIST_CM_Q16         MY_IP_DISTANCIA_DIV_S00_AXI_SLV_REG2_OFFSET

/* Buses I2C: 0 = INA219, 1 = OLED (Y16/Y17), 2 = potenciometro (W18/W19) */
#define IIC_OLED            XPAR_AXI_IIC_1_BASEADDR
#define OLED_DIR            0x3C
#define IIC_POT             XPAR_AXI_IIC_2_BASEADDR
#define POT_DIR_INI         0x50    /* Grove I2C ADC: de fabrica 0x50 */
#define POT_DIR_FIN         0x5A
#define ADC_REG_RESULT      0x00
#define ADC_REG_CONFIG      0x02
#define ADC_CONFIG_AUTO     0x20    /* conversion automatica y continua */
#define POT_RAW_MAX         ((float)POT_ALIM_MV * 4095.0f / 6000.0f)

/* Contador de 64 bits del ARM: va a CPU/2 = 325 MHz */
#define GTIMER_BASE         XPAR_GLOBAL_TIMER_BASEADDR
#define GTIMER_MHZ          (XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2000000)

#define EST_CONF_APP        0
#define EST_LIBRE           1
#define EST_CONF_PI         2
#define EST_EJECUCION       3

#define MODO_STOP           0
#define MODO_MANUAL         1
#define MODO_BOTONES        2
#define MODO_TEMP           3
#define MODO_DIST           4
#define MODO_POT            5

/* =====================================================================
 * 3. TIPOS
 * ===================================================================== */
typedef struct {
    float valor;    /* valor ya filtrado, en sus unidades */
    int   valido;   /* 1 si se puede usar */
    int   fallos;   /* lecturas malas seguidas */
} sensor_t;

typedef struct {
    u32 estado, opcion, modo_app, modo_pi, menu_vis;
    u32 consigna_raw, duty_manual, kp_raw, ki_raw;
} modos_t;

#endif
