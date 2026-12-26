/**
 * @file    can.h
 * @brief   Polled FDCAN1 driver: classic CAN, 500 kbit/s, 11-bit IDs.
 *
 * Shared by the Nucleo and the ESC1. The pins differ, so each board sets up
 * its own pins (and transceiver) before calling can_init().
 */
#ifndef CAN_H
#define CAN_H

#include <stdbool.h>
#include <stdint.h>

#define CAN_MAX_DATA 8U

/** Last error the controller saw: PSR.LEC codes, RM0440 FDCAN chapter. */
#define CAN_ERROR_NONE  0U
#define CAN_ERROR_STUFF 1U
#define CAN_ERROR_FORM  2U
#define CAN_ERROR_ACK   3U /**< Sent fine, but no other board acknowledged. */
#define CAN_ERROR_BIT1  4U /**< Line stayed active when it should be idle. */
#define CAN_ERROR_BIT0  5U /**< Sent a bit but did not see it on the line. */
#define CAN_ERROR_CRC   6U

typedef struct {
    uint32_t id; /**< 0 to 0x7FF. */
    uint32_t len;
    uint8_t data[CAN_MAX_DATA];
} can_frame_t;

typedef struct {
    bool bus_off;       /**< Too many errors: the controller left the bus. */
    bool synchronizing; /**< Has not yet seen the line go idle. */
    uint32_t last_error;
    uint32_t tx_errors; /**< 0 to 255. */
} can_status_t;

/**
 * @brief  Start FDCAN1.
 * @param  loopback  true = the chip hears only itself and the pins stay idle.
 * @return false if the controller did not respond in time.
 * @pre    clock_init() has run, so PCLK1 is 170 MHz.
 */
bool can_init(bool loopback);

/** @brief Queue one frame. False if the last one is still waiting, or it is not valid. */
bool can_send(const can_frame_t *frame);

/** @brief Take the oldest received frame. False if there is none. */
bool can_receive(can_frame_t *frame);

/** @brief Read the error state. Also rejoins the bus after a bus-off. */
can_status_t can_poll_status(void);

#endif /* CAN_H */
