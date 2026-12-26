/**
 * @file    spin.c
 * @brief   Turn the gimbal motor slowly, without the encoder.
 *
 * Click the button to start, press it again to stop.
 * LED: one slow blink per second = stopped, fast flicker = driving the motor.
 */
#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "clock.h"
#include "openloop.h"
#include "run_switch.h"

/*
 * Change these to experiment. Motor: DFRobot FIT1034, 7 pole pairs, 0.4 A
 * rated, 1 A max, phase resistance listed as 2.3 ohm. At 1.2 V the current
 * cannot pass 1.2 / 2.3 = 0.52 A, even with the shaft held still.
 */
static const openloop_config_t config = {
    .supply_v = 12.0F,
    .target_v = 1.2F,
    .ramp_v_s = 2.0F,
    .target_rpm = 60.0F,
    .ramp_rpm_s = 30.0F,
    .pole_pairs = 7.0F,
};

static bool blink(uint32_t now_ms, uint32_t half_period_ms)
{
    return ((now_ms / half_period_ms) % 2U) == 0U;
}

int main(void)
{
    openloop_t motor;
    run_switch_t run_switch;
    bool was_running = false;
    float duty[3];

    board_init();
    clock_init();
    board_pwm_init();
    openloop_reset(&motor);

    uint32_t last_ms = clock_millis();
    run_switch_init(&run_switch, last_ms);

    while (1) {
        const uint32_t now_ms = clock_millis();
        if (now_ms == last_ms) {
            continue;
        }
        const float dt_s = (float)(now_ms - last_ms) / 1000.0F;
        last_ms = now_ms;

        const bool running = run_switch_update(&run_switch, board_button_down(), now_ms);

        if (running) {
            if (!was_running) {
                openloop_reset(&motor);
            }
            openloop_step(&motor, &config, dt_s, duty);
            board_pwm_set(duty);
            board_led(blink(now_ms, 50U));
        } else {
            board_led(blink(now_ms, 500U));
        }

        if (running != was_running) {
            board_pwm_enable(running);
        }
        was_running = running;
    }
}
