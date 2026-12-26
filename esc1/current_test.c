/**
 * @file    current_test.c
 * @brief   See current_test.h.
 */
#include "current_test.h"

#include <math.h>

#include "current_sense.h"
#include "phase.h"

#define ZERO_S    0.5F
#define NOISE_S   0.5F
#define SETTLE_S  0.6F /* ramp up and let the shaft stop swinging */
#define AVERAGE_S 0.4F
#define RAMP_V_S  3.0F

#define SUPPLY_MIN_V 10.0F
#define SUPPLY_MAX_V 14.0F
#define MAX_A        1.0F /* the motor's listed maximum */
#define MIN_A        0.05F
#define MAX_MISSED   5U

static void restart_sums(current_test_t *t)
{
    t->time_s = 0.0F;
    t->count = 0U;
    for (int i = 0; i < 3; i++) {
        t->sum[i] = 0.0F;
    }
}

static void finish(current_test_t *t, current_test_state_t state, current_fail_t fail)
{
    t->state = state;
    t->fail = fail;
    t->volts = 0.0F;
}

void current_test_init(current_test_t *t)
{
    *t = (current_test_t){0};
}

bool current_test_driving(const current_test_t *t)
{
    return t->state == CURRENT_TEST_DRIVE;
}

static void learn_zero(current_test_t *t, const current_test_input_t *in)
{
    for (int i = 0; i < 3; i++) {
        t->sum[i] += in->reading[i];
    }
    t->count++;
    if (t->time_s < ZERO_S) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        t->zero[i] = t->sum[i] / (float)t->count;
        if (!current_zero_ok(t->zero[i])) {
            finish(t, CURRENT_TEST_FAILED, CURRENT_FAIL_ZERO);
            return;
        }
    }
    restart_sums(t);
    t->state = CURRENT_TEST_NOISE;
}

static void measure_noise(current_test_t *t)
{
    for (int i = 0; i < 3; i++) {
        t->sum[i] += t->amps[i] * t->amps[i];
    }
    t->count++;
    if (t->time_s < NOISE_S) {
        return;
    }
    for (int i = 0; i < 3; i++) {
        t->noise[i] = sqrtf(t->sum[i] / (float)t->count);
    }
    restart_sums(t);
    t->state = CURRENT_TEST_DRIVE;
}

/* The driven phase carries +I and the other two return -I/2 each. */
static bool pattern_ok(const float amps[3], int driven, float size)
{
    const float margin = 0.03F + (0.15F * size);
    float total = 0.0F;

    for (int i = 0; i < 3; i++) {
        float expected = -0.5F * size;
        if (i == driven) {
            expected = size;
        }
        if (fabsf(amps[i] - expected) > margin) {
            return false;
        }
        total += amps[i];
    }
    return fabsf(total) < margin;
}

static void judge(current_test_t *t)
{
    float low_ohms = 1e6F;
    float high_ohms = 0.0F;

    for (int phase = 0; phase < 3; phase++) {
        const float *low = t->result[2 * phase];
        const float *high = t->result[(2 * phase) + 1];
        const float turn = 0.25F + ((float)phase / 3.0F);
        const float size = current_along(turn, high);
        const float change = size - current_along(turn, low);

        if ((fabsf(high[0]) + fabsf(high[1]) + fabsf(high[2])) < (2.0F * MIN_A)) {
            finish(t, CURRENT_TEST_FAILED, CURRENT_FAIL_NO_CURRENT);
            return;
        }
        if ((size < MIN_A) || (change < (0.5F * MIN_A)) || !pattern_ok(high, phase, size)) {
            finish(t, CURRENT_TEST_FAILED, CURRENT_FAIL_PATTERN);
            return;
        }
        t->ohms[phase] = (CURRENT_TEST_HIGH_V - CURRENT_TEST_LOW_V) / change;
        low_ohms = fminf(low_ohms, t->ohms[phase]);
        high_ohms = fmaxf(high_ohms, t->ohms[phase]);
    }
    if (high_ohms > (1.3F * low_ohms)) {
        finish(t, CURRENT_TEST_FAILED, CURRENT_FAIL_UNEVEN);
        return;
    }
    finish(t, CURRENT_TEST_PASSED, CURRENT_FAIL_NONE);
}

static void drive(current_test_t *t, const current_test_input_t *in)
{
    for (int i = 0; i < 3; i++) {
        if (fabsf(t->amps[i]) > MAX_A) {
            finish(t, CURRENT_TEST_FAILED, CURRENT_FAIL_TOO_HIGH);
            return;
        }
    }

    if (t->time_s > SETTLE_S) {
        for (int i = 0; i < 3; i++) {
            t->sum[i] += t->amps[i];
        }
        t->count++;
    }
    if (t->time_s > (SETTLE_S + AVERAGE_S)) {
        for (int i = 0; i < 3; i++) {
            t->result[t->step][i] = t->sum[i] / (float)t->count;
        }
        restart_sums(t);
        t->step++;
        if (t->step == CURRENT_TEST_STEPS) {
            judge(t);
            return;
        }
    }

    float target = CURRENT_TEST_LOW_V;
    if ((t->step % 2) == 1) {
        target = CURRENT_TEST_HIGH_V;
    }
    t->turn = 0.25F + ((float)(t->step / 2) / 3.0F); /* phase_duty() peaks a quarter turn in */
    t->volts = phase_ramp(t->volts, target, RAMP_V_S * in->dt_s);
}

void current_test_step(current_test_t *t, const current_test_input_t *in)
{
    if (!in->run) {
        finish(t, CURRENT_TEST_OFF, CURRENT_FAIL_NONE);
        return;
    }
    if ((t->state == CURRENT_TEST_PASSED) || (t->state == CURRENT_TEST_FAILED)) {
        return;
    }
    if (t->state == CURRENT_TEST_OFF) {
        current_test_init(t);
        t->state = CURRENT_TEST_ZERO;
    }

    if (!((in->supply_v >= SUPPLY_MIN_V) && (in->supply_v <= SUPPLY_MAX_V))) {
        finish(t, CURRENT_TEST_FAILED, CURRENT_FAIL_SUPPLY);
        return;
    }
    if (!in->have_reading) {
        t->missed++;
        if (t->missed > MAX_MISSED) {
            finish(t, CURRENT_TEST_FAILED, CURRENT_FAIL_NO_READINGS);
        }
        return;
    }
    t->missed = 0U;
    t->time_s += in->dt_s;

    if (t->state == CURRENT_TEST_ZERO) {
        learn_zero(t, in);
        return;
    }
    for (int i = 0; i < 3; i++) {
        t->amps[i] = current_amps(in->reading[i], t->zero[i]);
    }
    if (t->state == CURRENT_TEST_NOISE) {
        measure_noise(t);
    } else {
        drive(t, in);
    }
}
