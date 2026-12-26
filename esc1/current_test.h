/**
 * @file    current_test.h
 * @brief   Checks the current sensors by driving known voltages into the motor.
 *
 * With the transistors off it learns each sensor's zero and noise. Then it holds
 * the shaft on phase U, V and W in turn, at a low and a high voltage. The driven
 * phase must carry the current, the other two must return half each, and the
 * difference between the two voltages gives the resistance. Using the difference
 * cancels the fixed voltage lost in the 1 us dead time.
 * No register access: the PC tests run it on a simulated motor.
 */
#ifndef CURRENT_TEST_H
#define CURRENT_TEST_H

#include <stdbool.h>
#include <stdint.h>

#define CURRENT_TEST_LOW_V  0.6F
#define CURRENT_TEST_HIGH_V 1.2F
#define CURRENT_TEST_STEPS  6 /**< U low, U high, V low, V high, W low, W high. */

typedef enum {
    CURRENT_TEST_OFF,
    CURRENT_TEST_ZERO,
    CURRENT_TEST_NOISE,
    CURRENT_TEST_DRIVE,
    CURRENT_TEST_PASSED,
    CURRENT_TEST_FAILED
} current_test_state_t;

typedef enum {
    CURRENT_FAIL_NONE,
    CURRENT_FAIL_SUPPLY,
    CURRENT_FAIL_NO_READINGS,
    CURRENT_FAIL_ZERO,       /**< Zero level far from 2.06 V. */
    CURRENT_FAIL_TOO_HIGH,   /**< Over CURRENT_TEST_MAX_A: outputs turned off. */
    CURRENT_FAIL_NO_CURRENT, /**< Almost nothing flows: motor wire open. */
    CURRENT_FAIL_PATTERN,    /**< Wrong phase, wrong sign, or they do not add up to 0. */
    CURRENT_FAIL_UNEVEN      /**< The three resistances differ too much. */
} current_fail_t;

typedef struct {
    bool run;
    bool have_reading;
    float reading[3];
    float supply_v;
    float dt_s;
} current_test_input_t;

typedef struct {
    current_test_state_t state;
    current_fail_t fail;
    int step;
    float turn;  /**< Electrical angle to apply. */
    float volts; /**< Voltage to apply. */
    float amps[3];
    float zero[3];
    float noise[3];                      /**< Of the 1 ms averages, in amps rms. */
    float result[CURRENT_TEST_STEPS][3]; /**< Average amps in U, V and W. */
    float ohms[3];                       /**< Phase resistance, driven along U, V and W. */

    float time_s;
    float sum[3];
    uint32_t count;
    uint32_t missed;
} current_test_t;

void current_test_init(current_test_t *t);

/** @brief Run one step, about once per millisecond. */
void current_test_step(current_test_t *t, const current_test_input_t *in);

/** @brief True while the outputs should be on. */
bool current_test_driving(const current_test_t *t);

#endif /* CURRENT_TEST_H */
