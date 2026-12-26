/**
 * @file    serial.h
 * @brief   Text output to the laptop over the ESC1's USB, 115200 8N1.
 *
 * USART2 TX is PB3, AF7 (STM32G431xB datasheet, table 13). The MB1419
 * schematic, sheet 3, wires it to the ST-LINK's serial port.
 */
#ifndef SERIAL_H
#define SERIAL_H

#include <stdint.h>

/** @brief Start USART2. @pre clock_init() has run. */
void serial_init(void);

/** @brief Queue text for sending. Never waits: drops text if the queue is full. */
void serial_text(const char *text);

/** @brief Send a whole number, padded with spaces to at least @p width. */
void serial_number(int32_t value, uint32_t width);

#endif /* SERIAL_H */
