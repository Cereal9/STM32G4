/**
 * @file    as5600.c
 * @brief   See as5600.h. Register map: datasheet figure 21.
 */
#include "as5600.h"

#define REG_STATUS 0x0BU /* followed by RAW ANGLE high (0x0C) and low (0x0D) */

#define REG_AGC 0x1AU /* followed by MAGNITUDE high (0x1B) and low (0x1C) */

#define STATUS_MH (1U << 3)
#define STATUS_ML (1U << 4)
#define STATUS_MD (1U << 5)

int as5600_read(as5600_read_fn read, as5600_sample_t *sample)
{
    uint8_t data[3] = {0U, 0U, 0U};
    const int error = read(AS5600_ADDRESS, REG_STATUS, data, sizeof data);
    if (error != 0) {
        return error;
    }

    sample->magnet_ok = (data[0] & STATUS_MD) != 0U;
    sample->too_weak = (data[0] & STATUS_ML) != 0U;
    sample->too_strong = (data[0] & STATUS_MH) != 0U;
    sample->angle = (uint16_t)(((data[1] & 0x0FU) << 8) | data[2]);
    return 0;
}

int as5600_read_field(as5600_read_fn read, uint8_t *gain, uint16_t *strength)
{
    uint8_t data[3] = {0U, 0U, 0U};
    const int error = read(AS5600_ADDRESS, REG_AGC, data, sizeof data);
    if (error != 0) {
        return error;
    }

    *gain = data[0];
    *strength = (uint16_t)(((data[1] & 0x0FU) << 8) | data[2]);
    return 0;
}

int32_t as5600_delta(uint16_t from, uint16_t to)
{
    int32_t delta = (int32_t)to - (int32_t)from;
    if (delta >= (AS5600_COUNTS / 2)) {
        delta -= AS5600_COUNTS;
    } else if (delta < -(AS5600_COUNTS / 2)) {
        delta += AS5600_COUNTS;
    }
    return delta;
}
