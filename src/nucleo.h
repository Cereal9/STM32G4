/**
 * @file    nucleo.h
 * @brief   Pins of the NUCLEO-G474RE used by the programs in apps/.
 */
#ifndef NUCLEO_H
#define NUCLEO_H

#include <stdbool.h>

/** @brief Set up LD2 (PA5) and FDCAN1 on PA11 (RX) and PA12 (TX), AF9. */
void nucleo_pins_init(void);

/** @brief Turn LD2 on or off. */
void nucleo_led(bool on);

#endif /* NUCLEO_H */
