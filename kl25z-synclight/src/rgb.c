/* rgb.c - LED RGB onboard FRDM-KL25Z. */
#include "kl25z.h"
#include "rgb.h"

#define RED_PIN   (1u << 18)   /* PTB18 */
#define GREEN_PIN (1u << 19)   /* PTB19 */
#define BLUE_PIN  (1u << 1)    /* PTD1 */

void rgb_init(void)
{
    SIM_SCGC5 |= SIM_SCGC5_PORTB | SIM_SCGC5_PORTD;
    PORTB_PCR(18) = PORT_PCR_MUX(1);
    PORTB_PCR(19) = PORT_PCR_MUX(1);
    PORTD_PCR(1) = PORT_PCR_MUX(1);
    GPIOB_PDDR |= RED_PIN | GREEN_PIN;
    GPIOD_PDDR |= BLUE_PIN;
    rgb_off();
}

void rgb_set(int red, int green, int blue)
{
    /* Aktif LOW: nyala = PCOR (pin 0), mati = PSOR (pin 1). */
    if (red) {
        GPIOB_PCOR = RED_PIN;
    } else {
        GPIOB_PSOR = RED_PIN;
    }
    if (green) {
        GPIOB_PCOR = GREEN_PIN;
    } else {
        GPIOB_PSOR = GREEN_PIN;
    }
    if (blue) {
        GPIOD_PCOR = BLUE_PIN;
    } else {
        GPIOD_PSOR = BLUE_PIN;
    }
}

void rgb_off(void)
{
    rgb_set(0, 0, 0);
}
