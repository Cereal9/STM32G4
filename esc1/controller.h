/**
 * @file    controller.h
 * @brief   Holds the motor at a set speed, using the AS5600 angle.
 *
 * On the first start it turns the motor slowly for about three seconds to learn
 * where the encoder's zero is and which way it counts. After that a PI loop turns
 * the speed error into a wanted current, and current_loop.h makes that current
 * flow a quarter electrical turn ahead of the rotor. No register access here: the PC tests run it
 * on a simulated motor.
 */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>

#include "current_loop.h"

typedef enum {
    CONTROLLER_OFF,
    CONTROLLER_CALIBRATING,
    CONTROLLER_RUNNING,
    CONTROLLER_FAULT
} controller_state_t;

typedef enum {
    FAULT_NONE,
    FAULT_SUPPLY,      /**< Supply outside supply_min_v to supply_max_v. */
    FAULT_ENCODER,     /**< Several encoder reads in a row failed. */
    FAULT_CALIBRATION, /**< The shaft did not turn as far as it was driven. */
    FAULT_STALL,       /**< Full current, but hardly turning or going backwards. */
    FAULT_OVERSPEED,
    FAULT_CURRENT_SENSOR, /**< No valid readings, or they do not add up to zero. */
    FAULT_OVERCURRENT     /**< A phase went over trip_a. */
} controller_fault_t;

typedef struct {
    float supply_v;
    float supply_min_v;
    float supply_max_v;
    current_loop_config_t current;
    float calibrate_v; /**< Phase voltage during calibration. */
    float limit_a;     /**< Largest torque current. */
    float trip_a;      /**< Any phase above this turns the motor off. */
    float pole_pairs;
    float kp;         /**< A per rpm. */
    float ki;         /**< A per rpm per second. */
    float ramp_rpm_s; /**< How fast the speed target may change. */
    float filter_s;   /**< Smoothing time of the measured speed. */
    float delay_s;    /**< Age of the encoder angle when it is used. */
    float overspeed_rpm;
} controller_config_t;

typedef struct {
    bool run;        /**< False stops the motor at once and clears a fault. */
    bool encoder_ok; /**< This step's angle is valid. */
    uint16_t angle;  /**< AS5600 counts. */
    float supply_v;  /**< Measured. */
    bool current_ok; /**< amps is valid. */
    float amps[3];   /**< Average phase currents since the last step. */
    float target_rpm;
    float dt_s;
} controller_input_t;

typedef struct {
    controller_state_t state;
    controller_fault_t fault;
    float rpm;     /**< Measured. Positive is the way spin.c turns. */
    float target;  /**< After the ramp. */
    float amps;    /**< Wanted torque current. Negative pushes backwards. */
    float volts;   /**< Size of the applied voltage. */
    float duty[3]; /**< Use only while controller_driving() is true. */

    current_loop_t current;
    float integral;
    float time_s; /**< Time since calibration began. */
    float bad_supply_s;
    float stall_s;
    float bad_sum_s;
    float zero;       /**< Encoder position where the electrical angle is 0. */
    float direction;  /**< 1 or -1: which way the encoder counts. */
    int32_t position; /**< Encoder counts, within one turn. */
    int32_t moved;    /**< Counts moved since the last calibration mark. */
    int32_t start_to_top;
    uint32_t bad_reads;
    uint32_t bad_currents;
    uint16_t last_angle;
    uint8_t mark;
    bool have_angle;
    bool calibrated;
} controller_t;

void controller_init(controller_t *c);

/** @brief Run one control step, about once per millisecond. */
void controller_step(controller_t *c, const controller_config_t *config,
                     const controller_input_t *in);

/** @brief True while the PWM outputs should be on. */
bool controller_driving(const controller_t *c);

#endif /* CONTROLLER_H */
