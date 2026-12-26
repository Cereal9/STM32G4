/**
 * @file    can_test.c
 * @brief   CAN wiring test, ESC1 side: answer every ping from the Nucleo.
 *
 * The motor outputs are held off the whole time, so 12 V is not needed. The
 * answer carries the supply voltage. LED: slow blink = pings arrive, fast
 * flicker = none.
 */
#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "can.h"
#include "can_link.h"
#include "clock.h"
#include "serial.h"

#define PRINT_MS     1000U
#define PING_LOST_MS 300U

static void print_status(uint32_t pings, uint32_t supply_mv)
{
    const can_status_t status = can_poll_status();

    if (pings > 0U) {
        serial_text("CAN OK   pings ");
        serial_number((int32_t)pings, 2U);
    } else {
        serial_text("No pings from the Nucleo");
    }
    serial_text("   error ");
    serial_number((int32_t)status.last_error, 1U);
    serial_text("   supply ");
    serial_number((int32_t)supply_mv, 5U);
    serial_text(" mV\n");
}

int main(void)
{
    board_init();
    clock_init();
    serial_init();
    serial_text("\nCAN test, ESC1 side. The motor stays off.\n");
    if (!board_adc_init()) {
        serial_text("ADC did not start, so the supply reads 0\n");
    }
    board_can_init();
    if (!can_init(false)) {
        serial_text("CAN did not start\n");
    }

    uint32_t pings = 0U;
    uint32_t print_ms = clock_millis();
    uint32_t ping_ms = print_ms - PING_LOST_MS;

    while (1) {
        const uint32_t now_ms = clock_millis();
        can_frame_t frame;
        uint32_t number = 0U;

        if (can_receive(&frame) && can_link_read_ping(&frame, &number)) {
            const uint16_t supply_mv = (uint16_t)(board_supply_volts() * 1000.0F);
            const can_frame_t answer = can_link_answer(number, supply_mv);
            (void)can_send(&answer); /* a lost answer shows up on the Nucleo */
            pings++;
            ping_ms = now_ms;
        }

        if ((now_ms - print_ms) >= PRINT_MS) {
            print_ms = now_ms;
            print_status(pings, (uint32_t)(board_supply_volts() * 1000.0F));
            pings = 0U;
        }

        if ((now_ms - ping_ms) < PING_LOST_MS) {
            board_led(((now_ms / 500U) % 2U) == 0U);
        } else {
            board_led(((now_ms / 50U) % 2U) == 0U);
        }
    }
}
