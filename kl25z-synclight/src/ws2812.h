/* ws2812.h - Driver LED strip WS2812B/SK6812-RGB, data di PTD4
 * (header J1 pin 6 = pin Arduino D2 di FRDM-KL25Z). */
#ifndef WS2812_H
#define WS2812_H

#include <stdint.h>

#define WS2812_MAX_LEDS 300

void ws2812_init(void);
/* Kirim frame RGB (3 byte/LED, urutan R,G,B; di kabel dikirim G,R,B).
 * brightness 0..255. Interrupt dimatikan selama pengiriman
 * (~30 us/LED; 144 LED = ~4,3 ms). */
void ws2812_show(const uint8_t *rgb, uint16_t leds, uint8_t brightness);
void ws2812_off(uint16_t leds);

#endif
