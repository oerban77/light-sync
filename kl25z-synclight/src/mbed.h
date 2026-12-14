/* mbed.h — SHIM minimal untuk port bare-metal mbed USBDevice.
 * Yang dipakai stack USB mbed hanyalah: stdint/stdlib/string,
 * TARGET_KL25Z, dan MKL25Z4.h (CMSIS shim). Tidak ada RTOS,
 * DigitalOut, wait(), Serial, atau fitur mbed lain di stack ini.
 */
#ifndef MBED_H
#define MBED_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define TARGET_KL25Z 1
#define TARGET_Freescale 1

#include "MKL25Z4.h"

/* MBED_ASSERT: cek ukuran deskriptor (selalu benar bila kode benar).
 * Tanpa handler: no-op di build produksi. */
#define MBED_ASSERT(x) ((void)0)

#endif /* MBED_H */
