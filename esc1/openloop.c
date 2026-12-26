/**
 * @file    openloop.c
 * @brief   See openloop.h. No register access, so it is tested on the PC.
 */
#include "openloop.h"

#include <math.h>

#include "phase.h"

void openloop_reset(openloop_t *motor)
{
    motor->turn = 0.0F;
    motor->rpm = 0.0F;
    motor->volts = 0.0F;
}

void openloop_step(openloop_t *motor, const openloop_config_t *config, float dt_s, float duty[3])
{
    motor->volts = phase_ramp(motor->volts, config->target_v, config->ramp_v_s * dt_s);
    motor->rpm = phase_ramp(motor->rpm, config->target_rpm, config->ramp_rpm_s * dt_s);

    motor->turn += motor->rpm / 60.0F * config->pole_pairs * dt_s;
    motor->turn -= floorf(motor->turn);

    phase_duty(motor->turn, motor->volts, config->supply_v, duty);
}
