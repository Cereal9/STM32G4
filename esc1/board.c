/**
 * @file    board.c
 * @brief   Register code for the B-G431B-ESC1. Pin sources are in board.h.
 *
 * Register names and fields: RM0440, GPIO and "Advanced-control timers".
 */
#include "board.h"

#include "clock.h"
#include "stm32g4xx.h"

#define LED_PIN    6U
#define BUTTON_PIN 10U

#define PWM_HZ 20000U
/* Centre-aligned: the counter goes up and then down once per period. */
#define PWM_TOP (CLOCK_SYSCLK_HZ / (2U * PWM_HZ))

/* Both transistors stay off for 1 us at every switch. RM0440, TIMx_BDTR.DTG:
   for 0b10xxxxxx the time is (64 + x) * 2 timer clocks. (64 + 21) * 2 = 170. */
#define DEAD_TIME_DTG (0x80U | 21U)

#define MODE_OUTPUT 1U
#define MODE_AF     2U
#define MODE_ANALOG 3U

static void pin_mode(GPIO_TypeDef *port, uint32_t pin, uint32_t mode)
{
    port->MODER = (port->MODER & ~(3UL << (2U * pin))) | (mode << (2U * pin));
}

static void pin_af(GPIO_TypeDef *port, uint32_t pin, uint32_t af)
{
    const uint32_t shift = 4U * (pin % 8U);
    volatile uint32_t *reg = &port->AFR[pin / 8U];

    *reg = (*reg & ~(15UL << shift)) | (af << shift);
    pin_mode(port, pin, MODE_AF);
}

static void gate_pin_low(GPIO_TypeDef *port, uint32_t pin)
{
    port->BSRR = 1UL << (pin + 16U);
    pin_mode(port, pin, MODE_OUTPUT);
}

void board_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOCEN;
    (void)RCC->AHB2ENR; /* let the clock start before the first access */

    gate_pin_low(GPIOA, 8U);
    gate_pin_low(GPIOA, 9U);
    gate_pin_low(GPIOA, 10U);
    gate_pin_low(GPIOA, 12U);
    gate_pin_low(GPIOB, 15U);
    gate_pin_low(GPIOC, 13U);

    board_led(false);
    pin_mode(GPIOC, LED_PIN, MODE_OUTPUT);
    pin_mode(GPIOC, BUTTON_PIN, 0U);
}

void board_led(bool on)
{
    if (on) {
        GPIOC->BSRR = 1UL << LED_PIN;
    } else {
        GPIOC->BSRR = 1UL << (LED_PIN + 16U);
    }
}

bool board_button_down(void)
{
    return (GPIOC->IDR & (1UL << BUTTON_PIN)) == 0U;
}

void board_pwm_init(void)
{
    static const float centre[3] = {0.5F, 0.5F, 0.5F};

    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    /* Turn the outputs off if a debugger halts the CPU. */
    DBGMCU->APB2FZ |= DBGMCU_APB2FZ_DBG_TIM1_STOP;

    TIM1->CR1 = TIM_CR1_CMS_0 | TIM_CR1_ARPE; /* centre-aligned */
    TIM1->PSC = 0U;
    TIM1->ARR = PWM_TOP;

    /* PWM mode 1 (OCxM = 0b110) with preloaded compare values. */
    TIM1->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE | TIM_CCMR1_OC2M_2 |
                  TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2PE;
    TIM1->CCMR2 = TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3PE;

    /* All six outputs active high. CR2 = 0 makes their idle level low (off). */
    TIM1->CR2 = 0U;
    TIM1->CCER = TIM_CCER_CC1E | TIM_CCER_CC1NE | TIM_CCER_CC2E | TIM_CCER_CC2NE | TIM_CCER_CC3E |
                 TIM_CCER_CC3NE;

    /* OSSI keeps the pins driven low, not floating, while the PWM is off. */
    TIM1->BDTR = TIM_BDTR_OSSI | TIM_BDTR_OSSR | DEAD_TIME_DTG;

    board_pwm_set(centre);
    TIM1->EGR = TIM_EGR_UG;
    TIM1->CR1 |= TIM_CR1_CEN;

    pin_af(GPIOA, 8U, 6U);
    pin_af(GPIOA, 9U, 6U);
    pin_af(GPIOA, 10U, 6U);
    pin_af(GPIOA, 12U, 6U);
    pin_af(GPIOB, 15U, 4U);
    pin_af(GPIOC, 13U, 4U);
}

