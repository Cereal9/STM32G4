/**
 * @file    main.c
 * @brief   Phase 0 bring-up: blink LD2 and print over the ST-LINK COM port.
 *
 * Pass test (build plan, phase 0): LD2 blinks at 1 Hz and a terminal on
 * /dev/ttyACM0 at 115200 8N1 shows one line per second.
 */
#include <stdio.h>

#include "clock.h"
#include "stm32g474xx.h"
#include "uart.h"

#define LED_PIN 5U /* LD2, green user LED on PA5 (UM2505) */

/** @brief PA5 as a push-pull output for LD2. */
static void led_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    (void)RCC->AHB2ENR;
    GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODE5) | (1U << GPIO_MODER_MODE5_Pos);
}

static void led_toggle(void)
{
    GPIOA->ODR ^= (1U << LED_PIN);
}

int main(void)
{
    clock_init();
    led_init();
    uart_init(115200U);

    printf("\nSTM32G474 up, SYSCLK %lu Hz\n", (unsigned long)SystemCoreClock);

    uint32_t next = clock_millis();
    uint32_t count = 0;
    for (;;) {
        if ((int32_t)(clock_millis() - next) >= 0) {
            next += 500U;
            led_toggle();
            if ((count++ % 2U) == 0U) {
                printf("tick %lu\n", (unsigned long)(count / 2U));
            }
        }
    }
}
