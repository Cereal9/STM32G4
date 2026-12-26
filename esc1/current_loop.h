/**
 * @file    current_loop.h
 * @brief   Field-oriented current control: sets the voltage that gives a wanted current.
 *
 * The current is split into two parts that turn with the rotor: q makes torque,
 * d only heats the motor and is held at zero. No register access.
 */
#ifndef CURRENT_LOOP_H
#define CURRENT_LOOP_H

typedef struct {
    float ohms;    /**< Phase resistance, for a first guess at the voltage. */
    float ki;      /**< V per A per second. */
    float limit_v; /**< Largest phase voltage. */
} current_loop_config_t;

typedef struct {
    float d_amps; /**< Measured. */
    float q_amps; /**< Measured. Positive pushes forwards. */
    float d_integral;
    float q_integral;
    float turn;  /**< Result: electrical angle for phase_duty(). */
    float volts; /**< Result: voltage for phase_duty(). */
} current_loop_t;

/** @brief Forget the past. Call when the outputs turn off. */
void current_loop_reset(current_loop_t *loop);

/**
 * @brief Run one step, about once per millisecond.
 * @param amps          Measured phase currents.
 * @param q_target      Wanted torque current, in amps.
 * @param measured_turn Electrical angle of the rotor when @p amps was measured.
 * @param applied_turn  Electrical angle of the rotor when the result will be used.
 */
void current_loop_step(current_loop_t *loop, const current_loop_config_t *config,
                       const float amps[3], float q_target, float measured_turn, float applied_turn,
                       float dt_s);

#endif /* CURRENT_LOOP_H */
