/**
 * @file    blink.c
 * @brief   First program for the ESC1: blink the status LED once a second.
 *
 * Needs only USB. The motor outputs are held off the whole time.
 */
#include "board.h"
#include "clock.h"

int main(void)
{
    board_init();
    clock_init();

    while (1) {
        board_led(true);
        clock_delay_ms(500U);
        board_led(false);
        clock_delay_ms(500U);
    }
}
