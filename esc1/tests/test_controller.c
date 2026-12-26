/** Runs the speed controller on a simulated gimbal motor. */
#include <math.h>
#include <string.h>

#include "../as5600.h"
#include "../controller.h"
#include "../motor_config.h"
#include "test.h"

#define PI_D    3.14159265358979
#define SUBSTEP 20 /* physics steps per 1 ms control step */
#define LAG     3  /* ms between the rotor moving and the encoder showing it */

typedef struct {
    double angle; /* mechanical, radians */
    double speed; /* rad/s */
    double resistance;
    double friction; /* N m */
    double cogging;  /* N m */
    double load;     /* N m, against the motion */
    double offset;   /* encoder mounting angle, radians */
    int encoder_sign;
    bool locked;
    bool encoder_dead;
    double history[LAG];
    double inductance;
    double amps[3];     /* true phase currents */
    double seen[3];     /* average over the last step, as the sensors report it */
    double sensor_gain; /* 1 is perfect, 0 is dead, negative is reversed */
    double bad_phase;   /* error added to phase U, in amps */
    bool sensor_dead;
} motor_t;

static double sign(double x)
{
    if (x > 0.0) {
        return 1.0;
    }
    if (x < 0.0) {
        return -1.0;
    }
    return 0.0;
}

/* 220 rpm/V, 7 pole pairs, about 6e-6 kg m2 of rotor. */
static void physics(motor_t *m, const float duty[3], bool on, double supply)
{
    const double flux = 60.0 / (2.0 * PI_D * 220.0) / sqrt(3.0);
    const double inertia = 6e-6;
    const double dt = 0.001 / SUBSTEP;

    for (int k = 0; k < 3; k++) {
        m->seen[k] = 0.0;
    }

    for (int i = 0; i < SUBSTEP; i++) {
        const double turn = m->angle * 7.0;
        double torque = 0.0;
        for (int k = 0; k < 3; k++) {
            const double shape = cos(turn - (2.0 * PI_D * k / 3.0));
            double volts = 0.0;
            if (on) {
                volts = (((double)duty[k] - 0.5) * supply) - (flux * m->speed * shape);
            }
            m->amps[k] += (volts - (m->resistance * m->amps[k])) / m->inductance * dt;
            m->seen[k] += m->amps[k] / SUBSTEP;
            torque += flux * shape * m->amps[k];
        }
        torque += m->cogging * sin(m->angle * 84.0);
        const double drag = m->friction + m->load;
        if (fabs(m->speed) < 0.05 && fabs(torque) <= drag) {
            m->speed = 0.0;
        } else {
            double way = sign(m->speed);
            if (fabs(m->speed) < 0.05) {
                way = sign(torque);
            }
            m->speed += (torque - (drag * way)) / inertia * dt;
        }
        if (m->locked) {
            m->speed = 0.0;
        }
        m->angle += m->speed * dt;
    }
}

static uint16_t encoder(motor_t *m)
{
    const double seen = m->history[0];
    memmove(&m->history[0], &m->history[1], (LAG - 1) * sizeof m->history[0]);
    m->history[LAG - 1] = m->angle;
    const double turns = ((seen * m->encoder_sign) + m->offset) / (2.0 * PI_D);
    return (uint16_t)((long)floor((turns - floor(turns)) * 4096.0) % 4096);
}

static motor_t new_motor(double start, double offset, int encoder_sign)
{
    motor_t m = {.angle = start,
                 .resistance = 3.5,
                 .inductance = 1e-3,
                 .sensor_gain = 1.0,
                 .friction = 4e-4,
                 .cogging = 3e-4,
                 .offset = offset,
                 .encoder_sign = encoder_sign};
    for (int i = 0; i < LAG; i++) {
        m.history[i] = start;
    }
    return m;
}

/* About 7 mA rms, as measured on the board. */
static double noise(void)
{
    static uint32_t state = 1U;
    state = (state * 1664525U) + 1013904223U;
    return (((double)(state >> 16U) / 32768.0) - 1.0) * 0.012;
}

static double peak_amps;

typedef struct {
    double mean;
    double worst;
} result_t;

