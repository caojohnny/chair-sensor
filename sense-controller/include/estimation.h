#ifndef ESTIMATION_H
#define ESTIMATION_H

#include <stdbool.h>
#include <stdint.h>

#include <digital_filter.h>
#include <kalman_filter.h>

enum EstimationMode
{
    EST_MODE_INIT,
    EST_MODE_STANDBY,
    EST_MODE_TARE,
    EST_MODE_ALIGN,
    EST_MODE_RUN
};

struct EstimationState
{
    enum EstimationMode mode;

    uint32_t standby_duration_ms;
    uint32_t tare_duration_ms;
    uint32_t align_duration_ms;

    struct DigitalFilter1 tof_lpf;
    struct DigitalFilter1 accel_hpf;
    struct KalmanFilter2d kf;

    double g_magnitude;
    struct Vec3d g;
    double tof_tare;

    uint32_t standby_start_ms;
};

void est_init(struct EstimationState* state,
        uint32_t standby_duration_ms,
        uint32_t tare_duration_ms,
        uint32_t align_duration_ms);

bool est_step(struct EstimationState* state,
        struct Vec3d accel,
        double tof,
        bool tof_valid);

double est_get_level(struct EstimationState* state);

#endif // ESTIMATION_H

