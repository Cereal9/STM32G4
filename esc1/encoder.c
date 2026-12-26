/**
 * @file    encoder.c
 * @brief   Print the shaft angle while you turn the motor by hand.
 *
 * The motor outputs are held off the whole time, so 12 V is not needed.
 * LED: slow blink = reading the encoder, fast flicker = problem, see the text.
 */
#include <stdbool.h>
#include <stdint.h>

#include "as5600.h"
#include "board.h"
#include "clock.h"
#include "i2c.h"
#include "serial.h"

#define SAMPLE_MS 5U
#define PRINT_MS  200U

static void print_line_level(const char *name, bool high)
{
    serial_text(name);
    if (high) {
        serial_text(" high");
    } else {
        serial_text(" LOW");
    }
}

static void print_error(int error)
{
    if (error == I2C_ERROR_NACK) {
        serial_text("No answer from the encoder. Check VCC, GND, and SDA/SCL not swapped.");
    } else {
        serial_text("Encoder bus stuck. Check for a short.");
    }
    print_line_level("  Idle levels: SDA", i2c_sda_high());
    print_line_level(", SCL", i2c_scl_high());
    serial_text("\n");
}

static void print_sample(const as5600_sample_t *sample, int32_t total)
{
    serial_text("angle ");
    serial_number(((int32_t)sample->angle * 360) / AS5600_COUNTS, 3U);
    serial_text(" deg   total ");
    serial_number((total * 360) / AS5600_COUNTS, 6U);
    serial_text(" deg   raw ");
    serial_number((int32_t)sample->angle, 4U);

    uint8_t gain = 0U;
    uint16_t strength = 0U;
    if (as5600_read_field(i2c_read, &gain, &strength) == 0) {
        serial_text("   gain ");
        serial_number((int32_t)gain, 3U);
        serial_text("/128 field ");
        serial_number((int32_t)strength, 4U);
    }

    if (!sample->magnet_ok) {
        serial_text("   NO MAGNET");
    }
    if (sample->too_weak) {
        serial_text("   magnet weak");
    }
    if (sample->too_strong) {
        serial_text("   magnet strong");
    }
    serial_text("\n");
}

int main(void)
{
    as5600_sample_t sample = {0U, false, false, false};
    bool have_angle = false;
    int32_t total = 0;

    board_init();
    clock_init();
    serial_init();
    clock_delay_ms(20U); /* the AS5600 needs 10 ms after power-up */
    i2c_init();
    serial_text("\nEncoder test. Turn the shaft by hand.\n");

    uint32_t sampled_ms = clock_millis();
    uint32_t printed_ms = sampled_ms;

    while (1) {
        const uint32_t now_ms = clock_millis();
        if ((now_ms - sampled_ms) < SAMPLE_MS) {
            continue;
        }
        sampled_ms = now_ms;

        const uint16_t previous = sample.angle;
        const int error = as5600_read(i2c_read, &sample);
        const bool good = (error == 0) && sample.magnet_ok;

        if (error == 0) {
            if (have_angle) {
                total += as5600_delta(previous, sample.angle);
            }
            have_angle = true;
        }

        if (good) {
            board_led(((now_ms / 500U) % 2U) == 0U);
        } else {
            board_led(((now_ms / 50U) % 2U) == 0U);
        }

        if ((now_ms - printed_ms) >= PRINT_MS) {
            printed_ms = now_ms;
            if (error == 0) {
                print_sample(&sample, total);
            } else {
                print_error(error);
            }
        }
    }
}
