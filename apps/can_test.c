/**
 * @file    can_test.c
 * @brief   CAN wiring test, Nucleo side: ping the ESC1 ten times a second.
 *
 * CAN Pal: TX to PA12, RX to PA11 (FDCAN1, AF9, STM32G474RE datasheet).
 * LD2: slow blink = the ESC1 answers, fast flicker = it does not.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "can.h"
#include "can_link.h"
#include "clock.h"
#include "nucleo.h"
#include "uart.h"

#define PING_MS     100U
#define PRINT_MS    1000U
#define SELFTEST_MS 10U

/* Send one message to ourselves inside the chip. Needs no wiring. */
static bool self_test(void)
{
    const uint32_t wanted = 0xA55A1234UL;
    const can_frame_t ping = can_link_ping(wanted);

    if (!can_init(true) || !can_send(&ping)) {
        return false;
    }

    const uint32_t start_ms = clock_millis();
    while ((clock_millis() - start_ms) < SELFTEST_MS) {
        can_frame_t frame;
        uint32_t number = 0U;
        if (can_receive(&frame)) {
            return can_link_read_ping(&frame, &number) && (number == wanted);
        }
    }
    return false;
}

int main(void)
{
    clock_init();
    nucleo_pins_init();
    uart_init(115200U);
    printf("\nCAN test, Nucleo side\n");

    if (self_test()) {
        printf("Chip self-test passed\n");
    } else {
        printf("Chip self-test FAILED\n");
    }
    if (!can_init(false)) {
        printf("CAN did not start\n");
    }

    uint32_t number = 0U;
    uint32_t sent = 0U;
    uint32_t answered = 0U;
    uint16_t supply_mv = 0U;
    uint32_t ping_ms = clock_millis();
    uint32_t print_ms = ping_ms;
    uint32_t answer_ms = ping_ms - PRINT_MS;

    while (1) {
        const uint32_t now_ms = clock_millis();
        can_frame_t frame;
        uint32_t got = 0U;

        if (can_receive(&frame) && can_link_read_answer(&frame, &got, &supply_mv)) {
            if (got == number) {
                answered++;
                answer_ms = now_ms;
            }
        }

        if ((now_ms - print_ms) >= PRINT_MS) {
            print_ms = now_ms;
            const can_status_t status = can_poll_status();
            if (answered > 0U) {
                printf("CAN OK   sent %2lu  answered %2lu   ESC1 supply %2u.%02u V\n",
                       (unsigned long)sent, (unsigned long)answered, supply_mv / 1000U,
                       (supply_mv % 1000U) / 10U);
            } else {
                printf("NO ANSWER (error %lu, count %lu). %s\n", (unsigned long)status.last_error,
                       (unsigned long)status.tx_errors, can_link_advice(&status));
            }
            sent = 0U;
            answered = 0U;
        }

        if ((now_ms - ping_ms) >= PING_MS) {
            ping_ms = now_ms;
            const can_frame_t ping = can_link_ping(number + 1U);
            if (can_send(&ping)) {
                number++;
                sent++;
            }
        }

        if ((now_ms - answer_ms) < (3U * PING_MS)) {
            nucleo_led(((now_ms / 500U) % 2U) == 0U);
        } else {
            nucleo_led(((now_ms / 50U) % 2U) == 0U);
        }
    }
}
