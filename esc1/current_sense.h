/**
 * @file    current_sense.h
 * @brief   Turns amplifier readings into phase currents. No register access.
 *
 * MB1419 schematic, sheets 5 and 6: each phase has a 0.003 ohm shunt between its
 * low-side transistor and ground. 1.5k from the shunt, 22k to 3.3 V and 2.2k to
 * ground meet at the amplifier input, which has a gain of 16. That gives
 * 27.4 mV per amp around a zero level of 2.06 V.
 *
 * Current is positive when it flows out of the board into the motor.
 */
#ifndef CURRENT_SENSE_H
#define CURRENT_SENSE_H

#include <stdbool.h>
#include <stdint.h>

/** Readings are the sum of four 12-bit conversions. */
#define CURRENT_FULL_SCALE (4.0F * 4095.0F)

#define CURRENT_GAIN         16.0F
#define CURRENT_VOLTS_PER_A  (0.003F * (4.0F / 7.0F) * CURRENT_GAIN)
#define CURRENT_AMPS_PER_LSB (3.3F / (CURRENT_FULL_SCALE * CURRENT_VOLTS_PER_A))

/** @brief True if a zero-current reading is close to the expected 2.06 V. */
bool current_zero_ok(float reading);

/** @brief Convert one averaged reading to amps, given the reading at zero current. */
float current_amps(float reading, float zero);

/** Learns the zero levels whenever the outputs are off. Start it as all zeros. */
typedef struct {
    bool ready; /**< zero[] is valid. */
    float zero[3];
    float sum[3];
    uint32_t count;
} current_zero_t;

/** @brief Feed in a reading taken with the outputs off. Needs about 550 of them. */
void current_zero_learn(current_zero_t *z, const float reading[3]);

/** @brief Call while the outputs are on: drops a half-finished average. */
void current_zero_pause(current_zero_t *z);

/**
 * @brief Size of the three-phase current that points along @p turn.
 *
 * Uses the same angles as phase_duty(): a voltage applied at @p turn makes a
 * current along @p turn when the rotor is still.
 */
float current_along(float turn, const float amps[3]);

#endif /* CURRENT_SENSE_H */