static result_t run(controller_t *c, motor_t *m, bool on, double supply, double target, int ms)
{
    result_t r = {0.0, 0.0};
    for (int t = 0; t < ms; t++) {
        controller_input_t in = {.run = on,
                                 .encoder_ok = !m->encoder_dead,
                                 .angle = encoder(m),
                                 .supply_v = (float)supply,
                                 .target_rpm = (float)target,
                                 .current_ok = !m->sensor_dead,
                                 .dt_s = 0.001F};
        for (int i = 0; i < 3; i++) {
            in.amps[i] = (float)((m->seen[i] * m->sensor_gain) + noise());
        }
        in.amps[0] += (float)m->bad_phase;
        controller_step(c, &motor_config, &in);
        for (int i = 0; i < 3; i++) {
            CHECK(c->duty[i] >= 0.33F && c->duty[i] <= 0.67F); /* never above 2.0 V */
        }
        physics(m, c->duty, controller_driving(c), supply);
        for (int i = 0; i < 3; i++) {
            CHECK(fabs(m->amps[i]) < 1.0); /* whatever happens, the motor's maximum holds */
            peak_amps = fmax(peak_amps, fabs(m->amps[i]));
        }
        const double rpm = m->speed * 60.0 / (2.0 * PI_D);
        if (t >= ms / 2) {
            r.mean += rpm / (ms - (ms / 2));
            r.worst = fmax(r.worst, fabs(rpm - target));
        }
    }
    return r;
}

static void test_holds_speed(void)
{
    for (int k = 0; k < 24; k++) {
        const int way = 1 - (2 * (k % 2));
        motor_t m = new_motor(0.263 * k, 1.1 * k, way);
        if (k % 3 == 0) {
            m.resistance = 5.1;
        }
        if (k % 4 == 1) {
            m.inductance = 3e-3;
        }
        if (k % 4 == 2) {
            m.inductance = 3e-4;
            m.resistance = 2.3;
        }
        if (k % 5 == 1) {
            m.sensor_gain = 1.25;
        }
        if (k % 5 == 2) {
            m.sensor_gain = 0.8;
        }
        controller_t c;
        controller_init(&c);
        run(&c, &m, true, 12.0, 100.0, 3300);
        CHECK(c.state == CONTROLLER_RUNNING);
        CHECK(c.direction * (float)way > 0.0F);

        const double targets[] = {100.0, 200.0, 40.0, -100.0};
        for (int i = 0; i < 4; i++) {
            const result_t r = run(&c, &m, true, 12.0, targets[i], 6000);
            if (k < 2) {
                (void)printf("  target %4.0f rpm: mean %6.1f, worst error %5.1f\n", targets[i],
                             r.mean, r.worst);
            }
            CHECK(c.state == CONTROLLER_RUNNING);
            CHECK(fabs(r.mean - targets[i]) < 2.0);
            CHECK(r.worst < 25.0);
        }
        const result_t still = run(&c, &m, true, 12.0, 0.0, 4000);
        CHECK(fabs(still.mean) < 2.0);
    }
}

static void test_recovers_from_load(void)
{
    motor_t m = new_motor(0.4, 2.0, -1);
    controller_t c;
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 7000);
    m.load = 4e-3; /* a finger rubbing on the rotor */
    const result_t r = run(&c, &m, true, 12.0, 100.0, 4000);
    (void)printf("  100 rpm with a load: mean %.1f, current %.3f A\n", r.mean, (double)c.amps);
    CHECK(fabs(r.mean - 100.0) < 3.0);
    CHECK(c.amps > 0.05F);
}

/* A finger pressing harder and harder for 1.4 s, holding, then letting go. */
static void test_holds_during_press(void)
{
    motor_t m = new_motor(0.4, 2.0, 1);
    controller_t c;
    double mean = 0.0;

    controller_init(&c);
    run(&c, &m, true, 12.0, 60.0, 6000);
    for (int t = 0; t < 1600; t++) {
        m.load = 6.4e-3 * fmin(1.0, t / 1400.0);
        run(&c, &m, true, 12.0, 60.0, 1);
        mean += m.speed * 60.0 / (2.0 * PI_D) / 1600.0;
    }
    (void)printf("  60 rpm during a press: mean %.1f, current %.3f A\n", mean, (double)c.amps);
    CHECK(mean > 57.0 && c.amps > 0.15F);
    m.load = 0.0;
    run(&c, &m, true, 12.0, 60.0, 500);
    const result_t r = run(&c, &m, true, 12.0, 60.0, 1000);
    CHECK(fabs(r.mean - 60.0) < 2.0 && r.worst < 10.0);
}

