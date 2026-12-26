/**
 * @file    current_loop.c
 * @brief   See current_loop.h.
 *
 * At one step per millisecond the motor's current settles within a step, so it
 * looks like a plain resistor with a delay. An integral term is enough, helped
 * by the voltage expected from Ohm's law.
 */
#include "current_loop.h"

#include <math.h>

#include "current_sense.h"

#define TWO_PI_F 6.2831853F

void current_loop_reset(current_loop_t *loop)
{
    *loop = (current_loop_t){0};
}

void current_loop_step(current_loop_t *loop, const current_loop_config_t *config,
                       const float amps[3], float q_target, float measured_turn, float applied_turn,
                       float dt_s)
{
    loop->d_amps = current_along(measured_turn, amps);
    loop->q_amps = current_along(measured_turn + 0.25F, amps);

    loop->d_integral -= config->ki * loop->d_amps * dt_s;
    loop->q_integral += config->ki * (q_target - loop->q_amps) * dt_s;

    const float q_guess = config->ohms * q_target;
    float d_volts = loop->d_integral;
    float q_volts = q_guess + loop->q_integral;

    /* At the voltage limit, shorten the vector and hold the integrals there. */
    const float size = sqrtf((d_volts * d_volts) + (q_volts * q_volts));
    if (size > config->limit_v) {
        d_volts *= config->limit_v / size;
        q_volts *= config->limit_v / size;
        loop->d_integral = d_volts;
        loop->q_integral = q_volts - q_guess;
    }

    loop->volts = sqrtf((d_volts * d_volts) + (q_volts * q_volts));
    loop->turn = applied_turn + (atan2f(q_volts, d_volts) / TWO_PI_F);
}
