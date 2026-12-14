/* Startup MKL25Z128VLK4 (Cortex-M0+) - GNU as.
 * Vector table + Reset_Handler (salin .data, nolkan .bss, panggil main).
 * Flash Configuration Field di 0x400: FSEC=0xFE (unsecure) - tanpa ini
 * flash yang ter-erase (0xFF) bisa membuat chip terkunci/secure.
 * Semua IRQ (0..31) default ke Default_Handler; hanya SysTick yang
 * dipakai (didefinisikan di main.c). KL25Z tidak butuh checksum vector
 * seperti LPC1114 (tidak ada checksum 0x1C di sini).
 */
    .syntax unified
    .cpu cortex-m0plus
    .thumb

    .section .isr_vector, "a", %progbits
    .type g_pfnVectors, %object
    .size g_pfnVectors, .-g_pfnVectors
g_pfnVectors:
    .word _estack
    .word Reset_Handler
    .word NMI_Handler
    .word HardFault_Handler
    .word 0
    .word 0
    .word 0
    .word 0
    .word 0
    .word 0
    .word 0
    .word SVC_Handler
    .word 0
    .word 0
    .word PendSV_Handler
    .word SysTick_Handler
    /* IRQ 0..31 - semua Default_Handler (tidak ada IRQ lain yang dipakai) */
    .word Default_Handler   /* IRQ 0  DMA0 */
    .word Default_Handler   /* IRQ 1  DMA1 */
    .word Default_Handler   /* IRQ 2  DMA2 */
    .word Default_Handler   /* IRQ 3  DMA3 */
    .word Default_Handler   /* IRQ 4  reserved */
    .word Default_Handler   /* IRQ 5  FTFA */
    .word Default_Handler   /* IRQ 6  PMC */
    .word Default_Handler   /* IRQ 7  LLWU */
    .word Default_Handler   /* IRQ 8  I2C0 */
    .word Default_Handler   /* IRQ 9  I2C1 */
    .word Default_Handler   /* IRQ 10 SPI0 */
    .word Default_Handler   /* IRQ 11 SPI1 */
    .word Default_Handler   /* IRQ 12 UART0 */
    .word Default_Handler   /* IRQ 13 UART1 */
    .word Default_Handler   /* IRQ 14 UART2 */
    .word Default_Handler   /* IRQ 15 ADC0 */
    .word Default_Handler   /* IRQ 16 CMP0 */
    .word Default_Handler   /* IRQ 17 FTM0 */
    .word Default_Handler   /* IRQ 18 FTM1 */
    .word Default_Handler   /* IRQ 19 FTM2 */
    .word Default_Handler   /* IRQ 20 RTC */
    .word Default_Handler   /* IRQ 21 ACMP0 */
    .word Default_Handler   /* IRQ 22 PIT */
    .word Default_Handler   /* IRQ 23 reserved */
    .word USB0_IRQHandler   /* IRQ 24 USB0 */
    .word Default_Handler   /* IRQ 25 DAC0 */
    .word Default_Handler   /* IRQ 26 TSI0 */
    .word Default_Handler   /* IRQ 27 MCG */
    .word Default_Handler   /* IRQ 28 LPTMR0 */
    .word Default_Handler   /* IRQ 29 reserved */
    .word Default_Handler   /* IRQ 30 PORTA */
    .word Default_Handler   /* IRQ 31 PORTD */

    /* Flash Configuration Field (0x400-0x40F) */
    .section .flash_config, "a", %progbits
    .type g_flash_config, %object
g_flash_config:
    .byte 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF  /* backdoor key */
    .byte 0xFF, 0xFF, 0xFF, 0xFF                          /* FPROT */
    .byte 0xFE                                            /* FSEC: unsecure */
    .byte 0xFF                                            /* FOPT */
    .byte 0xFF                                            /* FEPROT */
    .byte 0xFF                                            /* FDPROT */

    .section .text.Reset_Handler, "ax", %progbits
    .type Reset_Handler, %function
    .global Reset_Handler
Reset_Handler:
    /* Salin .data dari Flash ke RAM */
    ldr r0, =_sidata
    ldr r1, =_sdata
    ldr r2, =_edata
    movs r3, #0
1:
    cmp r1, r2
    bhs 2f
    ldr r3, [r0]
    str r3, [r1]
    adds r0, r0, #4
    adds r1, r1, #4
    b 1b
2:
    /* Nolkan .bss */
    ldr r1, =_sbss
    ldr r2, =_ebss
    movs r3, #0
3:
    cmp r1, r2
    bhs 4f
    str r3, [r1]
    adds r1, r1, #4
    b 3b
4:
    bl main
    b .                  /* main tidak boleh kembali */

    .section .text.Default_Handler, "ax", %progbits
    .type Default_Handler, %function
    .global Default_Handler
Default_Handler:
    b .

    .weak NMI_Handler
    .thumb_set NMI_Handler, Default_Handler
    .weak HardFault_Handler
    .thumb_set HardFault_Handler, Default_Handler
    .weak SVC_Handler
    .thumb_set SVC_Handler, Default_Handler
    .weak PendSV_Handler
    .thumb_set PendSV_Handler, Default_Handler
    .weak USB0_IRQHandler
    .thumb_set USB0_IRQHandler, Default_Handler
    .global SysTick_Handler
