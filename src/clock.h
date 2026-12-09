/**
 * @file    clock.h
 * @brief   System clock setup and millisecond time base.
 */
#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/** Core clock after clock_init(), in Hz. */
#define CLOCK_SYSCLK_HZ 170000000U

/**
 * @brief Run the core at 170 MHz from the internal 16 MHz oscillator.
 *
 * HSI16 / M(4) * N(85) / R(2) = 170 MHz, with the regulator in Range 1
 * boost mode and 4 flash wait states. APB1 and APB2 also run at 170 MHz.
 * Also starts SysTick at 1 kHz for clock_millis().
 */
void clock_init(void);

/** @brief Milliseconds since clock_init(). Wraps after about 49 days. */
uint32_t clock_millis(void);

/** @brief Busy-wait for at least @p ms milliseconds. */
void clock_delay_ms(uint32_t ms);

#endif /* CLOCK_H */
