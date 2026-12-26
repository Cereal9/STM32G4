/**
 * @file    run_switch.c
 * @brief   See run_switch.h. No register access, so it is tested on the PC.
 */
#include "run_switch.h"

void run_switch_init(run_switch_t *sw, uint32_t now_ms)
{
    sw->raw = true;
    sw->down = true;
    sw->armed = false;
    sw->running = false;
    sw->raw_since_ms = now_ms;
    sw->pressed_ms = now_ms;
}

void run_switch_stop(run_switch_t *sw)
{
    sw->running = false;
}

static void on_press(run_switch_t *sw, uint32_t now_ms)
{
    sw->armed = !sw->running;
    sw->running = false;
    sw->pressed_ms = now_ms;
}

static void on_release(run_switch_t *sw, uint32_t now_ms)
{
    if (sw->armed && ((now_ms - sw->pressed_ms) < RUN_SWITCH_CLICK_MAX_MS)) {
        sw->running = true;
    }
    sw->armed = false;
}

bool run_switch_update(run_switch_t *sw, bool pin_down, uint32_t now_ms)
{
    if (pin_down != sw->raw) {
        sw->raw = pin_down;
        sw->raw_since_ms = now_ms;
    }

    if ((sw->raw != sw->down) && ((now_ms - sw->raw_since_ms) >= RUN_SWITCH_DEBOUNCE_MS)) {
        sw->down = sw->raw;
        if (sw->down) {
            on_press(sw, now_ms);
        } else {
            on_release(sw, now_ms);
        }
    }

    return sw->running;
}
