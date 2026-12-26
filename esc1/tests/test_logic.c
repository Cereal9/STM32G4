/** PC tests for the motor maths and the start/stop button. */
#include <math.h>

#include "../openloop.h"
#include "../run_switch.h"
#include "test.h"

static const openloop_config_t config = {.supply_v = 12.0F,
                                         .target_v = 1.2F,
                                         .ramp_v_s = 2.0F,
                                         .target_rpm = 60.0F,
                                         .ramp_rpm_s = 30.0F,
                                         .pole_pairs = 7.0F};

static void test_first_step_is_gentle(void)
{
    openloop_t m;
    float d[3];
    openloop_reset(&m);
    openloop_step(&m, &config, 0.001F, d);
    for (int i = 0; i < 3; i++) {
        CHECK(fabsf(d[i] - 0.5F) < 0.001F);
    }
}

static void test_speed_voltage_and_balance(void)
{
    openloop_t m;
    float d[3];
    float peak = 0.0F;
    int turns = 0;
    openloop_reset(&m);
    for (int ms = 0; ms < 13000; ms++) {
        const float before = m.turn;
        openloop_step(&m, &config, 0.001F, d);
        CHECK(fabsf(d[0] + d[1] + d[2] - 1.5F) < 0.001F);
        if (ms >= 3000) {
            if (m.turn < before) {
                turns++;
            }
            peak = fmaxf(peak, d[0]);
        }
    }
    CHECK(fabsf(m.rpm - 60.0F) < 0.001F);
    CHECK(turns >= 69 && turns <= 71);  /* 10 s at 1 rev/s with 7 pole pairs */
    CHECK(fabsf(peak - 0.6F) < 0.001F); /* 1.2 V out of 12 V */
}

static void test_reverse_and_order(void)
{
    openloop_config_t back = config;
    openloop_t m;
    float d[3];
    back.target_rpm = -60.0F;
    openloop_reset(&m);
    for (int ms = 0; ms < 5000; ms++) {
        const float before = m.turn;
        openloop_step(&m, &back, 0.001F, d);
        CHECK(m.turn >= 0.0F && m.turn <= 1.0F);
        if (ms > 0 && before > 0.1F) {
            CHECK(m.turn < before);
        }
    }
}

static void test_duty_stays_limited(void)
{
    const float bad_supply[] = {12.0F, 0.0F, -12.0F, NAN};
    for (int k = 0; k < 4; k++) {
        openloop_config_t wild = config;
        openloop_t m;
        float d[3];
        wild.target_v = 100.0F;
        wild.ramp_v_s = 1000.0F;
        wild.supply_v = bad_supply[k];
        openloop_reset(&m);
        for (int ms = 0; ms < 5000; ms++) {
            openloop_step(&m, &wild, 0.001F, d);
            for (int i = 0; i < 3; i++) {
                CHECK(d[i] >= 0.0999F && d[i] <= 0.9001F);
            }
        }
    }
}

static uint32_t now;

static bool hold(run_switch_t *sw, bool down, uint32_t ms)
{
    bool running = false;
    for (uint32_t i = 0; i < ms; i++) {
        now++;
        running = run_switch_update(sw, down, now);
    }
    return running;
}

static void test_button(void)
{
    run_switch_t sw;
    now = UINT32_MAX - 300U; /* also crosses the counter wrap */
    run_switch_init(&sw, now);

    CHECK(!hold(&sw, false, 100));
    CHECK(!hold(&sw, true, 5)); /* a bounce is not a press */
    CHECK(!hold(&sw, false, 100));
    CHECK(!hold(&sw, true, 200)); /* nothing until released */
    CHECK(hold(&sw, false, 100));
    CHECK(hold(&sw, false, 5000));
    CHECK(!hold(&sw, true, 21));    /* stops on the press */
    CHECK(!hold(&sw, false, 1000)); /* and its release does not restart */
    CHECK(!hold(&sw, true, 100));
    CHECK(hold(&sw, false, 100));
}

static void test_usb_unplugged(void)
{
    run_switch_t sw;
    now = 0;
    run_switch_init(&sw, now);
    CHECK(!hold(&sw, true, 5000)); /* powered up without USB */
    CHECK(!hold(&sw, false, 500)); /* USB plugged in */
    CHECK(!hold(&sw, true, 5000)); /* pulled while stopped */
    CHECK(!hold(&sw, false, 500));
    CHECK(!hold(&sw, true, 100));
    CHECK(hold(&sw, false, 100));  /* a real click */
    CHECK(!hold(&sw, true, 5000)); /* pulled while running: stops */
    CHECK(!hold(&sw, false, 500));
}

int main(void)
{
    test_first_step_is_gentle();
    test_speed_voltage_and_balance();
    test_reverse_and_order();
    test_duty_stays_limited();
    test_button();
    test_usb_unplugged();
    (void)printf("all tests passed\n");
    return 0;
}
