/**
 * @file    drive.c
 * @brief   Set the ESC1's motor speed over CAN, from the keyboard.
 *
 * In the serial terminal: + and - change the speed by 20 rpm (below zero is
 * reverse), space sets it to 0. The ESC1's own button starts and stops the
 * motor. If the ESC1 goes quiet the speed goes back to 0.
 *
 * CAN Pal: TX to PA12, RX to PA11 (FDCAN1, AF9, STM32G474RE datasheet).
 * LD2: solid = the ESC1 answers, fast flicker = it does not.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "can.h"
#include "can_link.h"
#include "clock.h"
#include "nucleo.h"
#include "speed_link.h"
#include "uart.h"

#define STEP_RPM       20
#define PRINT_MS       250U
#define STATUS_LOST_MS 300U

static int16_t read_keys(int16_t target)
{
    int32_t rpm = target;
    char key = '\0';

    if (!uart_getc(&key)) {
        return target;
    }
    if ((key == '+') || (key == '=')) {
        rpm += STEP_RPM;
    } else if ((key == '-') || (key == '_')) {
        rpm -= STEP_RPM;
    } else if (key == ' ') {
        rpm = 0;
    }

    if ((rpm > SPEED_MAX_RPM) || (rpm < -SPEED_MAX_RPM)) {
        return target;
    }
    return (int16_t)rpm;
}

static void print_status(int16_t target, bool linked, const speed_status_t *status)
{
    const can_status_t can = can_poll_status();

    if (linked) {
        printf("target %4d rpm   speed %4d rpm   current %4d mA   supply %2u.%02u V   %s\n", target,
               status->rpm, status->current_ma, status->supply_mv / 1000U,
               (status->supply_mv % 1000U) / 10U, speed_state_text(status->state));
    } else {
        printf("NO ANSWER (error %lu). %s\n", (unsigned long)can.last_error, can_link_advice(&can));
    }
}

int main(void)
{
    clock_init();
    nucleo_pins_init();
    uart_init(115200U);
    printf("\nDrive over CAN. Keys: + faster, - slower, space = 0\n");
    if (!can_init(false)) {
        printf("CAN did not start\n");
    }

    speed_status_t status = {0, 0U, SPEED_STOPPED, 0};
    int16_t target = 0;
    bool linked = false;
    uint32_t status_ms = clock_millis();
    uint32_t send_ms = status_ms;
    uint32_t print_ms = status_ms;

    while (1) {
        const uint32_t now_ms = clock_millis();
        can_frame_t frame;

        if (can_receive(&frame) && speed_read_status(&frame, &status)) {
            linked = true;
            status_ms = now_ms;
        }
        if ((now_ms - status_ms) > STATUS_LOST_MS) {
            linked = false;
        }

        target = read_keys(target);
        if (!linked) {
            target = 0;
        }

        if ((now_ms - send_ms) >= SPEED_COMMAND_MS) {
            send_ms = now_ms;
            const can_frame_t command = speed_command_frame(target);
            (void)can_send(&command); /* fails only while the last one is still waiting */
        }

        if ((now_ms - print_ms) >= PRINT_MS) {
            print_ms = now_ms;
            print_status(target, linked, &status);
        }

        nucleo_led(linked || (((now_ms / 50U) % 2U) == 0U));
    }
}
