/**
 * @file    can.c
 * @brief   See can.h.
 *
 * Registers: RM0440, FDCAN chapter. The message RAM layout is fixed on the G4;
 * the offsets match SRAMCAN_* in ST's stm32g4xx_hal_fdcan.c.
 */
#include "can.h"

#include <stddef.h>

#include "clock.h"
#include "stm32g4xx.h"

/*
 * 170 MHz / 10 = 17 MHz, and 34 of those per bit = 500 kbit/s. The bit is
 * 1 sync + 23 before the sample point (71 %) + 10 after it. The wide jump
 * width tolerates 1.1 % clock error on each board, because both run from
 * their internal oscillator.
 */
#define BIT_PRESCALER 10UL
#define BIT_SEG1      23UL
#define BIT_SEG2      10UL
#define BIT_JUMP      10UL

_Static_assert(CLOCK_SYSCLK_HZ / (BIT_PRESCALER * (1UL + BIT_SEG1 + BIT_SEG2)) == 500000UL,
               "CAN bit rate is not 500 kbit/s");

/* Message RAM, in 32-bit words. */
#define RAM_WORDS     212U /* 0x350 bytes */
#define RAM_RX_FIFO0  44U  /* 0xB0 bytes */
#define RAM_TX_FIFO   158U /* 0x278 bytes */
#define ELEMENT_WORDS 18U

#define ELEMENT_ID_POS  18U
#define ELEMENT_ID_MASK 0x7FFUL
#define ELEMENT_LEN_POS 16U

#define LAST_ERROR_UNCHANGED 7U
#define TIMEOUT_MS           10U

static uint32_t s_last_error;

static volatile uint32_t *message_ram(void)
{
    return (volatile uint32_t *)SRAMCAN_BASE;
}

static bool wait_init_bit(uint32_t wanted)
{
    const uint32_t start_ms = clock_millis();

    while ((FDCAN1->CCCR & FDCAN_CCCR_INIT) != wanted) {
        if ((clock_millis() - start_ms) > TIMEOUT_MS) {
            return false;
        }
    }
    return true;
}

bool can_init(bool loopback)
{
    /* Kernel clock = PCLK1 (FDCANSEL = 0b10). */
    RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_FDCANSEL) | RCC_CCIPR_FDCANSEL_1;
    RCC->APB1ENR1 |= RCC_APB1ENR1_FDCANEN;
    (void)RCC->APB1ENR1;
    RCC->APB1RSTR1 |= RCC_APB1RSTR1_FDCANRST;
    RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_FDCANRST;

    FDCAN1->CCCR = FDCAN_CCCR_INIT;
    if (!wait_init_bit(FDCAN_CCCR_INIT)) {
        return false;
    }
    FDCAN1->CCCR |= FDCAN_CCCR_CCE; /* unlock the settings below */

    FDCAN_CONFIG->CKDIV = 0U; /* divide by 1 */
    FDCAN1->NBTP =
        ((BIT_JUMP - 1UL) << FDCAN_NBTP_NSJW_Pos) | ((BIT_PRESCALER - 1UL) << FDCAN_NBTP_NBRP_Pos) |
        ((BIT_SEG1 - 1UL) << FDCAN_NBTP_NTSEG1_Pos) | ((BIT_SEG2 - 1UL) << FDCAN_NBTP_NTSEG2_Pos);

    /* Every 11-bit frame goes to FIFO 0. Reject remote and 29-bit frames. */
    FDCAN1->RXGFC = FDCAN_RXGFC_RRFS | FDCAN_RXGFC_RRFE | (2UL << FDCAN_RXGFC_ANFE_Pos);
    FDCAN1->TXBC = 0U; /* send in order */

    if (loopback) {
        FDCAN1->CCCR |= FDCAN_CCCR_TEST | FDCAN_CCCR_MON;
        FDCAN1->TEST |= FDCAN_TEST_LBCK;
    }

    for (uint32_t i = 0U; i < RAM_WORDS; i++) {
        message_ram()[i] = 0U;
    }

    s_last_error = CAN_ERROR_NONE;
    FDCAN1->CCCR &= ~FDCAN_CCCR_INIT; /* this also locks the settings again */
    return wait_init_bit(0U);
}

bool can_send(const can_frame_t *frame)
{
    if ((frame->id > ELEMENT_ID_MASK) || (frame->len > CAN_MAX_DATA)) {
        return false;
    }
    if (FDCAN1->TXBRP != 0U) {
        return false;
    }

    const uint32_t slot = (FDCAN1->TXFQS & FDCAN_TXFQS_TFQPI) >> FDCAN_TXFQS_TFQPI_Pos;
    volatile uint32_t *element = &message_ram()[RAM_TX_FIFO + (slot * ELEMENT_WORDS)];
    uint32_t words[2] = {0U, 0U};

    for (uint32_t i = 0U; i < frame->len; i++) {
        words[i / 4U] |= (uint32_t)frame->data[i] << (8U * (i % 4U));
    }
    element[0] = frame->id << ELEMENT_ID_POS;
    element[1] = frame->len << ELEMENT_LEN_POS;
    element[2] = words[0];
    element[3] = words[1];
    __DSB(); /* the message must be in RAM before the request */
    FDCAN1->TXBAR = 1UL << slot;
    return true;
}

bool can_receive(can_frame_t *frame)
{
    const uint32_t state = FDCAN1->RXF0S;

    if ((state & FDCAN_RXF0S_F0FL) == 0U) {
        return false;
    }

    const uint32_t slot = (state & FDCAN_RXF0S_F0GI) >> FDCAN_RXF0S_F0GI_Pos;
    const volatile uint32_t *element = &message_ram()[RAM_RX_FIFO0 + (slot * ELEMENT_WORDS)];
    const uint32_t words[2] = {element[2], element[3]};

    frame->id = (element[0] >> ELEMENT_ID_POS) & ELEMENT_ID_MASK;
    frame->len = (element[1] >> ELEMENT_LEN_POS) & 0xFU;
    if (frame->len > CAN_MAX_DATA) { /* 9 to 15 also mean 8 bytes in classic CAN */
        frame->len = CAN_MAX_DATA;
    }
    for (uint32_t i = 0U; i < CAN_MAX_DATA; i++) {
        frame->data[i] = (uint8_t)(words[i / 4U] >> (8U * (i % 4U)));
    }
    FDCAN1->RXF0A = slot; /* free the slot */
    return true;
}

can_status_t can_poll_status(void)
{
    const uint32_t psr = FDCAN1->PSR; /* reading resets LEC to "unchanged" */
    const uint32_t error = (psr & FDCAN_PSR_LEC) >> FDCAN_PSR_LEC_Pos;

    if (error != LAST_ERROR_UNCHANGED) {
        s_last_error = error;
    }

    const can_status_t status = {
        .bus_off = (psr & FDCAN_PSR_BO) != 0U,
        .synchronizing = (psr & FDCAN_PSR_ACT) == 0U,
        .last_error = s_last_error,
        .tx_errors = (FDCAN1->ECR & FDCAN_ECR_TEC) >> FDCAN_ECR_TEC_Pos,
    };

    /* Bus-off sets INIT. Clearing it rejoins after 129 idle periods (RM0440). */
    if (status.bus_off && ((FDCAN1->CCCR & FDCAN_CCCR_INIT) != 0U)) {
        FDCAN1->CCCR &= ~FDCAN_CCCR_INIT;
    }
    return status;
}
