/* uart.h - UART0 via OpenSDA CDC: TX PTA2, RX PTA1, 115200 8N1. */
#ifndef UART_H
#define UART_H

#include <stdint.h>

/* uart_init(uart_clk_hz, uart_src): uart_src 1=FLL, 2=OSCERCLK, 3=PLL. */
void uart_init(uint32_t uart_clk_hz, uint32_t uart_src);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_u32(uint32_t v);
void uart_put_i16(int16_t v);
int uart_getc(char *c);   /* 1 bila ada karakter, 0 bila tidak ada */

#endif
