/**
 * @file    current_sense.c
 * @brief   See current_sense.h.
 */
#include "current_sense.h"

#include <math.h>

#define TWO_PI_F 6.2831853F

#define ZERO_SKIP    50U /* readings while the current dies away */
#define ZERO_SAMPLES 500U

/* 3.3 V through 22k, against 1.5k and 2.2k to ground (the shunt is ~0 ohm). */
#define BIAS_VOLTS     (3.3F * (1.0F / 22.0F) / ((1.0F / 22.0F) + (1.0F / 1.5F) + (1.0F / 2.2F)))
#define ZERO_VOLTS     (BIAS_VOLTS * CURRENT_GAIN)
#define ZERO_TOLERANCE 0.25F /* V: 1 % resistors, and amplifier offset times 16 */

bool current_zero_ok(float reading)
{
    const float volts = reading * 3.3F / CURRENT_FULL_SCALE;
    return fabsf(volts - ZERO_VOLTS) < ZERO_TOLERANCE;
}

float current_amps(float reading, float zero)
{
    /* Current into the motor comes up from ground, so it pulls the shunt below 0 V. */
    return (zero - reading) * CURRENT_AMPS_PER_LSB;
}

float current_along(float turn, const float amps[3])
{
    float sum = 0.0F;

    for (int phase = 0; phase < 3; phase++) {
        sum += amps[phase] * sinf(TWO_PI_F * (turn - ((float)phase / 3.0F)));
    }
    return sum * 2.0F / 3.0F;
}

void current_zero_pause(current_zero_t *z)
{
    z->count = 0U;
    for (int i = 0; i < 3; i++) {
        z->sum[i] = 0.0F;
    }
}

void current_zero_learn(current_zero_t *z, const float reading[3])
{
    z->count++;
    if (z->count <= ZERO_SKIP) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        z->sum[i] += reading[i];
    }
    if (z->count < (ZERO_SKIP + ZERO_SAMPLES)) {
        return;
    }

    z->ready = true;
    for (int i = 0; i < 3; i++) {
        z->zero[i] = z->sum[i] / (float)ZERO_SAMPLES;
        if (!current_zero_ok(z->zero[i])) {
            z->ready = false;
        }
    }
    current_zero_pause(z);
}
