/**
 * @file    serial.c
 * @brief   See serial.h.
 */
#include "serial.h"

#include <stdbool.h>

#include "clock.h"
#include "stm32g4xx.h"

#define TX_PIN      3U
#define BAUD        115200U
#define BUFFER_SIZE 512U

/* Main code writes head, the interrupt writes tail. */
static volatile char buffer[BUFFER_SIZE];
static volatile uint32_t head;
static volatile uint32_t tail;

void serial_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
    (void)RCC->APB1ENR1;

    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~GPIO_AFRL_AFSEL3) | (7UL << GPIO_AFRL_AFSEL3_Pos);
    GPIOB->MODER = (GPIOB->MODER & ~GPIO_MODER_MODE3) | (2UL << (2U * TX_PIN));

    USART2->CR1 = 0U;
    USART2->BRR = (CLOCK_SYSCLK_HZ + (BAUD / 2U)) / BAUD;
    USART2->CR1 = USART_CR1_TE | USART_CR1_UE;
    NVIC_EnableIRQ(USART2_IRQn);
}

/* If the buffer is full the character is dropped: printing never waits. */
static void send(char c)
{
    const uint32_t next = (head + 1U) % BUFFER_SIZE;

    if (next == tail) {
        return;
    }
    buffer[head] = c;
    head = next;
    USART2->CR1 |= USART_CR1_TXEIE_TXFNFIE;
}

/** @brief Send the next character. Name must match the vector table. */
void USART2_IRQHandler(void)
{
    if (tail == head) {
        USART2->CR1 &= ~USART_CR1_TXEIE_TXFNFIE;
        return;
    }
    USART2->TDR = (uint8_t)buffer[tail];
    tail = (tail + 1U) % BUFFER_SIZE;
}

void serial_text(const char *text)
{
    for (; *text != '\0'; text++) {
        if (*text == '\n') {
            send('\r');
        }
        send(*text);
    }
}

void serial_number(int32_t value, uint32_t width)
{
    char digits[11];
    uint32_t count = 0U;
    const bool negative = value < 0;
    uint32_t rest = (uint32_t)value;

    if (negative) {
        rest = 0U - rest;
    }
    do {
        digits[count] = (char)('0' + (char)(rest % 10U));
        count++;
        rest /= 10U;
    } while (rest != 0U);
    if (negative) {
        digits[count] = '-';
        count++;
    }

    for (uint32_t i = count; i < width; i++) {
        send(' ');
    }
    while (count > 0U) {
        count--;
        send(digits[count]);
    }
}
