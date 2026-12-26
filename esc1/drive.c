/**
 * @file    drive.c
 * @brief   Hold the motor at the speed the Nucleo sends over CAN.
 *
 * Click the button to start, press it again to stop. If the speed messages stop
 * for 0.1 s the motor turns off, and it takes a new click to start again.
 * LED: slow blink = stopped, solid = running, fast flicker = calibrating,
 * fault, or no messages.
 */
#include <stdbool.h>
#include <stdint.h>

#include "as5600.h"
#include "board.h"
#include "can.h"
#include "clock.h"
#include "controller.h"
#include "current_adc.h"
#include "current_sense.h"
#include "i2c.h"
#include "motor_config.h"
#include "run_switch.h"
#include "serial.h"
#include "speed_link.h"

#define PRINT_MS 200U
#define RX_SLOTS 3U /* frames the CAN controller can hold */

static speed_state_t fault_state(controller_fault_t fault)
{
    switch (fault) {
    case FAULT_SUPPLY:
        return SPEED_FAULT_SUPPLY;
    case FAULT_ENCODER:
        return SPEED_FAULT_ENCODER;
    case FAULT_CALIBRATION:
        return SPEED_FAULT_CALIBRATION;
    case FAULT_STALL:
        return SPEED_FAULT_STALL;
    case FAULT_OVERSPEED:
        return SPEED_FAULT_OVERSPEED;
    case FAULT_CURRENT_SENSOR:
        return SPEED_FAULT_CURRENT_SENSOR;
    case FAULT_OVERCURRENT:
        return SPEED_FAULT_OVERCURRENT;
    case FAULT_NONE:
        break;
    }
    return SPEED_STOPPED;
}

static speed_state_t drive_state(const controller_t *c, bool commanded)
{
    switch (c->state) {
    case CONTROLLER_CALIBRATING:
        return SPEED_CALIBRATING;
    case CONTROLLER_RUNNING:
        return SPEED_RUNNING;
    case CONTROLLER_FAULT:
        return fault_state(c->fault);
    case CONTROLLER_OFF:
        break;
    }
    if (!commanded) {
        return SPEED_NO_COMMANDS;
    }
    return SPEED_STOPPED;
}

static void read_commands(speed_watch_t *watch, uint32_t now_ms)
{
    for (uint32_t i = 0U; i < RX_SLOTS; i++) {
        can_frame_t frame;
        int16_t rpm = 0;
        if (!can_receive(&frame)) {
            return;
        }
        if (speed_read_command(&frame, &rpm)) {
            speed_watch_heard(watch, rpm, now_ms);
        }
    }
}

static void show_led(speed_state_t state, uint32_t now_ms)
{
    uint32_t half_period_ms = 50U;

    if (state == SPEED_RUNNING) {
        board_led(true);
        return;
    }
    if (state == SPEED_STOPPED) {
        half_period_ms = 500U;
    }
    board_led(((now_ms / half_period_ms) % 2U) == 0U);
}

static void print_status(const speed_status_t *status, int16_t target, float volts)
{
    serial_text("target ");
    serial_number((int32_t)target, 4U);
    serial_text(" rpm   speed ");
    serial_number((int32_t)status->rpm, 4U);
    serial_text(" rpm   current ");
    serial_number((int32_t)status->current_ma, 4U);
    serial_text(" mA   volts ");
    serial_number((int32_t)(volts * 1000.0F), 4U);
    serial_text(" mV   supply ");
    serial_number((int32_t)status->supply_mv, 5U);
    serial_text(" mV   ");
    serial_text(speed_state_text(status->state));
    serial_text("\n");
}

int main(void)
{
    controller_t controller;
    run_switch_t run_switch;
    speed_watch_t watch = {0};
    current_zero_t zero = {0};
    bool was_driving = false;

    board_init();
    clock_init();
    serial_init();
    board_pwm_init();
    const bool adc_ok = board_adc_init() && current_adc_init();
    clock_delay_ms(20U); /* the AS5600 needs 10 ms after power-up */
    i2c_init();
    board_can_init();
    controller_init(&controller);
    serial_text("\nSpeed over CAN. The Nucleo sets the speed.\n");
    if (!adc_ok) {
        serial_text("ADC did not start\n");
    }
    if (!can_init(false)) {
        serial_text("CAN did not start\n");
    }

    uint32_t last_ms = clock_millis();
    uint32_t printed_ms = last_ms;
    uint32_t sent_ms = last_ms;
    run_switch_init(&run_switch, last_ms);

    while (1) {
        const uint32_t now_ms = clock_millis();
        if (now_ms == last_ms) {
            continue;
        }

        read_commands(&watch, now_ms);
        const bool commanded = speed_watch_update(&watch, now_ms);

        as5600_sample_t sample = {0U, false, false, false};
        controller_input_t in = {0};
        in.dt_s = (float)(now_ms - last_ms) / 1000.0F;
        last_ms = now_ms;
        in.run = run_switch_update(&run_switch, board_button_down(), now_ms);
        if (!commanded) {
            run_switch_stop(&run_switch);
            in.run = false;
        }
        in.encoder_ok = (as5600_read(i2c_read, &sample) == 0) && sample.magnet_ok;
        in.angle = sample.angle;
        in.supply_v = board_supply_volts();
        in.target_rpm = (float)watch.rpm;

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

        const speed_status_t status = {
            .rpm = (int16_t)controller.rpm,
            .supply_mv = (uint16_t)(in.supply_v * 1000.0F),
            .state = drive_state(&controller, commanded),
            .current_ma = (int16_t)(controller.current.q_amps * 1000.0F),
        };
        show_led(status.state, now_ms);

        if ((now_ms - sent_ms) >= SPEED_STATUS_MS) {
            sent_ms = now_ms;
            const can_frame_t frame = speed_status_frame(&status);
            (void)can_send(&frame);  /* the next one follows in 50 ms */
            (void)can_poll_status(); /* rejoins the bus after a bus-off */
        }
        if ((now_ms - printed_ms) >= PRINT_MS) {
            printed_ms = now_ms;
            print_status(&status, watch.rpm, controller.volts);
        }
    }
}
