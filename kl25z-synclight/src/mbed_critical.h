/* mbed_critical.h — SHIM minimal: critical section via PRIMASK.
 * Dipakai USBHAL_KL25Z.cpp hanya di EP0stall(), dengan pemanggilan
 * tanpa argumen (gaya mbed 5.15). State PRIMASK disimpan di static
 * file-lokal dan dipulihkan exit() — tidak bersarang di stack ini.
 */
#ifndef MBED_CRITICAL_H
#define MBED_CRITICAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

static uint32_t mbed_critical_primask;

static inline void core_util_critical_section_enter(void)
{
    __asm volatile ("mrs %0, primask" : "=r" (mbed_critical_primask) : : "memory");
    __asm volatile ("cpsid i" : : : "memory");
}

static inline void core_util_critical_section_exit(void)
{
    __asm volatile ("msr primask, %0" : : "r" (mbed_critical_primask) : "memory");
}

#ifdef __cplusplus
}
#endif

#endif /* MBED_CRITICAL_H */
