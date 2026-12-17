/*
 * main.c  -  Grupo 3, Diseno Avanzado de Sistemas Digitales
 * PYNQ-Z2, Vitis standalone
 *
 * Control de velocidad de un motor DC con menu en el OLED (128x32).
 * Hardware: XSA_PBL_regulacion.xsa (proyecto de Vivado regulacion_motor_dc).
 *
 * Switches sw[1:0] (los gestiona MY_IP_MODOS_V2):
 *   00 CONF_APP   elegir modo, o editar duty y consigna
 *   01 LIBRE      juego Flappy Bird en el OLED, motor parado (juego.c)
 *   10 CONF_PI    elegir PI1..PI6, o editar Kp y Ki (solo los usa PI6)
 *   11 EJECUCION  el motor funciona; VIS cambia entre 5 pantallas
 *
 * Modos y quien manda en el motor:
 *   0 STOP         parado
 *   1 MANUAL       duty con los botones + y - (lazo abierto)
 *   2 BOTONES      consigna con los botones + y -     (0 a RPM_FONDO)
 *   3 TEMPERATURA  DS18B20:  TEMP_MIN_C a TEMP_MAX_C   -> CONSIGNA_MIN_RPM a CONSIGNA_MAX_RPM
 *   4 DISTANCIA    HC-SR04:  DIST_MIN_CM a DIST_MAX_CM -> CONSIGNA_MIN_RPM a CONSIGNA_MAX_RPM
 *   5 POTENCIOMETRO Grove:    0 a 100 %                -> CONSIGNA_MIN_RPM a CONSIGNA_MAX_RPM
 *   (los rangos estan en config.h; el menu los muestra con esos mismos valores)
 * Si el sensor del modo activo falla, la consigna baja a 0.
 *
 * Servo SG90: velocimetro. 0 a 120 rpm -> 180 grados, de izquierda a derecha.
 *
 * Modulos (cada uno con su .h):
 *   config.h     ajustes, direcciones de los IP y tipos
 *   base.c       reloj, I2C y filtros
 *   sensores.c   temperatura, distancia y potenciometro
 *   control.c    gestor de modos, consigna con rampa, PI y motor
 *   servo.c      velocimetro con el servo
 *   oled.c       envio de la imagen al OLED
 *   dibujo.c     puntos, lineas, texto y figuras
 *   arranque.c   puesta en marcha con pantalla de carga
 *   menu.c       pantallas de CONF_APP y CONF_PI
 *   ejecucion.c  las 5 pantallas de EJECUCION
 *   juego.c      Flappy Bird del modo LIBRE
 * Tambien hace falta en src: fonts.c (el del profesor), platform.c/.h y lscript.ld.
 */

#include "config.h"
#include "platform.h"
#include "base.h"
#include "sensores.h"
#include "control.h"
#include "servo.h"
#include "oled.h"
#include "arranque.h"
#include "menu.h"
#include "ejecucion.h"
#include "juego.h"

/* Elige la pantalla segun el estado (switches) y VIS, y la envia al OLED */
static void dibujar(void)
{
    if (m.estado == EST_CONF_APP) {
        if (m.menu_vis == 0) {
            pantalla_elegir_modo();
        } else {
            pantalla_parametros();
        }
    } else if (m.estado == EST_CONF_PI) {
        if (m.menu_vis == 0) {
            pantalla_elegir_pi();
        } else {
            pantalla_ajustar_pi();
        }
    } else if (m.estado == EST_LIBRE) {
        juego_dibujar();
    } else if (m.menu_vis == 0) {
        ejec_modo();
    } else if (m.menu_vis == 1) {
        ejec_velocimetro();
    } else if (m.menu_vis == 2) {
        ejec_pi();
    } else if (m.menu_vis == 3) {
        ejec_grafica();
    } else {
        ejec_sensores();
    }
    oled_enviar();
}

/* Terminal (115200): una linea cada vez que cambia algo del gestor de modos */
static void terminal_resumen(void)
{
    static const char *modo_ascii[6] = {
        "Parado", "Manual", "Botones", "Temperatura", "Distancia", "Potenciometro"
    };
    static const char *nombre_estado[4] = { "CONF_APP", "LIBRE", "CONF_PI", "EJECUCION" };

    printf("%-9s | %-13s | PI%d Kp=%.1f Ki=%.0f | obj=%.1f rpm=%.1f duty=%d | "
           "T=%.1f(%d) D=%.1f(%d) P=%.0f(%d) | servo=%d\r\n",
           nombre_estado[m.estado], modo_ascii[m.modo_app], (int)(m.modo_pi + 1), kp, ki,
           objetivo_rpm, rpm, duty_real,
           temp.valor, temp.valido, dist.valor, dist.valido, pot.valor, pot.valido,
           (int)servo_grados);
}

/* Bucle principal: cada PERIODO_BUCLE_US lee, decide, mueve y dibuja */
int main()
{
    modos_t antes;
    u64 t, t_ant;
    u32 estado_ant;
    float dt;

    init_platform();
    printf("\r\nGrupo 3 - Control de motor DC\r\n");
    arranque();
    if (oled_ok == 0) {
        printf("OLED: no responde en 0x3C (bus AXI_IIC_1)\r\n");
    }
    if (pot_dir == 0) {
        printf("Potenciometro: no responde entre 0x50 y 0x5A (bus AXI_IIC_2)\r\n");
    } else {
        printf("Potenciometro: encontrado en 0x%02X\r\n", (unsigned int)pot_dir);
    }

    leer_modos();
    antes = m;
    estado_ant = EST_LIBRE;     /* si ya arranca con sw=11, se nota el cambio */
    t_ant = reloj();

    while (1) {
        t = reloj();
        dt = (float)(u32)((t - t_ant) / GTIMER_MHZ) / 1000000.0f;
        t_ant = t;
        if (dt > 0.5f) {
            dt = 0.5f;
        }

        leer_modos();
        leer_sensores();
        leer_motor();

        if (m.modo_pi != antes.modo_pi || m.kp_raw != antes.kp_raw || m.ki_raw != antes.ki_raw) {
            elegir_kp_ki();
        }
        calcular_objetivo();

        if (m.estado != estado_ant || m.modo_app != antes.modo_app) {
            if (m.estado == EST_EJECUCION) {
                graf_borrar();
                motor_arrancar();
            } else {
                motor_parar();
            }
        }
        estado_ant = m.estado;

        if (m.estado == EST_EJECUCION) {
            if (m.modo_app >= MODO_BOTONES) {
                aplicar_rampa(dt);
            }
            graf_guardar();
        }
        if (m.estado == EST_LIBRE) {
            juego_actualizar(dt);   /* el motor sigue parado: solo el juego */
        } else {
            juego_salir();
        }
        servo_actualizar();
        dibujar();

        if (memcmp(&m, &antes, sizeof(m)) != 0) {
            terminal_resumen();
        }
        antes = m;
        usleep(PERIODO_BUCLE_US);
    }

    cleanup_platform();
    return 0;
}
