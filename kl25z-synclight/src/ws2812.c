/* ws2812.c - Bit-bang WS2812B di PTD4, core 48 MHz.
 * Timing target: T0H 0,40 us, T1H 0,80 us, periode bit 1,25 us
 * (60 siklus @48 MHz). NOP dihitung dari disassembly build ini;
 * toleransi WS2812B lebar (+/-150 ns per fase). */
#include "kl25z.h"
#include "ws2812.h"

#define DATA_PIN (1u << 4)   /* PTD4 = J1-6 / D2 */

#define NOP_REPT(n) __asm__ volatile(".rept " #n "\n nop\n .endr")

static __attribute__((noinline)) void send_bit(int bit)
{
    GPIOD_PSOR = DATA_PIN;
    if (bit) {
        NOP_REPT(32);        /* T1H ~0,80 us termasuk overhead */
    } else {
        NOP_REPT(12);         /* T0H ~0,40 us termasuk overhead */
    }
    GPIOD_PCOR = DATA_PIN;
    if (bit) {
        NOP_REPT(6);
    } else {
        NOP_REPT(28);
    }
}

static void send_byte(uint8_t v)
{
    for (int i = 0; i < 8; i++) {
        send_bit(v & 0x80);
        v <<= 1;
    }
}

void ws2812_init(void)
{
    SIM_SCGC5 |= SIM_SCGC5_PORTD;
    PORTD_PCR(4) = PORT_PCR_MUX(1);
    GPIOD_PDDR |= DATA_PIN;
    GPIOD_PCOR = DATA_PIN;
}

void ws2812_show(const uint8_t *rgb, uint16_t leds, uint8_t brightness)
{
    if (leds > WS2812_MAX_LEDS) leds = WS2812_MAX_LEDS;
    __asm__ volatile("cpsid i");
    for (uint16_t i = 0; i < leds; i++) {
        uint8_t r = (uint8_t)(((uint16_t)rgb[i * 3 + 0] * brightness) >> 8);
        uint8_t g = (uint8_t)(((uint16_t)rgb[i * 3 + 1] * brightness) >> 8);
        uint8_t b = (uint8_t)(((uint16_t)rgb[i * 3 + 2] * brightness) >> 8);
        send_byte(g);   /* WS2812B urutan kabel: G,R,B */
        send_byte(r);
        send_byte(b);
    }
    __asm__ volatile("cpsie i");
    /* Reset/latch >50 us: data tetap LOW. */
    for (volatile uint32_t d = 0; d < 4000; d++) { }
}

void ws2812_off(uint16_t leds)
{
    static const uint8_t zero[3] = {0, 0, 0};
    if (leds > WS2812_MAX_LEDS) leds = WS2812_MAX_LEDS;
    __asm__ volatile("cpsid i");
    for (uint16_t i = 0; i < leds; i++) {
        send_byte(zero[0]);
        send_byte(zero[1]);
        send_byte(zero[2]);
    }
    __asm__ volatile("cpsie i");
    for (volatile uint32_t d = 0; d < 4000; d++) { }
}
