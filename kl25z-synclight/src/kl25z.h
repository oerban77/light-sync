/* kl25z.h - Register map MKL25Z128VLK4 (FRDM-KL25Z), bare-metal.
 * Alamat dari KL25 Sub-Family Reference Manual (MKL25Z128):
 *   SIM 0x40047000/0x40048000, MCG 0x40064000, OSC 0x40065000,
 *   PORTx 0x40049000.., GPIOx 0x400FF000.., UART0 0x4006A000,
 *   I2C0 0x40066000, SysTick 0xE000E010.
 * Hanya <stdint.h> - tanpa SDK/CMSIS.
 */
#ifndef KL25Z_H
#define KL25Z_H

#include <stdint.h>

/* ---------------- SIM ---------------- */
#define SIM_SOPT2   (*(volatile uint32_t *)0x40048004u)
#define SIM_SCGC4   (*(volatile uint32_t *)0x40048034u)
#define SIM_SCGC5   (*(volatile uint32_t *)0x40048038u)
#define SIM_SCGC6   (*(volatile uint32_t *)0x4004803Cu)
#define SIM_CLKDIV1 (*(volatile uint32_t *)0x40048044u)
#define SIM_COPC    (*(volatile uint32_t *)0x40048100u)

#define SIM_SCGC4_UART0 (1u << 10)
#define SIM_SCGC4_I2C0  (1u << 6)
#define SIM_SCGC5_PORTA (1u << 9)
#define SIM_SCGC5_PORTB (1u << 10)
#define SIM_SCGC5_PORTD (1u << 12)
#define SIM_SCGC5_PORTE (1u << 13)

/* ---------------- MCG / OSC ---------------- */
#define MCG_C1 (*(volatile uint8_t *)0x40064000u)
#define MCG_C2 (*(volatile uint8_t *)0x40064001u)
#define MCG_C4 (*(volatile uint8_t *)0x40064003u)
#define MCG_C5 (*(volatile uint8_t *)0x40064004u)
#define MCG_C6 (*(volatile uint8_t *)0x40064005u)
#define MCG_S  (*(volatile uint8_t *)0x40064006u)
#define OSC_CR (*(volatile uint8_t *)0x40065000u)

/* ---------------- PORT ---------------- */
#define PORTA_PCR(n) (*(volatile uint32_t *)(0x40049000u + (uint32_t)(n) * 4u))
#define PORTB_PCR(n) (*(volatile uint32_t *)(0x4004A000u + (uint32_t)(n) * 4u))
#define PORTD_PCR(n) (*(volatile uint32_t *)(0x4004C000u + (uint32_t)(n) * 4u))
#define PORTE_PCR(n) (*(volatile uint32_t *)(0x4004D000u + (uint32_t)(n) * 4u))
#define PORT_PCR_MUX(x) ((uint32_t)(x) << 8)
#define PORT_PCR_ODE    (1u << 5)   /* open-drain enable */
#define PORT_PCR_PE     (1u << 1)   /* pull enable */
#define PORT_PCR_PS     (1u << 0)   /* pull select: 1 = pull-up */

/* ---------------- GPIO ---------------- */
#define GPIOA_PDOR (*(volatile uint32_t *)0x400FF000u)
#define GPIOA_PSOR (*(volatile uint32_t *)0x400FF004u)
#define GPIOA_PCOR (*(volatile uint32_t *)0x400FF008u)
#define GPIOA_PDIR (*(volatile uint32_t *)0x400FF010u)
#define GPIOA_PDDR (*(volatile uint32_t *)0x400FF014u)
#define GPIOB_PDOR (*(volatile uint32_t *)0x400FF040u)
#define GPIOB_PSOR (*(volatile uint32_t *)0x400FF044u)
#define GPIOB_PCOR (*(volatile uint32_t *)0x400FF048u)
#define GPIOB_PDDR (*(volatile uint32_t *)0x400FF054u)
#define GPIOD_PDOR (*(volatile uint32_t *)0x400FF0C0u)
#define GPIOD_PSOR (*(volatile uint32_t *)0x400FF0C4u)
#define GPIOD_PCOR (*(volatile uint32_t *)0x400FF0C8u)
#define GPIOD_PDDR (*(volatile uint32_t *)0x400FF0D4u)
#define GPIOE_PDOR (*(volatile uint32_t *)0x400FF100u)
#define GPIOE_PSOR (*(volatile uint32_t *)0x400FF104u)
#define GPIOE_PCOR (*(volatile uint32_t *)0x400FF108u)
#define GPIOE_PDIR (*(volatile uint32_t *)0x400FF110u)
#define GPIOE_PDDR (*(volatile uint32_t *)0x400FF114u)

/* ---------------- UART0 (0x4006A000) ---------------- */
#define UART0_BDH (*(volatile uint8_t *)0x4006A000u)
#define UART0_BDL (*(volatile uint8_t *)0x4006A001u)
#define UART0_C1  (*(volatile uint8_t *)0x4006A002u)
#define UART0_C2  (*(volatile uint8_t *)0x4006A003u)
#define UART0_S1  (*(volatile uint8_t *)0x4006A004u)
#define UART0_D   (*(volatile uint8_t *)0x4006A007u)
#define UART0_C4  (*(volatile uint8_t *)0x4006A00Au)

/* ---------------- I2C0 (0x40066000) ---------------- */
#define I2C0_F  (*(volatile uint8_t *)0x40066001u)
#define I2C0_C1 (*(volatile uint8_t *)0x40066002u)
#define I2C0_S  (*(volatile uint8_t *)0x40066003u)
#define I2C0_D  (*(volatile uint8_t *)0x40066004u)

/* ---------------- SysTick ---------------- */
#define SYST_CSR (*(volatile uint32_t *)0xE000E010u)
#define SYST_RVR (*(volatile uint32_t *)0xE000E014u)
#define SYST_CVR (*(volatile uint32_t *)0xE000E018u)

#endif /* KL25Z_H */
