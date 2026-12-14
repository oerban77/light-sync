/* rgb_pwm.h — PWM SOFTWARE untuk LED RGB FRDM-KL25Z.
 * KOREKSI 11 Des 16:02: LED tidak nyala karena PORT PCR MUX
 * ditulis mentah (1, 3, 4) — padahal MUX ada di bit 10:8, jadi
 * harus PORT_PCR_MUX(1)=0x100 dst. Menulis 1 membuat MUX=0
 * (analog), pin bukan GPIO. Sekarang pakai macro kl25z.h yang
 * sama dengan rgb.c joystick (TERBUKTI nyala).
 * Merah PTB18, Hijau PTB19, Biru PTD1. LED aktif LOW (0 = nyala).
 * SysTick 50 us, fase 0-255 (8-bit), periode 12,8 ms (~78 Hz,
 * tidak berkedip). LED nyala saat fase < brightness.
 */
#ifndef RGB_PWM_H
#define RGB_PWM_H
#include <stdint.h>
void rgb_pwm_init(void);
void rgb_pwm_set(uint8_t r, uint8_t g, uint8_t b);
/* Dipanggil dari SysTick_Handler setiap 50 us. */
void rgb_pwm_tick(void);
#endif