static void test_faults(void)
{
    controller_t c;

    motor_t m = new_motor(0.4, 2.0, 1);
    controller_init(&c);
    run(&c, &m, true, 0.5, 100.0, 100);
    CHECK(c.fault == FAULT_SUPPLY && !controller_driving(&c));

    m = new_motor(0.4, 2.0, 1);
    m.locked = true;
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 4000);
    CHECK(c.fault == FAULT_CALIBRATION && !controller_driving(&c));

    m = new_motor(0.4, 2.0, 1);
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 5000);
    CHECK(c.state == CONTROLLER_RUNNING);
    m.locked = true;
    run(&c, &m, true, 12.0, 100.0, 4000);
    CHECK(c.fault == FAULT_STALL && !controller_driving(&c));
    run(&c, &m, true, 12.0, 100.0, 100); /* stays off until stopped */
    CHECK(!controller_driving(&c));
    m.locked = false;
    run(&c, &m, false, 12.0, 100.0, 50);
    CHECK(c.state == CONTROLLER_OFF);
    run(&c, &m, true, 12.0, 100.0, 5000);
    CHECK(c.state == CONTROLLER_RUNNING);
    m.encoder_dead = true;
    run(&c, &m, true, 12.0, 100.0, 3);
    CHECK(c.fault == FAULT_ENCODER && !controller_driving(&c));

    /* The encoder comes loose and slips while running, so pushes go backwards. */
    const double targets[] = {100.0, 200.0, -100.0, 0.0};
    for (int i = 0; i < 4; i++) {
        m = new_motor(0.4, 2.0, 1);
        controller_init(&c);
        run(&c, &m, true, 12.0, targets[i], 5000);
        CHECK(c.state == CONTROLLER_RUNNING);
        m.offset += PI_D / 7.0;
        m.speed += 1.0;
        run(&c, &m, true, 12.0, targets[i], 6000);
        CHECK(c.state == CONTROLLER_FAULT);
    }
}

static void test_current_faults(void)
{
    controller_t c;
    motor_t m = new_motor(0.4, 2.0, 1);

    /* Dead or reversed sensors are found during calibration. */
    const double gains[] = {0.0, -1.0};
    for (int i = 0; i < 2; i++) {
        m = new_motor(0.4, 2.0, 1);
        m.sensor_gain = gains[i];
        controller_init(&c);
        run(&c, &m, true, 12.0, 100.0, 4000);
        CHECK(c.fault == FAULT_CURRENT_SENSOR && !controller_driving(&c));
    }

    /* No zero level yet, so no valid readings. */
    m = new_motor(0.4, 2.0, 1);
    m.sensor_dead = true;
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 3);
    CHECK(c.fault == FAULT_CURRENT_SENSOR && !controller_driving(&c));

    /* Failures while running. */
    m = new_motor(0.4, 2.0, 1);
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 5000);
    CHECK(c.state == CONTROLLER_RUNNING);
    m.sensor_dead = true;
    run(&c, &m, true, 12.0, 100.0, 1); /* one missed reading is fine */
    CHECK(c.state == CONTROLLER_RUNNING);
    m.sensor_dead = false;
    run(&c, &m, true, 12.0, 100.0, 1000);
    CHECK(c.state == CONTROLLER_RUNNING);
    m.bad_phase = 0.3;
    run(&c, &m, true, 12.0, 100.0, 40);
    CHECK(c.fault == FAULT_CURRENT_SENSOR && !controller_driving(&c));

    /* A partly shorted motor: too much current in calibration. */
    m = new_motor(0.4, 2.0, 1);
    m.resistance = 0.5;
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 4000);
    CHECK(c.fault == FAULT_OVERCURRENT && !controller_driving(&c));
}

/* A blocked shaft gets the set current and no more. */
static void test_current_limit(void)
{
    motor_t m = new_motor(0.4, 2.0, 1);
    controller_t c;
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 5000);
    m.locked = true;
    run(&c, &m, true, 12.0, 100.0, 500);
    peak_amps = 0.0;
    run(&c, &m, true, 12.0, 100.0, 1300);
    (void)printf("  blocked shaft: %.2f A\n", peak_amps);
    CHECK(c.state == CONTROLLER_RUNNING && peak_amps < 0.40);
}

static void test_restart_and_stop(void)
{
    motor_t m = new_motor(1.4, 0.3, 1);
    controller_t c;
    controller_init(&c);
    run(&c, &m, true, 12.0, 100.0, 5000);
    run(&c, &m, false, 12.0, 100.0, 1);
    CHECK(!controller_driving(&c)); /* stops within one step */
    m.angle += 40.0;                /* turned by hand while off */
    run(&c, &m, false, 12.0, 100.0, 500);
    const result_t r = run(&c, &m, true, 12.0, 100.0, 4000);
    CHECK(fabs(r.mean - 100.0) < 2.0); /* no second calibration needed */
}

int main(void)
{
    test_holds_speed();
    test_recovers_from_load();
    test_holds_during_press();
    test_faults();
    test_current_faults();
    test_current_limit();
    test_restart_and_stop();
    (void)printf("controller tests passed\n");
    return 0;
}
