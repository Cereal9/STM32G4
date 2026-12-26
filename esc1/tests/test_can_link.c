/** PC tests for the CAN test messages. */
#include <string.h>

#include "../../src/can_link.h"
#include "test.h"

int main(void)
{
    const uint32_t numbers[] = {0U, 1U, 0x12345678U, 0xFFFFFFFFU};
    uint32_t number = 7U;
    uint16_t supply = 7U;

    for (size_t i = 0U; i < sizeof(numbers) / sizeof(numbers[0]); i++) {
        const can_frame_t ping = can_link_ping(numbers[i]);
        CHECK(ping.id == 0x100U && ping.len == 4U);
        CHECK(can_link_read_ping(&ping, &number) && number == numbers[i]);

        const can_frame_t answer = can_link_answer(numbers[i], 12090U);
        CHECK(answer.id == 0x101U && answer.len == 6U);
        CHECK(can_link_read_answer(&answer, &number, &supply));
        CHECK(number == numbers[i] && supply == 12090U);
        CHECK(!can_link_read_ping(&answer, &number));
        CHECK(!can_link_read_answer(&ping, &number, &supply));
    }

    /* Wrong lengths are refused and leave the outputs alone. */
    can_frame_t bad = can_link_ping(5U);
    bad.len = 3U;
    number = 7U;
    CHECK(!can_link_read_ping(&bad, &number) && number == 7U);
    bad = can_link_answer(5U, 5U);
    bad.len = 8U;
    CHECK(!can_link_read_answer(&bad, &number, &supply) && number == 7U && supply == 12090U);

    can_status_t status = {false, false, CAN_ERROR_ACK, 128U};
    CHECK(strstr(can_link_advice(&status), "ESC1 does not hear") != NULL);
    status.last_error = CAN_ERROR_BIT0;
    CHECK(strstr(can_link_advice(&status), "SLNT") != NULL);
    status.last_error = CAN_ERROR_BIT1;
    CHECK(strstr(can_link_advice(&status), "stuck") != NULL);
    status.last_error = CAN_ERROR_NONE;
    CHECK(strstr(can_link_advice(&status), "no answer") != NULL);
    status.synchronizing = true;
    CHECK(strstr(can_link_advice(&status), "stuck") != NULL);
    status.synchronizing = false;
    status.last_error = CAN_ERROR_CRC;
    CHECK(strstr(can_link_advice(&status), "termination") != NULL);

    (void)printf("CAN message tests passed\n");
    return 0;
}
