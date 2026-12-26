/**
 * @file    uart.c
 * @brief   Polled LPUART1 driver on PA2 (TX) / PA3 (RX), alternate function 12.
 */
#include "uart.h"

#include "clock.h"
#include "stm32g474xx.h"

#define UART_TX_PIN 2U
#define UART_RX_PIN 3U
#define UART_AF     12U /* LPUART1 on PA2/PA3, datasheet table 13 */

void uart_init(uint32_t baud)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->APB1ENR2 |= RCC_APB1ENR2_LPUART1EN;
    (void)RCC->APB1ENR2;

    /* PA2, PA3: alternate function mode (0b10), AF12. */
    GPIOA->MODER &= ~(GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
    GPIOA->MODER |= (2U << GPIO_MODER_MODE2_Pos) | (2U << GPIO_MODER_MODE3_Pos);
    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2 | GPIO_AFRL_AFSEL3);
    GPIOA->AFR[0] |= (UART_AF << GPIO_AFRL_AFSEL2_Pos) | (UART_AF << GPIO_AFRL_AFSEL3_Pos);

    /*
     * LPUART baud: BRR = 256 * f_ck / baud (RM0440 38.4.7), rounded.
     * Valid range is 0x300 to 0xFFFFF: 115200 at 170 MHz gives 377778.
     */
    LPUART1->CR1 = 0U;
    LPUART1->BRR = (uint32_t)((256ULL * CLOCK_SYSCLK_HZ + baud / 2U) / baud);
    LPUART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void uart_putc(char c)
{
    while ((LPUART1->ISR & USART_ISR_TXE_TXFNF) == 0U) {
    }
    LPUART1->TDR = (uint8_t)c;
}

void uart_write(const char *buf, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        if (buf[i] == '\n') {
            uart_putc('\r');
        }
        uart_putc(buf[i]);
    }
}

bool uart_getc(char *c)
{
    LPUART1->ICR = USART_ICR_ORECF; /* a byte lost while printing must not block the next */
    if ((LPUART1->ISR & USART_ISR_RXNE_RXFNE) == 0U) {
        return false;
    }
    *c = (char)LPUART1->RDR;
    return true;
}
