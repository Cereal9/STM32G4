/**
 * @file    speed.c
 * @brief   Hold the motor at the speed set by the blue knob, 0 to 200 rpm.
 *
 * Click the button to start, press it again to stop. After a fault, press once
 * to clear it and click again to restart.
 * LED: slow blink = stopped, solid = running, fast flicker = calibrating or fault.
 */
#include <stdbool.h>
#include <stdint.h>

#include "as5600.h"
#include "board.h"
#include "clock.h"
#include "controller.h"
#include "current_adc.h"
#include "current_sense.h"
#include "i2c.h"
#include "motor_config.h"
#include "run_switch.h"
#include "serial.h"

#define PRINT_MS      200U
#define KNOB_DEADBAND 0.03F /* the bottom of the knob is a true zero */
#define KNOB_FILTER   0.02F

static const char *state_name(const controller_t *c)
{
    switch (c->state) {
    case CONTROLLER_OFF:
        return "stopped, click the button to start";
    case CONTROLLER_CALIBRATING:
        return "calibrating, let it move freely";
    case CONTROLLER_RUNNING:
        return "running";
    case CONTROLLER_FAULT:
        break;
    }

    switch (c->fault) {
    case FAULT_SUPPLY:
        return "FAULT: supply is not 12 V";
    case FAULT_ENCODER:
        return "FAULT: encoder stopped answering";
    case FAULT_CALIBRATION:
        return "FAULT: shaft did not follow in calibration";
    case FAULT_STALL:
        return "FAULT: shaft blocked, or encoder slipped";
    case FAULT_OVERSPEED:
        return "FAULT: too fast";
    case FAULT_CURRENT_SENSOR:
        return "FAULT: current sensors, or a motor wire";
    case FAULT_OVERCURRENT:
        return "FAULT: too much current";
    case FAULT_NONE:
        break;
    }
    return "FAULT";
}

static void show_led(controller_state_t state, uint32_t now_ms)
{
    uint32_t half_period_ms = 50U;

    if (state == CONTROLLER_RUNNING) {
        board_led(true);
        return;
    }
    if (state == CONTROLLER_OFF) {
        half_period_ms = 500U;
    }
    board_led(((now_ms / half_period_ms) % 2U) == 0U);
}

static void print_status(const controller_t *c, float knob_rpm, float supply_v)
{
    serial_text("knob ");
    serial_number((int32_t)knob_rpm, 3U);
    serial_text(" rpm   speed ");
    serial_number((int32_t)c->rpm, 4U);
    serial_text(" rpm   current ");
    serial_number((int32_t)(c->current.q_amps * 1000.0F), 4U);
    serial_text(" mA   supply ");
    serial_number((int32_t)(supply_v * 1000.0F), 5U);
    serial_text(" mV   ");
    serial_text(state_name(c));
    serial_text("\n");
}

int main(void)
{
    controller_t controller;
    run_switch_t run_switch;
    current_zero_t zero = {0};
    bool was_driving = false;
    float knob = 0.0F;

    board_init();
    clock_init();
    serial_init();
    board_pwm_init();
    const bool adc_ok = board_adc_init() && current_adc_init();
    clock_delay_ms(20U); /* the AS5600 needs 10 ms after power-up */
    i2c_init();
    controller_init(&controller);
    serial_text("\nSpeed control. The blue knob sets the speed.\n");
    if (!adc_ok) {
        serial_text("ADC did not start\n");
    }

    uint32_t last_ms = clock_millis();
    uint32_t printed_ms = last_ms;
    run_switch_init(&run_switch, last_ms);

    while (1) {
        const uint32_t now_ms = clock_millis();
        if (now_ms == last_ms) {
            continue;
        }

        as5600_sample_t sample = {0U, false, false, false};
        controller_input_t in = {0};
        in.dt_s = (float)(now_ms - last_ms) / 1000.0F;
        last_ms = now_ms;
        in.run = run_switch_update(&run_switch, board_button_down(), now_ms);
        in.encoder_ok = (as5600_read(i2c_read, &sample) == 0) && sample.magnet_ok;
        in.angle = sample.angle;
        in.supply_v = board_supply_volts();

        knob += (board_knob() - knob) * KNOB_FILTER;
        in.target_rpm = 0.0F;
        if (knob > KNOB_DEADBAND) {
            in.target_rpm = knob * KNOB_MAX_RPM;
        }

        in.current_ok = false;
        float reading[3];
        if (current_adc_take(reading)) {
            in.current_ok = zero.ready;
            for (int i = 0; i < 3; i++) {
                in.amps[i] = current_amps(reading[i], zero.zero[i]);
            }
            if (was_driving) {
                current_zero_pause(&zero);
            } else {
                current_zero_learn(&zero, reading);
            }
        }

        controller_step(&controller, &motor_config, &in);

        const bool driving = controller_driving(&controller);
        board_pwm_set(controller.duty);
        if (driving != was_driving) {
            board_pwm_enable(driving);
        }
        was_driving = driving;

        show_led(controller.state, now_ms);
        if ((now_ms - printed_ms) >= PRINT_MS) {
            printed_ms = now_ms;
            print_status(&controller, in.target_rpm, in.supply_v);
        }
    }
}
