/**
 * @file    can_link.c
 * @brief   See can_link.h.
 */
#include "can_link.h"

#define PING_LEN   4U
#define ANSWER_LEN 6U

static void put_number(can_frame_t *frame, uint32_t number)
{
    for (uint32_t i = 0U; i < 4U; i++) {
        frame->data[i] = (uint8_t)(number >> (8U * i));
    }
}

static uint32_t get_number(const can_frame_t *frame)
{
    uint32_t number = 0U;

    for (uint32_t i = 0U; i < 4U; i++) {
        number |= (uint32_t)frame->data[i] << (8U * i);
    }
    return number;
}

can_frame_t can_link_ping(uint32_t number)
{
    can_frame_t frame = {.id = CAN_LINK_PING_ID, .len = PING_LEN, .data = {0U}};

    put_number(&frame, number);
    return frame;
}

bool can_link_read_ping(const can_frame_t *frame, uint32_t *number)
{
    if ((frame->id != CAN_LINK_PING_ID) || (frame->len != PING_LEN)) {
        return false;
    }
    *number = get_number(frame);
    return true;
}

can_frame_t can_link_answer(uint32_t number, uint16_t supply_mv)
{
    can_frame_t frame = {.id = CAN_LINK_ANSWER_ID, .len = ANSWER_LEN, .data = {0U}};

    put_number(&frame, number);
    frame.data[4] = (uint8_t)(supply_mv & 0xFFU);
    frame.data[5] = (uint8_t)(supply_mv >> 8U);
    return frame;
}

bool can_link_read_answer(const can_frame_t *frame, uint32_t *number, uint16_t *supply_mv)
{
    if ((frame->id != CAN_LINK_ANSWER_ID) || (frame->len != ANSWER_LEN)) {
        return false;
    }
    *number = get_number(frame);
    *supply_mv = (uint16_t)(frame->data[4] | ((uint32_t)frame->data[5] << 8U));
    return true;
}

const char *can_link_advice(const can_status_t *status)
{
    if (status->last_error == CAN_ERROR_ACK) {
        return "This board sends, but the ESC1 does not hear it. Check that the ESC1 is plugged in "
               "and running a CAN program, then the H, L and GND wires.";
    }
    if (status->last_error == CAN_ERROR_BIT0) {
        return "This board cannot see its own message. Check the CAN Pal: Vcc to 3V3, GND, "
               "TX to PA12, RX to PA11, SLNT to GND.";
    }
    if ((status->last_error == CAN_ERROR_BIT1) || status->synchronizing) {
        return "The CAN line is stuck active. Check for a short, or TX and RX swapped.";
    }
    if (status->last_error == CAN_ERROR_NONE) {
        return "Messages go out, but no answer comes back. Is the ESC1 running the matching CAN "
               "program?";
    }
    return "Messages arrive damaged. Check the termination switch is ON, and H, L and GND.";
}
