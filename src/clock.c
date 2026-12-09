/**
 * @file    clock.c
 * @brief   170 MHz clock tree and SysTick time base (RM0440 section 7).
 */
#include "clock.h"

#include "stm32g474xx.h"

/** Incremented by SysTick_Handler every millisecond. */
static volatile uint32_t s_millis;

void clock_init(void)
{
    /* Range 1 boost mode is required above 150 MHz (RM0440 6.1.5). */
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
    (void)RCC->APB1ENR1; /* Read back so the enable lands before PWR access. */
    PWR->CR5 &= ~PWR_CR5_R1MODE;

    /* 4 wait states for 170 MHz in boost mode, plus prefetch and caches. */
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | FLASH_ACR_LATENCY_4WS | FLASH_ACR_PRFTEN |
                 FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_4WS) {
    }

    /* PLL: HSI16 / 4 = 4 MHz in, * 85 = 340 MHz VCO, / 2 = 170 MHz on R. */
    RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_HSI | ((4U - 1U) << RCC_PLLCFGR_PLLM_Pos) |
                   (85U << RCC_PLLCFGR_PLLN_Pos) | (0U << RCC_PLLCFGR_PLLR_Pos) | /* R = /2 */
                   RCC_PLLCFGR_PLLREN;
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U) {
    }

    /*
     * Switching straight to more than 80 MHz can cause a current step.
     * RM0440 7.2.7: go through AHB / 2 for at least 1 us, then drop to / 1.
     */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_HPRE) | RCC_CFGR_HPRE_DIV2;
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }
    for (volatile uint32_t i = 0; i < 200U; i++) { /* > 1 us at 85 MHz */
    }
    RCC->CFGR &= ~RCC_CFGR_HPRE;

    SystemCoreClock = CLOCK_SYSCLK_HZ;
    (void)SysTick_Config(CLOCK_SYSCLK_HZ / 1000U);
}

uint32_t clock_millis(void)
{
    return s_millis;
}

void clock_delay_ms(uint32_t ms)
{
    const uint32_t start = clock_millis();
    while ((clock_millis() - start) < ms) {
    }
}

/** @brief SysTick interrupt: 1 ms tick. Name must match the vector table. */
void SysTick_Handler(void)
{
    s_millis++;
}
