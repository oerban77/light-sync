/* rgb_pwm.c — PWM SOFTWARE untuk LED RGB FRDM-KL25Z (via SysTick).
 * KOREKSI 11 Des 16:02: LED tidak nyala karena saya menulis
 * PORTB_PCR18 = 1 (nilai mentah) — padahal MUX ada di bit 10:8,
 * jadi MUX=1 (GPIO) harus PORT_PCR_MUX(1) = 0x100, BUKAN 1.
 * Menulis 1 membuat MUX=0 (analog), pin bukan GPIO, sehingga
 * tulis ke PSOR/PCOR tidak berpengaruh. Inilah akar kenapa LED
 * mati di versi TPM (MUX 3/4 juga saya tulis mentah) maupun
 * versi PWM software. Sekarang pakai macro kl25z.h yang sama
 * dengan rgb.c joystick (TERBUKTI nyala).
 * Pin GPIO, aktif LOW. Fase 0-255, LED nyala saat fase < brightness.
 */
#include "kl25z.h"
#include "rgb_pwm.h"

static volatile uint8_t pwm_r = 0, pwm_g = 0, pwm_b = 0;
static volatile uint8_t pwm_phase = 0;

void rgb_pwm_init(void)
{
    /* Clock PORTB + PORTD. Pin jadi GPIO (MUX=1), arah output.
     * Mulai dengan LED mati (pin HIGH, karena aktif LOW). */
    SIM_SCGC5 |= SIM_SCGC5_PORTB | SIM_SCGC5_PORTD;
    PORTB_PCR(18) = PORT_PCR_MUX(1);
    PORTB_PCR(19) = PORT_PCR_MUX(1);
    PORTD_PCR(1) = PORT_PCR_MUX(1);
    GPIOB_PDDR |= (1u << 18) | (1u << 19);
    GPIOD_PDDR |= (1u << 1);
    GPIOB_PSOR = (1u << 18) | (1u << 19);
    GPIOD_PSOR = (1u << 1);
    pwm_r = 0;
    pwm_g = 0;
    pwm_b = 0;
    pwm_phase = 0;
}

void rgb_pwm_set(uint8_t r, uint8_t g, uint8_t b)
{
    /* Koreksi white-balance LED onboard FRDM-KL25Z: kanal merah dan
     * biru jauh lebih terang dari hijau, putih (255,255,255) tampak
     * pink di board (foto user 14 Des; koreksi R55%/B47% masih
     * pink). Skala R 27%, B 23%, hijau penuh. */
    pwm_r = (uint8_t)(((uint16_t)r * 70) >> 8);
    pwm_g = g;
    pwm_b = (uint8_t)(((uint16_t)b * 60) >> 8);
}

void rgb_pwm_tick(void)
{
    /* Fase naik 1 tiap 50 us, melingkar 0-255 (uint8_t overflow).
     * LED nyala (pin LOW via PCOR) saat fase < brightness,
     * mati (pin HIGH via PSOR) saat fase >= brightness. */
    pwm_phase++;
    if (pwm_phase < pwm_r) {
        GPIOB_PCOR = (1u << 18);
    } else {
        GPIOB_PSOR = (1u << 18);
    }
    if (pwm_phase < pwm_g) {
        GPIOB_PCOR = (1u << 19);
    } else {
        GPIOB_PSOR = (1u << 19);
    }
    if (pwm_phase < pwm_b) {
        GPIOD_PCOR = (1u << 1);
    } else {
        GPIOD_PSOR = (1u << 1);
    }
}
