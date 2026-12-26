/**
 * @file    current_adc.c
 * @brief   See current_adc.h. Register names: RM0440, OPAMP, ADC and TIM1.
 */
#include "current_adc.h"

#include <stdint.h>

#include "clock.h"
#include "stm32g4xx.h"

/* Gain 16 (PGGAIN = 0b01011): the input is IN+, and IN- is the shunt's own ground. */
#define OPAMP_SETUP                                                                                \
    (OPAMP_CSR_VMSEL_1 | OPAMP_CSR_PGGAIN_3 | OPAMP_CSR_PGGAIN_1 | OPAMP_CSR_PGGAIN_0 |            \
     OPAMP_CSR_HIGHSPEEDEN | OPAMP_CSR_OPAMPxEN)

#define SAMPLE_47_5 4UL /* ADC clocks: 0b100 */

/*
 * ADC1 takes two channels, four times each: 8 * (47.5 + 12.5) clocks at
 * 42.5 MHz = 11.3 us. Starting half of that before the top of the counter
 * centres it. With 2.0 V from a 12 V supply (67 % duty) the low sides are on
 * for 8.3 us each side of the top, so 2.7 us are left for them to switch and
 * settle first.
 */
#define HALF_READING_TICKS ((CLOCK_SYSCLK_HZ / 1000000UL) * 113UL / 20UL)

#define ADC_TIMEOUT_MS 2U

/* Written by the interrupt, emptied by current_adc_take() with it masked. */
static volatile uint32_t s_sum[3];
static volatile uint32_t s_count;

static void analog_pin(GPIO_TypeDef *port, uint32_t pin)
{
    port->PUPDR &= ~(3UL << (2U * pin));
    port->MODER |= 3UL << (2U * pin);
}

static bool wait_for(const volatile uint32_t *reg, uint32_t mask, uint32_t wanted)
{
    const uint32_t start_ms = clock_millis();

    while ((*reg & mask) != wanted) {
        if ((clock_millis() - start_ms) > ADC_TIMEOUT_MS) {
            return false;
        }
    }
    return true;
}

/* ADC1 is already running for the supply voltage. ADC2 is not. */
static bool start_adc2(void)
{
    ADC2->CR = 0U; /* leave deep power-down */
    ADC2->CR = ADC_CR_ADVREGEN;
    clock_delay_ms(2U);
    ADC2->CR |= ADC_CR_ADCAL;
    if (!wait_for(&ADC2->CR, ADC_CR_ADCAL, 0U)) {
        return false;
    }
    clock_delay_ms(1U); /* ADEN must not follow ADCAL immediately */
    ADC2->ISR = ADC_ISR_ADRDY;
    ADC2->CR |= ADC_CR_ADEN;
    return wait_for(&ADC2->ISR, ADC_ISR_ADRDY, ADC_ISR_ADRDY);
}

bool current_adc_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN; /* also clocks the amplifiers */
    (void)RCC->APB2ENR;

    analog_pin(GPIOA, 1U);
    analog_pin(GPIOA, 2U);
    analog_pin(GPIOA, 3U);
    analog_pin(GPIOA, 5U);
    analog_pin(GPIOA, 6U);
    analog_pin(GPIOA, 7U);
    analog_pin(GPIOB, 0U);
    analog_pin(GPIOB, 1U);
    analog_pin(GPIOB, 2U);
    OPAMP1->CSR = OPAMP_SETUP;
    OPAMP2->CSR = OPAMP_SETUP;
    OPAMP3->CSR = OPAMP_SETUP;

    if (((ADC1->CR & ADC_CR_ADEN) == 0U) || !start_adc2()) {
        return false;
    }

    /* OC4REF rises just before the counter's top, and is sent out as TRGO.
       Channel 4 has no pin enabled. PWM mode 2 (0b111), TRGO = OC4REF (0b0111). */
    TIM1->CCR4 = TIM1->ARR - HALF_READING_TICKS;
    TIM1->CCMR2 |= TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4M_0 | TIM_CCMR2_OC4PE;
    TIM1->CR2 = (TIM1->CR2 & ~TIM_CR2_MMS) | TIM_CR2_MMS_2 | TIM_CR2_MMS_1 | TIM_CR2_MMS_0;

    /* Add up four conversions of each injected channel (OVSR = 0b001). */
    ADC1->CFGR2 = ADC_CFGR2_JOVSE | ADC_CFGR2_OVSR_0;
    ADC2->CFGR2 = ADC_CFGR2_JOVSE | ADC_CFGR2_OVSR_0;
    ADC1->SMPR1 = (ADC1->SMPR1 & ~ADC_SMPR1_SMP3) | (SAMPLE_47_5 << ADC_SMPR1_SMP3_Pos);
    ADC1->SMPR2 = (ADC1->SMPR2 & ~ADC_SMPR2_SMP12) | (SAMPLE_47_5 << ADC_SMPR2_SMP12_Pos);
    ADC2->SMPR1 = SAMPLE_47_5 << ADC_SMPR1_SMP3_Pos;

    /* Rising edge of TIM1_TRGO (JEXTSEL = 0). JL is the channel count minus one. */
    ADC1->JSQR = (1UL << ADC_JSQR_JL_Pos) | (1UL << ADC_JSQR_JEXTEN_Pos) |
                 (3UL << ADC_JSQR_JSQ1_Pos) | (12UL << ADC_JSQR_JSQ2_Pos);
    ADC2->JSQR = (1UL << ADC_JSQR_JEXTEN_Pos) | (3UL << ADC_JSQR_JSQ1_Pos);

    /* ADC1 takes twice as long, so ADC2 is always done when ADC1 interrupts. */
    ADC1->ISR = ADC_ISR_JEOS;
    ADC1->IER |= ADC_IER_JEOSIE;
    NVIC_EnableIRQ(ADC1_2_IRQn);
    ADC2->CR |= ADC_CR_JADSTART;
    ADC1->CR |= ADC_CR_JADSTART;
    return true;
}

/** @brief One set of readings is done. Name must match the vector table. */
void ADC1_2_IRQHandler(void)
{
    if ((ADC1->ISR & ADC_ISR_JEOS) == 0U) {
        return;
    }
    ADC1->ISR = ADC_ISR_JEOS;
    s_sum[0] += ADC1->JDR1;
    s_sum[1] += ADC2->JDR1;
    s_sum[2] += ADC1->JDR2;
    s_count++;
}

bool current_adc_take(float average[3])
{
    uint32_t sum[3];

    NVIC_DisableIRQ(ADC1_2_IRQn);
    const uint32_t count = s_count;
    for (int i = 0; i < 3; i++) {
        sum[i] = s_sum[i];
        s_sum[i] = 0U;
    }
    s_count = 0U;
    NVIC_EnableIRQ(ADC1_2_IRQn);

    if (count == 0U) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        average[i] = (float)sum[i] / (float)count;
    }
    return true;
}
