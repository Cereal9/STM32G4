/**
 * @file    as5600.h
 * @brief   AS5600 magnetic angle sensor (ams datasheet DS000365).
 *
 * No register access here: the caller supplies the I2C read, so this file is
 * tested on the PC with a fake sensor.
 */
#ifndef AS5600_H
#define AS5600_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define AS5600_ADDRESS 0x36U
#define AS5600_COUNTS  4096 /* per turn */

/** @brief Read @p len bytes from register @p reg. Return 0 or a negative error. */
typedef int (*as5600_read_fn)(uint8_t address, uint8_t reg, uint8_t *data, size_t len);

typedef struct {
    uint16_t angle; /**< 0 to 4095 over one turn. */
    bool magnet_ok; /**< A magnet is detected. */
    bool too_weak;
    bool too_strong;
} as5600_sample_t;

/** @brief Read angle and magnet state. @p sample is untouched on failure. */
int as5600_read(as5600_read_fn read, as5600_sample_t *sample);

/**
 * @brief Read how well the sensor sees the magnet.
 * @param[out] gain      0 to 128 at 3.3 V. Near 128 the magnet is too far away.
 * @param[out] strength  0 to 4095, the measured field after that gain.
 */
int as5600_read_field(as5600_read_fn read, uint8_t *gain, uint16_t *strength);

/** @brief Shortest way from one angle to the next, -2048 to 2047 counts. */
int32_t as5600_delta(uint16_t from, uint16_t to);

#endif /* AS5600_H */
