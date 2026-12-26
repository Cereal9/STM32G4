/**
 * @file    run_switch.h
 * @brief   Turns the push button into a start/stop switch.
 *
 * A short click starts. Any press stops at once. The pin also reads "pressed"
 * while USB is unplugged, so starting needs a press AND a release within one
 * second: pulling the USB cable can stop the motor but never start it.
 */
#ifndef RUN_SWITCH_H
#define RUN_SWITCH_H

#include <stdbool.h>
#include <stdint.h>

#define RUN_SWITCH_DEBOUNCE_MS  20U
#define RUN_SWITCH_CLICK_MAX_MS 1000U

typedef struct {
    bool raw;
    bool down;
    bool armed;
    bool running;
    uint32_t raw_since_ms;
    uint32_t pressed_ms;
} run_switch_t;

/** @brief Start stopped, ignoring the button until it has been released once. */
void run_switch_init(run_switch_t *sw, uint32_t now_ms);

/** @brief Stop now. Starting again takes a new click. */
void run_switch_stop(run_switch_t *sw);

/** @brief Feed in the button pin, about once per ms. @return true to run. */
bool run_switch_update(run_switch_t *sw, bool pin_down, uint32_t now_ms);

#endif /* RUN_SWITCH_H */
