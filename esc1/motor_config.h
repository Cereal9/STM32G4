/**
 * @file    motor_config.h
 * @brief   Settings for the DFRobot FIT1034 gimbal motor, shared with the tests.
 *
 * 7 pole pairs, 0.4 A rated, 1 A max. The current test measured 3.5 ohm per
 * phase (listed as 2.3). Even if the current sensors failed, 2.0 V could drive
 * at most 2.0 / 3.5 = 0.57 A.
 */
#ifndef MOTOR_CONFIG_H
#define MOTOR_CONFIG_H

#include "controller.h"

/** Speed with the blue knob fully up. */
#define KNOB_MAX_RPM 200.0F

static const controller_config_t motor_config = {
    .supply_v = 12.0F,
    .supply_min_v = 10.0F,
    .supply_max_v = 14.0F,
    /* 2.0 V keeps the low sides on long enough to read the shunts, see current_adc.c. */
    .current = {.ohms = 3.5F, .ki = 500.0F, .limit_v = 2.0F},
    .calibrate_v = 1.2F,
    .limit_a = 0.35F,
    .trip_a = 0.8F,
    .pole_pairs = 7.0F,
    /* Tuned against a simulated finger press. In the simulation it stays steady
       with ki up to 0.09 or kp up to 0.004, over a range of motor and sensor errors. */
    .kp = 0.003F,
    .ki = 0.05F,
    .ramp_rpm_s = 200.0F,
    .filter_s = 0.008F,
    /* AS5600 filter 2.2 ms (datasheet, SF = 00), I2C read 0.6 ms, half a step. */
    .delay_s = 0.0033F,
    .overspeed_rpm = 400.0F,
};

#endif /* MOTOR_CONFIG_H */
