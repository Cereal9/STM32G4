/**
 * @file    speed_link.c
 * @brief   See speed_link.h.
 */
#include "speed_link.h"

#define COMMAND_LEN 2U
#define STATUS_LEN  7U

static void put_u16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)(value & 0xFFU);
    data[1] = (uint8_t)(value >> 8U);
}

static uint16_t get_u16(const uint8_t *data)
{
    return (uint16_t)(data[0] | ((uint32_t)data[1] << 8U));
}

can_frame_t speed_command_frame(int16_t rpm)
{
    can_frame_t frame = {.id = SPEED_COMMAND_ID, .len = COMMAND_LEN, .data = {0U}};

    put_u16(frame.data, (uint16_t)rpm);
    return frame;
}

bool speed_read_command(const can_frame_t *frame, int16_t *rpm)
{
    if ((frame->id != SPEED_COMMAND_ID) || (frame->len != COMMAND_LEN)) {
        return false;
    }
    const int16_t value = (int16_t)get_u16(frame->data);
    if ((value > SPEED_MAX_RPM) || (value < -SPEED_MAX_RPM)) {
        return false;
    }
    *rpm = value;
    return true;
}

can_frame_t speed_status_frame(const speed_status_t *status)
{
    can_frame_t frame = {.id = SPEED_STATUS_ID, .len = STATUS_LEN, .data = {0U}};

    put_u16(&frame.data[0], (uint16_t)status->rpm);
    put_u16(&frame.data[2], status->supply_mv);
    frame.data[4] = (uint8_t)status->state;
    put_u16(&frame.data[5], (uint16_t)status->current_ma);
    return frame;
}

bool speed_read_status(const can_frame_t *frame, speed_status_t *status)
{
    if ((frame->id != SPEED_STATUS_ID) || (frame->len != STATUS_LEN) ||
        (frame->data[4] >= (uint8_t)SPEED_STATE_COUNT)) {
        return false;
    }
    status->rpm = (int16_t)get_u16(&frame->data[0]);
    status->supply_mv = get_u16(&frame->data[2]);
    status->state = (speed_state_t)frame->data[4];
    status->current_ma = (int16_t)get_u16(&frame->data[5]);
    return true;
}

const char *speed_state_text(speed_state_t state)
{
    switch (state) {
    case SPEED_STOPPED:
        return "stopped, click the ESC1 button to start";
    case SPEED_NO_COMMANDS:
        return "stopped, no speed messages from the Nucleo";
    case SPEED_CALIBRATING:
        return "calibrating, let it move freely";
    case SPEED_RUNNING:
        return "running";
    case SPEED_FAULT_SUPPLY:
        return "FAULT: supply is not 12 V";
    case SPEED_FAULT_ENCODER:
        return "FAULT: encoder stopped answering";
    case SPEED_FAULT_CALIBRATION:
        return "FAULT: shaft did not follow in calibration";
    case SPEED_FAULT_STALL:
        return "FAULT: shaft blocked, or encoder slipped";
    case SPEED_FAULT_OVERSPEED:
        return "FAULT: too fast";
    case SPEED_FAULT_CURRENT_SENSOR:
        return "FAULT: current sensors, or a motor wire";
    case SPEED_FAULT_OVERCURRENT:
        return "FAULT: too much current";
    case SPEED_STATE_COUNT:
        break;
    }
    return "unknown state";
}

void speed_watch_heard(speed_watch_t *watch, int16_t rpm, uint32_t now_ms)
{
    watch->alive = true;
    watch->rpm = rpm;
    watch->heard_ms = now_ms;
}

bool speed_watch_update(speed_watch_t *watch, uint32_t now_ms)
{
    if (watch->alive && ((now_ms - watch->heard_ms) > SPEED_TIMEOUT_MS)) {
        watch->alive = false;
        watch->rpm = 0;
    }
    return watch->alive;
}
