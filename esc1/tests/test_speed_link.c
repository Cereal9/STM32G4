/** PC tests for the speed messages and for stopping when they stop. */
#include <string.h>

#include "../run_switch.h"
#include "speed_link.h"
#include "test.h"

static void test_command(void)
{
    const int16_t good[] = {0, 1, -1, 100, 200, -200};
    int16_t rpm = 0;

    for (size_t i = 0U; i < sizeof(good) / sizeof(good[0]); i++) {
        const can_frame_t frame = speed_command_frame(good[i]);
        CHECK(frame.id == 0x110U && frame.len == 2U);
        CHECK(speed_read_command(&frame, &rpm) && rpm == good[i]);
    }

    const int16_t bad[] = {201, -201, INT16_MAX, INT16_MIN};
    rpm = 7;
    for (size_t i = 0U; i < sizeof(bad) / sizeof(bad[0]); i++) {
        const can_frame_t frame = speed_command_frame(bad[i]);
        CHECK(!speed_read_command(&frame, &rpm) && rpm == 7);
    }
    can_frame_t frame = speed_command_frame(5);
    frame.len = 1U;
    CHECK(!speed_read_command(&frame, &rpm) && rpm == 7);
    frame = speed_command_frame(5);
    frame.id = SPEED_STATUS_ID;
    CHECK(!speed_read_command(&frame, &rpm) && rpm == 7);
}

static void test_status(void)
{
    const speed_status_t sent = {-123, 12070U, SPEED_FAULT_OVERSPEED, -345};
    speed_status_t got = {0, 0U, SPEED_STOPPED, 0};
    can_frame_t frame = speed_status_frame(&sent);

    CHECK(speed_read_status(&frame, &got));
    CHECK(got.rpm == -123 && got.supply_mv == 12070U && got.state == SPEED_FAULT_OVERSPEED &&
          got.current_ma == -345);
    frame.data[4] = (uint8_t)SPEED_STATE_COUNT;
    CHECK(!speed_read_status(&frame, &got));

    for (int i = 0; i < (int)SPEED_STATE_COUNT; i++) {
        CHECK(strcmp(speed_state_text((speed_state_t)i), "unknown state") != 0);
    }
}

/* The same steps as the loop in drive.c. */
static bool step(speed_watch_t *watch, run_switch_t *sw, bool button, uint32_t now)
{
    bool run = run_switch_update(sw, button, now);
    if (!speed_watch_update(watch, now)) {
        run_switch_stop(sw);
        run = false;
    }
    return run;
}

static void test_commands_stop(void)
{
    speed_watch_t watch = {0};
    run_switch_t sw;
    uint32_t now = UINT32_MAX - 250U; /* crosses the counter wrap */
    bool run = false;

    run_switch_init(&sw, now);

    /* A click without any messages does nothing. */
    for (uint32_t i = 0U; i < 300U; i++) {
        now++;
        run = step(&watch, &sw, (i >= 50U) && (i < 150U), now);
        CHECK(!run);
    }

    /* With messages, a click starts it. */
    for (uint32_t i = 0U; i < 300U; i++) {
        now++;
        if ((i % 20U) == 0U) {
            speed_watch_heard(&watch, 100, now);
        }
        run = step(&watch, &sw, (i >= 50U) && (i < 150U), now);
    }
    CHECK(run && watch.rpm == 100);

    /* A few lost messages are fine, but 100 ms of silence stops it. */
    speed_watch_heard(&watch, 100, now);
    for (uint32_t i = 0U; i < SPEED_TIMEOUT_MS; i++) {
        now++;
        CHECK(step(&watch, &sw, false, now));
    }
    now++;
    CHECK(!step(&watch, &sw, false, now) && watch.rpm == 0);

    /* Messages coming back must not restart the motor. */
    for (uint32_t i = 0U; i < 500U; i++) {
        now++;
        speed_watch_heard(&watch, 100, now);
        CHECK(!step(&watch, &sw, false, now));
    }
}

int main(void)
{
    test_command();
    test_status();
    test_commands_stop();
    (void)printf("speed message tests passed\n");
    return 0;
}
