/**
 * @file    phase.c
 * @brief   See phase.h. No register access, so it is tested on the PC.
 */
#include "phase.h"

#include <math.h>

#define TWO_PI_F  6.2831853F
#define MAX_SWING 0.4F /* largest move away from 50% duty */

float phase_ramp(float now, float target, float max_step)
{
    if (target > now + max_step) {
        return now + max_step;
    }
    if (target < now - max_step) {
        return now - max_step;
    }
    return target;
}

void phase_duty(float turn, float volts, float supply_v, float duty[3])
{
    float swing = volts / supply_v;
    if (!(swing > 0.0F)) { /* also catches NaN */
        swing = 0.0F;
    }
    if (swing > MAX_SWING) {
        swing = MAX_SWING;
    }

    const float wrapped = turn - floorf(turn);
    for (int phase = 0; phase < 3; phase++) {
        const float angle = TWO_PI_F * (wrapped - ((float)phase / 3.0F));
        duty[phase] = 0.5F + (swing * sinf(angle));
    }
}
