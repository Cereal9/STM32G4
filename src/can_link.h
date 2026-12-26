/**
 * @file    can_link.h
 * @brief   Messages of the CAN wiring test, and what each failure means.
 *
 * The Nucleo sends a numbered ping, the ESC1 answers with the same number and
 * its supply voltage. No register access, so this is tested on the PC.
 */
#ifndef CAN_LINK_H
#define CAN_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "can.h"

#define CAN_LINK_PING_ID   0x100U
#define CAN_LINK_ANSWER_ID 0x101U

/** @brief Build the Nucleo's ping number @p number. */
can_frame_t can_link_ping(uint32_t number);

/** @brief Read a ping. False if @p frame is something else. */
bool can_link_read_ping(const can_frame_t *frame, uint32_t *number);

/** @brief Build the ESC1's answer to ping @p number. */
can_frame_t can_link_answer(uint32_t number, uint16_t supply_mv);

/** @brief Read an answer. False if @p frame is something else. */
bool can_link_read_answer(const can_frame_t *frame, uint32_t *number, uint16_t *supply_mv);

/** @brief What to check on the sending board when no answer comes. */
const char *can_link_advice(const can_status_t *status);

#endif /* CAN_LINK_H */
