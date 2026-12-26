/**
 * @file    speed_link.h
 * @brief   CAN messages that let the Nucleo set the ESC1's motor speed.
 *
 *   0x110  Nucleo to ESC1, every 20 ms: target rpm (int16)
 *   0x111  ESC1 to Nucleo, every 50 ms: rpm (int16), supply mV (uint16), state (uint8),
 *                                         torque current in mA (int16)
 *
 * Numbers are sent low byte first. No register access, so this is tested on the PC.
 */
#ifndef SPEED_LINK_H
#define SPEED_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "can.h"

#define SPEED_COMMAND_ID 0x110U
#define SPEED_STATUS_ID  0x111U

#define SPEED_MAX_RPM    200 /**< Either way. Larger commands are ignored. */
#define SPEED_COMMAND_MS 20U
#define SPEED_STATUS_MS  50U
#define SPEED_TIMEOUT_MS 100U /**< The motor stops after this long without a command. */

typedef enum {
    SPEED_STOPPED,
    SPEED_NO_COMMANDS,
    SPEED_CALIBRATING,
    SPEED_RUNNING,
    SPEED_FAULT_SUPPLY,
    SPEED_FAULT_ENCODER,
    SPEED_FAULT_CALIBRATION,
    SPEED_FAULT_STALL,
    SPEED_FAULT_OVERSPEED,
    SPEED_FAULT_CURRENT_SENSOR,
    SPEED_FAULT_OVERCURRENT,
    SPEED_STATE_COUNT
} speed_state_t;

typedef struct {
    int16_t rpm;
    uint16_t supply_mv;
    speed_state_t state;
    int16_t current_ma;
} speed_status_t;

/** Remembers the last command and when it came. Start it as all zeros. */
typedef struct {
    bool alive;
    int16_t rpm;
    uint32_t heard_ms;
} speed_watch_t;

can_frame_t speed_command_frame(int16_t rpm);

/** @brief Read a command. False if @p frame is something else or out of range. */
bool speed_read_command(const can_frame_t *frame, int16_t *rpm);

can_frame_t speed_status_frame(const speed_status_t *status);

/** @brief Read a status. False if @p frame is something else or not valid. */
bool speed_read_status(const can_frame_t *frame, speed_status_t *status);

/** @brief Plain words for the terminal. */
const char *speed_state_text(speed_state_t state);

/** @brief Store a command that just arrived. */
void speed_watch_heard(speed_watch_t *watch, int16_t rpm, uint32_t now_ms);

/** @brief True while commands keep coming. When they stop, the target becomes 0. */
bool speed_watch_update(speed_watch_t *watch, uint32_t now_ms);

#endif /* SPEED_LINK_H */
