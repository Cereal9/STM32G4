/**
 * @file    openloop.h
 * @brief   Open-loop motor drive: a slowly turning voltage the rotor follows.
 *
 * No sensor is involved, so nothing here knows whether the motor really turns.
 */
#ifndef OPENLOOP_H
#define OPENLOOP_H

typedef struct {
    float supply_v;   /**< Bench supply voltage. */
    float target_v;   /**< Peak phase voltage. This sets the motor current. */
    float ramp_v_s;   /**< How fast the voltage rises, V per second. */
    float target_rpm; /**< Shaft speed. Negative turns the other way. */
    float ramp_rpm_s; /**< How fast the speed changes, rpm per second. */
    float pole_pairs;
} openloop_config_t;

typedef struct {
    float turn; /**< Electrical angle in turns, 0.0 up to 1.0. */
    float rpm;
    float volts;
} openloop_t;

/** @brief Start again from standstill with no voltage. */
void openloop_reset(openloop_t *motor);

/**
 * @brief Move forward by @p dt_s seconds and work out the three duty cycles.
 * @param[out] duty  High-side on-time for U, V and W. Always within 0.1 to 0.9,
 *                   so the low sides switch every cycle and keep the
 *                   high-side gate drivers charged.
 */
void openloop_step(openloop_t *motor, const openloop_config_t *config, float dt_s, float duty[3]);

#endif /* OPENLOOP_H */
