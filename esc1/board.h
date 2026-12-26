/**
 * @file    board.h
 * @brief   Pins and power stage of the B-G431B-ESC1 (MB1419).
 *
 * Pins: MB1419 C01 schematic, sheets 3 to 5. Alternate functions: STM32G431xB
 * datasheet, table 13. The gate drivers (L6387E) are active high on both
 * inputs, and refuse to turn on both transistors of a phase at once (its
 * datasheet, table 7).
 *
 *   Phase   High side       Low side
 *   U OUT1  PA8  AF6 CH1    PC13 AF4 CH1N
 *   V OUT2  PA9  AF6 CH2    PA12 AF6 CH2N
 *   W OUT3  PA10 AF6 CH3    PB15 AF4 CH3N
 *
 *   LED     PC6, active high
 *   Button  PC10, low when pressed. Its pull-up is fed from USB, so the pin
 *           also reads low whenever USB is unplugged.
 */
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>

/** @brief Set up the LED and button, and hold all six gate inputs low. */
void board_init(void);

/** @brief Turn the status LED on or off. */
void board_led(bool on);

/** @brief True while the button pin reads low. */
bool board_button_down(void);

/**
 * @brief Set up TIM1 for 20 kHz three-phase PWM, with the outputs still off.
 * @pre   clock_init() and board_init() have run.
 */
void board_pwm_init(void);

/** @brief Set the high-side on-time of U, V and W, each 0.0 to 1.0. */
void board_pwm_set(const float duty[3]);

/** @brief Connect the PWM to the gates, or turn all six transistors off. */
void board_pwm_enable(bool on);

/**
 * @brief  Start ADC1 for the knob and the supply voltage.
 * @return false if the ADC did not become ready. Readings are then 0.
 */
bool board_adc_init(void);

/** @brief Blue knob (PB12, ADC1_IN11), 0.0 to 1.0. Reads 0 without USB. */
float board_knob(void);

/** @brief Voltage on V+ (PA0, ADC1_IN1), through the 169k / 18k divider. */
float board_supply_volts(void);

/**
 * @brief Set up the CAN pins, wake the transceiver and switch on its 120 ohm.
 *
 * RX PA11 and TX PB9, both AF9 (datasheet, table 13). MB1419 schematic: PC11
 * low wakes the TCAN330, PC14 high connects the termination.
 */
void board_can_init(void);

#endif /* BOARD_H */
