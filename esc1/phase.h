/**
 * @file    phase.h
 * @brief   Turns a voltage and an electrical angle into three duty cycles.
 */
#ifndef PHASE_H
#define PHASE_H

/**
 * @brief Three sine waves, a third of a turn apart, centred on 50% duty.
 * @param turn      Electrical angle in turns. Any value is accepted.
 * @param volts     Peak phase voltage.
 * @param supply_v  Bench supply voltage.
 * @param[out] duty High-side on-time for U, V and W. Always within 0.1 to 0.9,
 *                  so the low sides switch every cycle and keep the high-side
 *                  gate drivers charged.
 */
void phase_duty(float turn, float volts, float supply_v, float duty[3]);

/** @brief Move @p now towards @p target by at most @p max_step. */
float phase_ramp(float now, float target, float max_step);

#endif /* PHASE_H */