static uint32_t duty_to_ticks(float duty)
{
    if (!(duty > 0.0F)) { /* also catches NaN */
        return 0U;
    }
    if (duty > 1.0F) {
        return PWM_TOP;
    }
    return (uint32_t)(duty * (float)PWM_TOP);
}

void board_pwm_set(const float duty[3])
{
    TIM1->CCR1 = duty_to_ticks(duty[0]);
    TIM1->CCR2 = duty_to_ticks(duty[1]);
    TIM1->CCR3 = duty_to_ticks(duty[2]);
}

void board_pwm_enable(bool on)
{
    if (on) {
        TIM1->BDTR |= TIM_BDTR_MOE;
    } else {
        TIM1->BDTR &= ~TIM_BDTR_MOE;
    }
}

static bool adc_wait(const volatile uint32_t *reg, uint32_t mask, uint32_t wanted)
{
    const uint32_t start_ms = clock_millis();

    while ((*reg & mask) != wanted) {
        if ((clock_millis() - start_ms) > 2U) {
            return false;
        }
    }
    return true;
}

bool board_adc_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_ADC12EN;
    (void)RCC->AHB2ENR;

    pin_mode(GPIOA, 0U, MODE_ANALOG);
    pin_mode(GPIOB, 12U, MODE_ANALOG);

    /* ADC clock = HCLK / 4 = 42.5 MHz. */
    ADC12_COMMON->CCR = ADC_CCR_CKMODE_1 | ADC_CCR_CKMODE_0;

    /* Power up, let the regulator settle (20 us, datasheet), then calibrate. */
    ADC1->CR = 0U;
    ADC1->CR = ADC_CR_ADVREGEN;
    clock_delay_ms(2U);
    ADC1->CR |= ADC_CR_ADCAL;
    if (!adc_wait(&ADC1->CR, ADC_CR_ADCAL, 0U)) {
        return false;
    }
    clock_delay_ms(1U); /* ADEN must not follow ADCAL immediately */

    /* Longest sampling time, 640.5 clocks = 15 us, for both channels. */
    ADC1->SMPR1 = 7UL << ADC_SMPR1_SMP1_Pos;
    ADC1->SMPR2 = 7UL << ADC_SMPR2_SMP11_Pos;
    ADC1->ISR = ADC_ISR_ADRDY;
    ADC1->CR |= ADC_CR_ADEN;
    return adc_wait(&ADC1->ISR, ADC_ISR_ADRDY, ADC_ISR_ADRDY);
}

/* One 12-bit conversion as a fraction of the 3.3 V reference. */
static float adc_read(uint32_t channel)
{
    if ((ADC1->CR & ADC_CR_ADEN) == 0U) {
        return 0.0F;
    }
    ADC1->SQR1 = channel << ADC_SQR1_SQ1_Pos;
    ADC1->CR |= ADC_CR_ADSTART;
    if (!adc_wait(&ADC1->ISR, ADC_ISR_EOC, ADC_ISR_EOC)) {
        return 0.0F;
    }
    return (float)ADC1->DR / 4095.0F;
}

float board_knob(void)
{
    return adc_read(11U);
}

float board_supply_volts(void)
{
    return adc_read(1U) * 3.3F * (169.0F + 18.0F) / 18.0F;
}

void board_can_init(void)
{
    GPIOC->BSRR = (1UL << 14U) | (1UL << (11U + 16U));
    pin_mode(GPIOC, 14U, MODE_OUTPUT);
    pin_mode(GPIOC, 11U, MODE_OUTPUT);

    pin_af(GPIOA, 11U, 9U);
    pin_af(GPIOB, 9U, 9U);
}
