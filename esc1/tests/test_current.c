/** Runs the current sensor test on a simulated motor and sensor circuit. */
#include <math.h>
#include <string.h>

#include "../current_sense.h"
#include "../current_test.h"
#include "../phase.h"
#include "test.h"

typedef struct {
    float ohms[3];
    int wiring[3];  /* which phase each sensor really sees */
    float sign;     /* -1: amplifier inputs swapped */
    float extra_mv; /* error of the zero level */
    bool dead;      /* no readings */
    float supply;
} bench_t;

static const bench_t good = {{2.3F, 2.3F, 2.3F}, {0, 1, 2}, 1.0F, 20.0F, false, 12.0F};

static float noise(void)
{
    static uint32_t state = 1U;
    state = (state * 1664525U) + 1013904223U;
    return ((float)(state >> 16U) / 32768.0F) - 1.0F;
}

/* The circuit from the schematic, solved directly, not using current_sense.h. */
static float sensor(float amps, float extra_mv)
{
    const float shunt = -0.003F * amps;
    const float input = ((3.3F / 22.0F) + (shunt / 1.5F)) / ((1 / 22.0F) + (1 / 1.5F) + (1 / 2.2F));
    const float volts = (input * 16.0F) + (extra_mv / 1000.0F);
    return (volts / 3.3F * 4095.0F * 4.0F) + (noise() * 2.0F);
}

/* Star-connected resistors, with voltage lost to dead time in each phase. */
static void motor(const bench_t *b, const float duty[3], float amps[3])
{
    float v[3];
    float g_sum = 0.0F;
    float gv_sum = 0.0F;

    for (int i = 0; i < 3; i++) {
        const float wanted = (duty[i] - 0.5F) * b->supply;
        float lost = 0.24F; /* 1 us of 50 us, at 12 V */
        if (fabsf(wanted) < 0.24F) {
            lost = fabsf(wanted);
        }
        v[i] = wanted - copysignf(lost, wanted);
        g_sum += 1.0F / b->ohms[i];
        gv_sum += v[i] / b->ohms[i];
    }
    for (int i = 0; i < 3; i++) {
        amps[i] = (v[i] - (gv_sum / g_sum)) / b->ohms[i];
    }
}

static current_test_t run(const bench_t *b, int ms)
{
    current_test_t t;
    float amps[3] = {0.0F, 0.0F, 0.0F};

    current_test_init(&t);
    for (int k = 0; k < ms; k++) {
        current_test_input_t in = {.run = true, .supply_v = b->supply, .dt_s = 0.001F};
        in.have_reading = !b->dead;
        for (int i = 0; i < 3; i++) {
            in.reading[i] = sensor(b->sign * amps[b->wiring[i]], b->extra_mv);
        }
        current_test_step(&t, &in);
        memset(amps, 0, sizeof(amps));
        if (current_test_driving(&t)) {
            float duty[3];
            phase_duty(t.turn, t.volts, b->supply, duty);
            motor(b, duty, amps);
        }
    }
    return t;
}

static current_fail_t failure(const bench_t *b)
{
    const current_test_t t = run(b, 8000);
    CHECK(t.state == CURRENT_TEST_FAILED);
    CHECK(!current_test_driving(&t) && t.volts == 0.0F);
    return t.fail;
}

int main(void)
{
    /* Conversion, against the circuit solved separately. */
    const float zero = sensor(0.0F, 0.0F);
    CHECK(current_zero_ok(zero));
    CHECK(!current_zero_ok(0.0F) && !current_zero_ok(CURRENT_FULL_SCALE));
    for (float amps = -5.0F; amps <= 5.0F; amps += 0.5F) {
        CHECK(fabsf(current_amps(sensor(amps, 0.0F), zero) - amps) < 0.04F);
    }

    /* Current along a voltage angle. */
    for (float turn = -1.0F; turn < 1.0F; turn += 0.05F) {
        float amps[3];
        for (int i = 0; i < 3; i++) {
            amps[i] = 0.3F * sinf(6.2831853F * (turn - ((float)i / 3.0F)));
        }
        CHECK(fabsf(current_along(turn, amps) - 0.3F) < 0.001F);
        CHECK(fabsf(current_along(turn + 0.25F, amps)) < 0.001F);
    }

    /* A good board passes, and finds the resistance in spite of the dead time. */
    current_test_t t = run(&good, 8000);
    CHECK(t.state == CURRENT_TEST_PASSED && !current_test_driving(&t));
    for (int i = 0; i < 3; i++) {
        (void)printf("  phase %d: %.3f ohm, noise %.1f mA\n", i, (double)t.ohms[i],
                     (double)(t.noise[i] * 1000.0F));
        CHECK(fabsf(t.ohms[i] - 2.3F) < 0.15F);
    }

    /* Every kind of fault is caught. */
    bench_t b = good;
    b.sign = -1.0F;
    CHECK(failure(&b) == CURRENT_FAIL_PATTERN);
    b = good;
    b.wiring[0] = 1;
    b.wiring[1] = 0;
    CHECK(failure(&b) == CURRENT_FAIL_PATTERN);
    b = good;
    b.ohms[2] = 1e5F; /* one wire open */
    CHECK(failure(&b) == CURRENT_FAIL_PATTERN);
    b = good;
    b.ohms[0] = b.ohms[1] = b.ohms[2] = 1e5F;
    CHECK(failure(&b) == CURRENT_FAIL_NO_CURRENT);
    b = good;
    b.ohms[0] = b.ohms[1] = b.ohms[2] = 0.3F;
    CHECK(failure(&b) == CURRENT_FAIL_TOO_HIGH);
    b = good;
    b.extra_mv = 400.0F;
    CHECK(failure(&b) == CURRENT_FAIL_ZERO);
    b = good;
    b.dead = true;
    CHECK(failure(&b) == CURRENT_FAIL_NO_READINGS);
    b = good;
    b.supply = 4.6F;
    CHECK(failure(&b) == CURRENT_FAIL_SUPPLY);
    b.supply = NAN;
    CHECK(failure(&b) == CURRENT_FAIL_SUPPLY);

    /* The zero levels are learned with the outputs off. */
    current_zero_t z = {0};
    const float level[3] = {10141.0F, 10111.0F, 10148.0F};
    for (int i = 0; i < 549; i++) {
        current_zero_learn(&z, level);
        CHECK(!z.ready);
    }
    current_zero_pause(&z); /* the motor started: begin again */
    for (int i = 0; i < 550; i++) {
        CHECK(!z.ready);
        current_zero_learn(&z, level);
    }
    CHECK(z.ready && fabsf(z.zero[0] - 10141.0F) < 0.5F && fabsf(z.zero[2] - 10148.0F) < 0.5F);
    const float broken[3] = {10141.0F, 0.0F, 10148.0F};
    for (int i = 0; i < 550; i++) {
        current_zero_learn(&z, broken);
    }
    CHECK(!z.ready);

    /* The button stops it at once, and the next start begins again. */
    t = run(&good, 3000);
    CHECK(current_test_driving(&t));
    current_test_input_t stop = {.run = false, .supply_v = 12.0F, .dt_s = 0.001F};
    current_test_step(&t, &stop);
    CHECK(t.state == CURRENT_TEST_OFF && !current_test_driving(&t) && t.volts == 0.0F);

    (void)printf("current sensor tests passed\n");
    return 0;
}
