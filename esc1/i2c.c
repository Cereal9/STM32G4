/**
 * @file    i2c.c
 * @brief   See i2c.h. Register use follows RM0440, "Inter-integrated circuit".
 */
#include "i2c.h"

#include "clock.h"
#include "stm32g4xx.h"

#define SDA_PIN 7U
#define SCL_PIN 8U

#define MODE_OUTPUT 1U
#define MODE_AF     2U

#define TIMEOUT_MS 5U

/*
 * 100 kHz from PCLK1 = 170 MHz. One step is (15 + 1) / 170 MHz = 94 ns.
 * Low 54 steps = 5.1 us, high 45 steps = 4.2 us, data setup 14 steps = 1.3 us,
 * data hold 2 steps = 0.19 us. I2C needs at least 4.7, 4.0 and 0.25 us.
 */
#define TIMING                                                                                     \
    ((15UL << I2C_TIMINGR_PRESC_Pos) | (13UL << I2C_TIMINGR_SCLDEL_Pos) |                          \
     (2UL << I2C_TIMINGR_SDADEL_Pos) | (44UL << I2C_TIMINGR_SCLH_Pos) |                            \
     (53UL << I2C_TIMINGR_SCLL_Pos))

static void pins_mode(uint32_t mode)
{
    const uint32_t mask = (3UL << (2U * SDA_PIN)) | (3UL << (2U * SCL_PIN));
    GPIOB->MODER = (GPIOB->MODER & ~mask) | (mode << (2U * SDA_PIN)) | (mode << (2U * SCL_PIN));
}

bool i2c_sda_high(void)
{
    return (GPIOB->IDR & (1UL << SDA_PIN)) != 0U;
}

bool i2c_scl_high(void)
{
    return (GPIOB->IDR & (1UL << SCL_PIN)) != 0U;
}

/* At least 5 us, whatever the optimiser does. */
static void half_bit(void)
{
    for (volatile uint32_t i = 0; i < 300U; i++) {
    }
}

/* A sensor interrupted mid-byte can hold SDA low. Nine clocks and a stop free it. */
static void free_bus(void)
{
    GPIOB->BSRR = (1UL << SDA_PIN) | (1UL << SCL_PIN);
    pins_mode(MODE_OUTPUT);
    for (uint32_t i = 0; i < 9U; i++) {
        GPIOB->BSRR = 1UL << (SCL_PIN + 16U);
        half_bit();
        GPIOB->BSRR = 1UL << SCL_PIN;
        half_bit();
    }
    GPIOB->BSRR = 1UL << (SCL_PIN + 16U);
    half_bit();
    GPIOB->BSRR = 1UL << (SDA_PIN + 16U);
    half_bit();
    GPIOB->BSRR = 1UL << SCL_PIN;
    half_bit();
    GPIOB->BSRR = 1UL << SDA_PIN;
    half_bit();
}

void i2c_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
    (void)RCC->APB1ENR1;

    I2C1->CR1 = 0U;
    (void)I2C1->CR1;

    /* Open drain: the pins only ever pull low. */
    GPIOB->OTYPER |= (1UL << SDA_PIN) | (1UL << SCL_PIN);
    free_bus();

    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~GPIO_AFRL_AFSEL7) | (4UL << GPIO_AFRL_AFSEL7_Pos);
    GPIOB->AFR[1] = (GPIOB->AFR[1] & ~GPIO_AFRH_AFSEL8) | (4UL << GPIO_AFRH_AFSEL8_Pos);
    pins_mode(MODE_AF);

    I2C1->TIMINGR = TIMING;
    I2C1->CR1 = I2C_CR1_PE;
}

static int wait_for(uint32_t flag)
{
    const uint32_t start_ms = clock_millis();

    while ((I2C1->ISR & flag) == 0U) {
        if ((I2C1->ISR & I2C_ISR_NACKF) != 0U) {
            return I2C_ERROR_NACK;
        }
        if ((clock_millis() - start_ms) > TIMEOUT_MS) {
            return I2C_ERROR_TIMEOUT;
        }
    }
    return 0;
}

static int transfer(uint8_t address, uint8_t reg, uint8_t *data, size_t len)
{
    const uint32_t target = (uint32_t)address << 1U;

    I2C1->CR2 = target | (1UL << I2C_CR2_NBYTES_Pos) | I2C_CR2_START;
    int error = wait_for(I2C_ISR_TXIS);
    if (error != 0) {
        return error;
    }
    I2C1->TXDR = reg;
    error = wait_for(I2C_ISR_TC);
    if (error != 0) {
        return error;
    }

    I2C1->CR2 = target | ((uint32_t)len << I2C_CR2_NBYTES_Pos) | I2C_CR2_RD_WRN | I2C_CR2_AUTOEND |
                I2C_CR2_START;
    for (size_t i = 0; i < len; i++) {
        error = wait_for(I2C_ISR_RXNE);
        if (error != 0) {
            return error;
        }
        data[i] = (uint8_t)I2C1->RXDR;
    }
    error = wait_for(I2C_ISR_STOPF);
    I2C1->ICR = I2C_ICR_STOPCF;
    return error;
}

int i2c_read(uint8_t address, uint8_t reg, uint8_t *data, size_t len)
{
    if ((len == 0U) || (len > 255U)) {
        return I2C_ERROR_TIMEOUT;
    }

    const int error = transfer(address, reg, data, len);
    if (error != 0) {
        i2c_init(); /* clears the flags and leaves the bus idle */
    }
    return error;
}
