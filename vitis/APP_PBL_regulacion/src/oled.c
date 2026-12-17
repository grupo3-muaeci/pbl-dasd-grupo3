/*
 * oled.c  -  Envio de la imagen al OLED SSD1306 de 128x32 (I2C, axi_iic_1, 0x3C).
 * Todo se dibuja antes en memoria, en fb (4 paginas de 8 filas x 128 columnas,
 * un bit por pixel). oled_enviar() compara fb con lo que ya tiene el OLED
 * (fb_oled) y solo manda los trozos que han cambiado: asi el bucle no se frena.
 */

#include "config.h"
#include "base.h"

u8 fb[4][128];                /* lo que se quiere ver */
static u8 fb_oled[4][128];      /* lo que ya tiene el OLED */
int oled_ok = 0;
static int oled_todo = 1;       /* 1 = enviar la pantalla entera, no solo lo cambiado */
u32 cuadro = 0;                 /* imagenes enviadas: sirve de reloj para las animaciones */

static int oled_cmd(u8 c)
{
    u8 buf[2];

    buf[0] = 0x00;
    buf[1] = c;
    return iic_enviar(IIC_OLED, OLED_DIR, buf, 2, XIIC_STOP);
}

void oled_iniciar(void)
{
    static const u8 seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x1F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x02,
        0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
    };
    u32 i;

    oled_ok = oled_cmd(0xE3);   /* orden vacia: solo mira si contesta */
    if (oled_ok == 0) {
        return;
    }
    for (i = 0; i < sizeof(seq); i++) {
        oled_cmd(seq[i]);
    }
    oled_todo = 1;              /* no se sabe que hay dibujado en el OLED */
}

/* Envia n bytes (12 como mucho, caben en la cola del IP) desde (pagina, col) */
static void oled_trozo(int pagina, int col, int n)
{
    u8 buf[13];

    buf[0] = 0x00;
    buf[1] = (u8)(0xB0 | pagina);
    buf[2] = (u8)(col & 0x0F);
    buf[3] = (u8)(0x10 | (col >> 4));
    if (iic_enviar(IIC_OLED, OLED_DIR, buf, 4, XIIC_STOP) == 0) {
        oled_ok = 0;
        return;
    }
    buf[0] = 0x40;
    memcpy(&buf[1], &fb[pagina][col], (size_t)n);
    if (iic_enviar(IIC_OLED, OLED_DIR, buf, (unsigned)(n + 1), XIIC_STOP) == 0) {
        oled_ok = 0;
        return;
    }
    memcpy(&fb_oled[pagina][col], &fb[pagina][col], (size_t)n);
}

void oled_enviar(void)
{
    static int espera = 0;
    int p, x, n;

    if (oled_ok == 0) {         /* si se desconecta, se reintenta de vez en cuando */
        espera++;
        if (espera >= 25) {
            espera = 0;
            oled_iniciar();
        }
        return;
    }
    for (p = 0; p < 4; p++) {
        x = 0;
        while (x < 128 && oled_ok == 1) {
            if (oled_todo == 0 && fb[p][x] == fb_oled[p][x]) {
                x++;
            } else {
                n = 128 - x;
                if (n > 12) {
                    n = 12;
                }
                oled_trozo(p, x, n);
                x = x + n;
            }
        }
    }
    if (oled_ok == 1) {
        oled_todo = 0;
    }
    cuadro++;
}
