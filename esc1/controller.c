/**
 * @file    controller.c
 * @brief   See controller.h.
 */
#include "controller.h"

#include <math.h>

#include "as5600.h"
#include "current_sense.h"
#include "phase.h"

#define MAX_BAD_READS 3U
#define BAD_SUPPLY_S  0.02F
#define STALL_S       2.0F

/* The three currents must add up to zero. Sensor noise is about 0.01 A. */
#define BAD_SUM_A 0.15F
#define BAD_SUM_S 0.02F

/*
 * Calibration: hold at 0, turn forwards one electrical turn, go a little past
 * it, and come back. Friction leaves the rotor slightly behind each time, so
 * the average of arriving from both sides is the true position.
 */
#define T_RAMPED   0.5F /* voltage fully up */
#define T_START    1.0F /* mark 1: rest position at 0 */
#define T_AT_TOP   2.0F /* reached one turn */
#define T_TOP      2.3F /* mark 2: rest position, arrived forwards */
#define T_PAST     2.6F /* reached one and a quarter turns */
#define T_BACK     2.9F /* back at one turn */
#define T_FINISHED 3.2F /* mark 3: rest position, arrived backwards */
#define OVERSHOOT  0.25F

static void stop(controller_t *c, controller_state_t state, controller_fault_t fault)
{
    c->state = state;
    c->fault = fault;
    c->amps = 0.0F;
    c->volts = 0.0F;
    current_loop_reset(&c->current);
    c->target = 0.0F;
    c->integral = 0.0F;
    c->time_s = 0.0F;
    c->bad_supply_s = 0.0F;
    c->stall_s = 0.0F;
    c->bad_sum_s = 0.0F;
    c->moved = 0;
    c->mark = 0U;
    for (int i = 0; i < 3; i++) {
        c->duty[i] = 0.5F;
    }
    if (fault != FAULT_NONE) {
        c->calibrated = false;
    }
}

void controller_init(controller_t *c)
{
    *c = (controller_t){0};
    c->direction = 1.0F;
    stop(c, CONTROLLER_OFF, FAULT_NONE);
}

bool controller_driving(const controller_t *c)
{
    return (c->state == CONTROLLER_CALIBRATING) || (c->state == CONTROLLER_RUNNING);
}

/* Follow the shaft and measure its speed, whether or not the motor is driven. */
static void track(controller_t *c, const controller_config_t *config, const controller_input_t *in)
{
    if (!in->encoder_ok) {
        c->bad_reads++;
        return;
    }
    c->bad_reads = 0U;

    if (!c->have_angle) {
        c->have_angle = true;
        c->last_angle = in->angle;
        c->position = (int32_t)in->angle;
        return;
    }

    const int32_t step = as5600_delta(c->last_angle, in->angle);
    c->last_angle = in->angle;
    c->position = (int32_t)in->angle;
    if (c->state == CONTROLLER_CALIBRATING) {
        c->moved += step;
    }

    const float rpm = c->direction * (float)step * 60.0F / ((float)AS5600_COUNTS * in->dt_s);
    c->rpm += (rpm - c->rpm) * in->dt_s / (config->filter_s + in->dt_s);
}

/* Electrical angle to apply at this point of the calibration, in turns. */
static float calibration_turn(float t)
{
    if (t < T_START) {
        return 0.0F;
    }
    if (t < T_AT_TOP) {
        return (t - T_START) / (T_AT_TOP - T_START);
    }
    if (t < T_TOP) {
        return 1.0F;
    }
    if (t < T_PAST) {
        return 1.0F + (OVERSHOOT * (t - T_TOP) / (T_PAST - T_TOP));
    }
    if (t < T_BACK) {
        return 1.0F + (OVERSHOOT * (T_BACK - t) / (T_BACK - T_PAST));
    }
    return 1.0F;
}

static void calibrate(controller_t *c, const controller_config_t *config,
                      const controller_input_t *in)
{
    c->time_s += in->dt_s;

    if ((c->mark == 0U) && (c->time_s >= T_START)) {
        /* A known voltage on a still motor: the sensors must agree, sign included. */
        const float expected = config->calibrate_v / config->current.ohms;
        if (current_along(0.0F, in->amps) < (0.4F * expected)) {
            stop(c, CONTROLLER_FAULT, FAULT_CURRENT_SENSOR);
            return;
        }
        c->moved = 0;
        c->mark = 1U;
    }
    if ((c->mark == 1U) && (c->time_s >= T_TOP)) {
        c->start_to_top = c->moved;
        c->moved = 0;
        c->mark = 2U;
    }
    if ((c->mark == 2U) && (c->time_s >= T_FINISHED)) {
        const float expected = (float)AS5600_COUNTS / config->pole_pairs;
        const float travelled = fabsf((float)c->start_to_top);
        if ((travelled < (0.7F * expected)) || (travelled > (1.3F * expected))) {
            stop(c, CONTROLLER_FAULT, FAULT_CALIBRATION);
            return;
        }
        c->direction = 1.0F;
        if (c->start_to_top < 0) {
            c->direction = -1.0F;
        }
        c->zero = (float)c->position - ((float)c->moved / 2.0F);
        c->rpm = 0.0F;
        c->volts = 0.0F;
        c->calibrated = true;
        c->state = CONTROLLER_RUNNING;
        return;
    }

    c->volts = phase_ramp(c->volts, config->calibrate_v, config->calibrate_v * in->dt_s / T_RAMPED);
    phase_duty(calibration_turn(c->time_s), c->volts, config->supply_v, c->duty);
}

