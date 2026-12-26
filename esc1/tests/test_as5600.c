/** PC tests for the encoder decoding, with a fake sensor. */
#include <string.h>

#include "../as5600.h"
#include "test.h"

static uint8_t registers[256];
static int fail_with;

static int fake_read(uint8_t address, uint8_t reg, uint8_t *data, size_t len)
{
    if (fail_with != 0) {
        return fail_with;
    }
    CHECK(address == 0x36U);
    memcpy(data, &registers[reg], len);
    return 0;
}

int main(void)
{
    as5600_sample_t s = {7U, false, false, false};

    fail_with = -1;
    CHECK(as5600_read(fake_read, &s) == -1);
    CHECK(s.angle == 7U);
    fail_with = 0;

    registers[0x0B] = 0x20U; /* magnet detected */
    registers[0x0C] = 0xFAU; /* the top four bits are not part of the angle */
    registers[0x0D] = 0xBCU;
    CHECK(as5600_read(fake_read, &s) == 0);
    CHECK(s.angle == 0x0ABCU && s.magnet_ok && !s.too_weak && !s.too_strong);
    registers[0x0B] = 0x10U;
    CHECK(as5600_read(fake_read, &s) == 0);
    CHECK(!s.magnet_ok && s.too_weak && !s.too_strong);
    registers[0x0B] = 0x28U;
    CHECK(as5600_read(fake_read, &s) == 0);
    CHECK(s.magnet_ok && !s.too_weak && s.too_strong);

    uint8_t gain = 0U;
    uint16_t strength = 0U;
    registers[0x1A] = 128U;
    registers[0x1B] = 0x01U;
    registers[0x1C] = 0x23U;
    CHECK(as5600_read_field(fake_read, &gain, &strength) == 0);
    CHECK(gain == 128U && strength == 0x123U);

    CHECK(as5600_delta(100U, 150U) == 50);
    CHECK(as5600_delta(150U, 100U) == -50);
    CHECK(as5600_delta(4090U, 5U) == 11);
    CHECK(as5600_delta(5U, 4090U) == -11);
    CHECK(as5600_delta(0U, 2047U) == 2047);
    CHECK(as5600_delta(0U, 2048U) == -2048);

    (void)printf("encoder tests passed\n");
    return 0;
}
