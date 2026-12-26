/**
 * @file    current.c
 * @brief   Test the current sensors. Takes about 7 seconds.
 *
 * Click the button to start, press it again to stop. The shaft jumps to three
 * positions and holds. The encoder is not used.
 * LED: slow blink = waiting, solid = testing or passed, fast flicker = failed.
 */
#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "clock.h"
#include "current_adc.h"
#include "current_test.h"
#include "phase.h"
#include "run_switch.h"
#include "serial.h"

#define PRINT_MS 500U

static void print_ma(float amps)
{
    serial_number((int32_t)(amps * 1000.0F), 6U);
}

static void print_phases(const float amps[3])
{
    serial_text("  U ");
    print_ma(amps[0]);
    serial_text("  V ");
    print_ma(amps[1]);
    serial_text("  W ");
    print_ma(amps[2]);
    serial_text(" mA   sum ");
    print_ma(amps[0] + amps[1] + amps[2]);
}

static const char *fail_text(current_fail_t fail)
{
    switch (fail) {
    case CURRENT_FAIL_SUPPLY:
        return "supply is not 12 V";
    case CURRENT_FAIL_NO_READINGS:
        return "no readings from the ADC";
    case CURRENT_FAIL_ZERO:
        return "a sensor's zero level is wrong";
    case CURRENT_FAIL_TOO_HIGH:
        return "more than 1 A, turned off";
    case CURRENT_FAIL_NO_CURRENT:
        return "almost no current, check the motor wires";
    case CURRENT_FAIL_PATTERN:
        return "currents do not match the driven phase";
    case CURRENT_FAIL_UNEVEN:
        return "the three resistances differ too much";
    case CURRENT_FAIL_NONE:
        break;
    }
    return "unknown";
}

static void print_result(const current_test_t *t)
{
    static const char *const names[3] = {"U", "V", "W"};

    serial_text("noise");
    print_phases(t->noise);
    serial_text("\n");
    clock_delay_ms(20U); /* let the text buffer empty */
    for (int i = 0; i < t->step; i++) {
        serial_text("drive ");
        serial_text(names[i / 2]);
        if ((i % 2) == 0) {
            serial_text(" low ");
        } else {
            serial_text(" high");
        }
        print_phases(t->result[i]);
        serial_text("\n");
        clock_delay_ms(20U);
    }
    if (t->state == CURRENT_TEST_PASSED) {
        serial_text("resistance (milliohm)  U ");
        serial_number((int32_t)(t->ohms[0] * 1000.0F), 5U);
        serial_text("  V ");
        serial_number((int32_t)(t->ohms[1] * 1000.0F), 5U);
        serial_text("  W ");
        serial_number((int32_t)(t->ohms[2] * 1000.0F), 5U);
        serial_text("\nPASSED: current sensing works\n");
    } else {
        serial_text("FAILED: ");
        serial_text(fail_text(t->fail));
        serial_text("\n");
    }
}

static void show_led(current_test_state_t state, uint32_t now_ms)
{
    if (state == CURRENT_TEST_OFF) {
        board_led(((now_ms / 500U) % 2U) == 0U);
    } else if (state == CURRENT_TEST_FAILED) {
        board_led(((now_ms / 50U) % 2U) == 0U);
    } else {
        board_led(true);
    }
}

int main(void)
{
    current_test_t test;
    run_switch_t run_switch;
    bool was_driving = false;
    current_test_state_t last_state = CURRENT_TEST_OFF;

    board_init();
    clock_init();
    serial_init();
    board_pwm_init();
    serial_text("\nCurrent sensor test. Keep the shaft free.\n");
    if (!board_adc_init() || !current_adc_init()) {
        serial_text("ADC did not start\n");
    }
    current_test_init(&test);

    uint32_t last_ms = clock_millis();
    uint32_t printed_ms = last_ms;
    run_switch_init(&run_switch, last_ms);

    while (1) {
        const uint32_t now_ms = clock_millis();
        if (now_ms == last_ms) {
            continue;
        }

        current_test_input_t in = {0};
        in.dt_s = (float)(now_ms - last_ms) / 1000.0F;
        last_ms = now_ms;
        in.run = run_switch_update(&run_switch, board_button_down(), now_ms);
        in.supply_v = board_supply_volts();
        in.have_reading = current_adc_take(in.reading);
        current_test_step(&test, &in);

        float duty[3];
        phase_duty(test.turn, test.volts, in.supply_v, duty);
        board_pwm_set(duty);
        const bool driving = current_test_driving(&test);
        if (driving != was_driving) {
            board_pwm_enable(driving);
        }
        was_driving = driving;

        show_led(test.state, now_ms);
        if (test.state != last_state) {
            last_state = test.state;
            if ((test.state == CURRENT_TEST_PASSED) || (test.state == CURRENT_TEST_FAILED)) {
                print_result(&test); /* the outputs are already off */
            }
        }
        if ((now_ms - printed_ms) >= PRINT_MS) {
            printed_ms = now_ms;
            if (test.state == CURRENT_TEST_OFF) {
                serial_text("click the button to start   raw");
                for (int i = 0; i < 3; i++) {
                    serial_number((int32_t)in.reading[i], 7U);
                }
                serial_text("   supply ");
                serial_number((int32_t)(in.supply_v * 1000.0F), 5U);
                serial_text(" mV\n");
            } else if (driving) {
                serial_text("now  ");
                print_phases(test.amps);
                serial_text("\n");
            }
        }
    }
}