static float clamp(float value, float limit)
{
    if (value > limit) {
        return limit;
    }
    if (value < -limit) {
        return -limit;
    }
    return value;
}

static void regulate(controller_t *c, const controller_config_t *config,
                     const controller_input_t *in)
{
    c->target = phase_ramp(c->target, in->target_rpm, config->ramp_rpm_s * in->dt_s);

    const float error = c->target - c->rpm;
    c->integral = clamp(c->integral + (config->ki * error * in->dt_s), config->limit_a);
    c->amps = clamp((config->kp * error) + c->integral, config->limit_a);

    if (fabsf(c->rpm) > config->overspeed_rpm) {
        stop(c, CONTROLLER_FAULT, FAULT_OVERSPEED);
        return;
    }

    const bool pushing_hard = fabsf(c->amps) > (0.95F * config->limit_a);
    float progress = c->rpm; /* speed in the direction of the push */
    if (c->amps < 0.0F) {
        progress = -c->rpm;
    }
    /* Also catches running away backwards, if the encoder slips on the shaft. */
    if (pushing_hard && (progress < (0.2F * fabsf(c->target)))) {
        c->stall_s += in->dt_s;
        if (c->stall_s > STALL_S) {
            stop(c, CONTROLLER_FAULT, FAULT_STALL);
            return;
        }
    } else {
        c->stall_s = 0.0F;
    }

    /* The angle is slightly old by now, so add how far the rotor has moved. The
       currents are an average over the last step, so they belong one step earlier. */
    const float turns = c->direction * ((float)c->position - c->zero) / (float)AS5600_COUNTS;
    const float turns_per_s = c->rpm / 60.0F;
    const float applied = (turns + (turns_per_s * config->delay_s)) * config->pole_pairs;
    const float measured = applied - (turns_per_s * in->dt_s * config->pole_pairs);
    current_loop_step(&c->current, &config->current, in->amps, c->amps, measured, applied,
                      in->dt_s);
    c->volts = c->current.volts;
    phase_duty(c->current.turn, c->volts, config->supply_v, c->duty);
}

static bool supply_bad(controller_t *c, const controller_config_t *config,
                       const controller_input_t *in)
{
    const bool good =
        (in->supply_v >= config->supply_min_v) && (in->supply_v <= config->supply_max_v);
    if (good) {
        c->bad_supply_s = 0.0F;
        return false;
    }
    c->bad_supply_s += in->dt_s;
    return c->bad_supply_s > BAD_SUPPLY_S;
}

/* Only means something while the outputs are on. */
static controller_fault_t current_fault(controller_t *c, const controller_config_t *config,
                                        const controller_input_t *in)
{
    if (!in->current_ok) {
        c->bad_currents++;
        if (c->bad_currents >= MAX_BAD_READS) {
            return FAULT_CURRENT_SENSOR;
        }
        return FAULT_NONE;
    }
    c->bad_currents = 0U;

    float sum = 0.0F;
    for (int i = 0; i < 3; i++) {
        if (!(fabsf(in->amps[i]) <= config->trip_a)) { /* also catches NaN */
            return FAULT_OVERCURRENT;
        }
        sum += in->amps[i];
    }
    if (fabsf(sum) < BAD_SUM_A) {
        c->bad_sum_s = 0.0F;
        return FAULT_NONE;
    }
    c->bad_sum_s += in->dt_s;
    if (c->bad_sum_s > BAD_SUM_S) {
        return FAULT_CURRENT_SENSOR;
    }
    return FAULT_NONE;
}

void controller_step(controller_t *c, const controller_config_t *config,
                     const controller_input_t *in)
{
    track(c, config, in);

    if (!in->run) {
        c->bad_currents = 0U;
        stop(c, CONTROLLER_OFF, FAULT_NONE);
        return;
    }
    if (c->state == CONTROLLER_FAULT) {
        return;
    }
    if ((c->bad_reads >= MAX_BAD_READS) || !c->have_angle) {
        stop(c, CONTROLLER_FAULT, FAULT_ENCODER);
        return;
    }
    if (supply_bad(c, config, in)) {
        stop(c, CONTROLLER_FAULT, FAULT_SUPPLY);
        return;
    }

    const controller_fault_t current = current_fault(c, config, in);
    if (current != FAULT_NONE) {
        stop(c, CONTROLLER_FAULT, current);
        return;
    }
    if (!in->current_ok) {
        return; /* one missed reading: keep the last output for a step */
    }

    if (c->state == CONTROLLER_OFF) {
        c->state = CONTROLLER_CALIBRATING;
        if (c->calibrated) {
            c->state = CONTROLLER_RUNNING;
        }
    }
    if (c->state == CONTROLLER_CALIBRATING) {
        calibrate(c, config, in);
    } else {
        regulate(c, config, in);
    }
}
