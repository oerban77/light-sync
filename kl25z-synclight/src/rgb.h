/* rgb.h - LED RGB onboard FRDM-KL25Z, aktif LOW (pin LOW = nyala).
 * Merah PTB18, Hijau PTB19, Biru PTD1.
 */
#ifndef RGB_H
#define RGB_H

void rgb_init(void);
void rgb_set(int red, int green, int blue);  /* 1 = nyala, 0 = mati */
void rgb_off(void);

#endif
