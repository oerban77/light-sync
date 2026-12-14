/* uart.c - UART0 KL25Z, polling, tanpa interrupt.
 * Clock UART0 = FLL (SIM_SOPT2 UART0SRC=01, parameter uart_src=1).
 * Baud 115200, OSR 12 (UART0_C4 = 11):
 * SBR = uart_clk / (12*115200), dibulatkan ke terdekat.
 *   FLL 40 MHz -> SBR 29 (114943 baud, error -0,22%).
 *   FLL 47,97 MHz (fallback internal) -> SBR 35 (114220 baud, -0,85%).
 * v11: OSR 12 dipilih karena memberi error baud paling kecil di
 * 40 MHz (-0,22%, sebelumnya OSR 16 + SBR 22 = -1,36% yang terbukti
 * korup tidak konsisten di v9/v10: "DATaT", "DA\AR", angka hilang).
 * OSR 12 valid untuk KL25 (rentang 4-32).
 */
#include "kl25z.h"
#include "uart.h"

#define UART_OSR 12u

void uart_init(uint32_t uart_clk_hz, uint32_t uart_src)
{
    uint32_t sbr;

    SIM_SCGC4 |= SIM_SCGC4_UART0;
    SIM_SCGC5 |= SIM_SCGC5_PORTA;
    /* PTA1 RX, PTA2 TX, ALT2 = UART0. */
    PORTA_PCR(1) = PORT_PCR_MUX(2);
    PORTA_PCR(2) = PORT_PCR_MUX(2);

    /* Sumber clock UART0: 1=FLL, 2=PLL/2, 3=PLL.
     * 1: UART0SRC=01, PLLFLLSEL=0 -> MCGFLLCLK.
     * 2: UART0SRC=10 -> OSCERCLK (PLLFLLSEL tidak relevan).
     * 3: UART0SRC=01, PLLFLLSEL=1 -> MCGPLLCLK.
     * PERHATIAN: PLLFLLSEL (bit 16) DIPAKAI BERSAMA oleh UART0 dan USB.
     * usb_hid_init() set PLLFLLSEL=1 untuk USB 48 MHz; kalau UART0
     * tetap di FLL (uart_src=1) tanpa re-init, clock UART0 ikut pindah
     * ke PLL 48 MHz tapi SBR tetap untuk 40 MHz -> baud +20% -> output
     * ngaco ("HIDZ1"). Karena itu main() HARUS re-init UART ke PLL
     * (uart_src=3, 48 MHz) setelah usb_hid_init(). */
    if (uart_src == 3u) {
        SIM_SOPT2 = (SIM_SOPT2 & ~(3u << 26)) | (1u << 26);
        SIM_SOPT2 |= (1u << 16);    /* PLLFLLSEL = 1 -> PLL */
    } else {
        SIM_SOPT2 = (SIM_SOPT2 & ~(3u << 26)) | ((uart_src & 3u) << 26);
        if (uart_src == 2u) {
            SIM_SOPT2 |= (1u << 16);    /* PLLFLLSEL = 1 -> PLL */
        } else {
            SIM_SOPT2 &= ~(1u << 16);   /* PLLFLLSEL = 0 -> FLL */
        }
    }

    UART0_C2 = 0;               /* matikan TX/RX selama konfigurasi */
    UART0_C1 = 0;               /* 8 bit, tanpa paritas */

    /* SBR dibulatkan ke terdekat (bukan truncate) supaya error kecil.
     * Baud 115200 (lihat header). */
    sbr = (uart_clk_hz + (UART_OSR * 115200u) / 2u) / (UART_OSR * 115200u);
    if (sbr == 0) {
        sbr = 1;
    }
    if (sbr > 8191u) {
        sbr = 8191;
    }
    UART0_BDH = (uint8_t)((sbr >> 8) & 0x1Fu);
    UART0_BDL = (uint8_t)(sbr & 0xFFu);
    UART0_C4 = (uint8_t)(UART_OSR - 1u);  /* OSR = C4+1 */
    UART0_C2 = 0x0Cu;           /* TE + RE */
}

void uart_putc(char c)
{
    while ((UART0_S1 & 0x80u) == 0) {
        /* tunggu TDRE (bit 7 S1) */
    }
    UART0_D = (uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

void uart_put_u32(uint32_t v)
{
    char buf[12];
    int i = 0, j;
    if (v == 0) {
        uart_putc('0');
        return;
    }
    while (v > 0 && i < 11) {
        buf[i++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    for (j = i - 1; j >= 0; j--) {
        uart_putc(buf[j]);
    }
}

void uart_put_i16(int16_t v)
{
    uint32_t u;
    if (v < 0) {
        uart_putc('-');
        u = (uint32_t)(-(int32_t)v);
    } else {
        u = (uint32_t)v;
    }
    uart_put_u32(u);
}

int uart_getc(char *c)
{
    if (UART0_S1 & 0x20u) {     /* RDRF bit 5 */
        *c = (char)UART0_D;
        return 1;
    }
    return 0;
}
