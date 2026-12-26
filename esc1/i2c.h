/**
 * @file    i2c.h
 * @brief   Polled I2C1 master at 100 kHz on the ESC1's sensor pads (J8).
 *
 * B+ is SDA (PB7) and Z+ is SCL (PB8), both AF4: STM32G431xB datasheet, table
 * 13. The board has 10k pull-ups to 3.3 V and 1.8k in series on each line.
 */
#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define I2C_ERROR_NACK    (-1) /**< Nothing answered at that address. */
#define I2C_ERROR_TIMEOUT (-2) /**< A line is stuck, or a wire is missing. */

/** @brief Free a stuck bus and start I2C1. Safe to call again after an error. */
void i2c_init(void);

/** @brief True while a line is at its idle (high) level. For wiring checks. */
bool i2c_sda_high(void);
bool i2c_scl_high(void);

/**
 * @brief Read @p len bytes starting at register @p reg.
 * @return 0, I2C_ERROR_NACK or I2C_ERROR_TIMEOUT. Blocks for 5 ms per wait at most.
 */
int i2c_read(uint8_t address, uint8_t reg, uint8_t *data, size_t len);

#endif /* I2C_H */
