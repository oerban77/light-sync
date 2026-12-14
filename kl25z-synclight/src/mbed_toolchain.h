/* mbed_toolchain.h — SHIM minimal: hanya macro yang dipakai stack USB. */
#ifndef MBED_TOOLCHAIN_H
#define MBED_TOOLCHAIN_H

#define MBED_ALIGN(n) __attribute__((aligned(n)))
#define MBED_PACKED __attribute__((packed))
#define MBED_UNUSED __attribute__((unused))

#endif /* MBED_TOOLCHAIN_H */
