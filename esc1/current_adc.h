/**
 * @file    current_adc.h
 * @brief   Samples the three shunt amplifiers once per PWM cycle.
 *
 *   Phase   Input +  Input -  Output  Read by
 *   U OP1   PA1      PA3      PA2     ADC1_IN3
 *   V OP2   PA7      PA5      PA6     ADC2_IN3
 *   W OP3   PB0      PB2      PB1     ADC1_IN12
 *
 * Pins: MB1419 C01 schematic, sheet 4. TIM1 starts the readings around the
 * moment when all three low sides are on, the only time the shunts carry the
 * phase currents.
 */
#ifndef CURRENT_ADC_H
#define CURRENT_ADC_H

#include <stdbool.h>

/**
 * @brief  Start the amplifiers and the triggered readings.
 * @return false if an ADC did not become ready.
 * @pre    board_pwm_init() and board_adc_init() have run.
 */
bool current_adc_init(void);

/**
 * @brief  Average of every reading since the last call, for U, V and W.
 * @return false, leaving @p average alone, if there were none.
 */
bool current_adc_take(float average[3]);

#endif /* CURRENT_ADC_H */
