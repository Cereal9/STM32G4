/**
 * @file    nucleo.c
 * @brief   See nucleo.h.
 */
#include "nucleo.h"

#include "stm32g4xx.h"

#define CAN_AF 9UL

void nucleo_pins_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    (void)RCC->AHB2ENR;

    /* LD2 on PA5 (UM2505). */
    GPIOA->MODER = (GPIOA->MODER & ~GPIO_MODER_MODE5) | (1UL << GPIO_MODER_MODE5_Pos);

    /* Pull-up on RX, so a loose wire reads as an idle line. */
    GPIOA->PUPDR = (GPIOA->PUPDR & ~GPIO_PUPDR_PUPD11) | GPIO_PUPDR_PUPD11_0;
    GPIOA->AFR[1] = (GPIOA->AFR[1] & ~(GPIO_AFRH_AFSEL11 | GPIO_AFRH_AFSEL12)) |
                    (CAN_AF << GPIO_AFRH_AFSEL11_Pos) | (CAN_AF << GPIO_AFRH_AFSEL12_Pos);
    GPIOA->MODER = (GPIOA->MODER & ~(GPIO_MODER_MODE11 | GPIO_MODER_MODE12)) |
                   (2UL << GPIO_MODER_MODE11_Pos) | (2UL << GPIO_MODER_MODE12_Pos);
}

void nucleo_led(bool on)
{
    if (on) {
        GPIOA->BSRR = GPIO_BSRR_BS5;
    } else {
        GPIOA->BSRR = GPIO_BSRR_BR5;
    }
}
