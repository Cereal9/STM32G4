/**
 * @file    uart.h
 * @brief   Polled LPUART1 driver for the ST-LINK virtual COM port.
 *
 * On the NUCLEO-G474RE, LPUART1 TX/RX (PA2/PA3) are wired to the ST-LINK,
 * which shows up on the PC as /dev/ttyACM0 (UM2505, section 6.6).
 */
#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Start LPUART1 at @p baud, 8N1, TX and RX enabled.
 * @pre   clock_init() has run, so PCLK1 is 170 MHz.
 */
void uart_init(uint32_t baud);

/** @brief Send one byte, blocking until the TX register is free. */
void uart_putc(char c);

/** @brief Send @p len bytes, translating "\n" to "\r\n" for terminals. */
void uart_write(const char *buf, size_t len);

/** @brief Take one received byte. False if none is waiting. */
bool uart_getc(char *c);

#endif /* UART_H */
