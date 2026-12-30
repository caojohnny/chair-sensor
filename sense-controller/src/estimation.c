#include <estimation.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(estimation);

void est_init(struct EstimationState* state,
        uint32_t standby_duration_ms,
        uint32_t align_duration_ms)
{
    state->mode = EST_MODE_INIT;

    state->standby_duration_ms = standby_duration_ms;
    state->align_duration_ms = align_duration_ms;
}

bool est_step(struct EstimationState* state,
        struct Vec3d accel,
        double tof,
        bool tof_valid)
{
    uint32_t current_ms = k_uptime_get_32();

    switch (state->mode)
    {
        case EST_MODE_INIT:
            LOG_INF("init");
            state->standby_start_ms = current_ms;
            state->mode = EST_MODE_STANDBY;
            
            // Re-init filter states for re-tares
            state->accel_hpf.last_x = 0;
            state->accel_hpf.last_y = 0;

            state->tof_lpf.last_x = 0;
            state->tof_lpf.last_y = 0;

            state->kf.x_hat_next = state->kf.initial_value;
            state->kf.P_next = state->kf.P;

            break;
        case EST_MODE_STANDBY:
            // Else do nothing - wait for quiescence

            uint32_t standby_end_ms = state->standby_start_ms + state->standby_duration_ms;
            if (current_ms >= standby_end_ms)
            {
                LOG_INF("tare");
                state->mode = EST_MODE_TARE;
            }

            break;
        case EST_MODE_TARE:
            state->g_magnitude = vec3d_magnitude(accel);
            state->g = vec3d_normalize(accel);

            if (tof_valid)
            {
                state->tof_tare = tof;

                LOG_INF("align");
                state->mode = EST_MODE_ALIGN;
            }

            break;
        case EST_MODE_ALIGN:
        case EST_MODE_RUN:
        {
            accel = vec3d_projection(accel, state->g);
            double accel_down = vec3d_magnitude(accel) - state->g_magnitude;
            double accel_filtered = filter_update(&state->accel_hpf, accel_down);
            kf_predict(&state->kf, accel_filtered);

            if (tof_valid)
            {
                double tof_filtered = filter_update(&state->tof_lpf, tof - state->tof_tare);
                kf_correct(&state->kf, tof_filtered);
            }

            if (state->mode == EST_MODE_ALIGN)
            {
                uint32_t align_end_ms = state->standby_start_ms + 
                    state->standby_duration_ms +
                    state->align_duration_ms;
                if (current_ms >= align_end_ms)
                {
                    LOG_INF("run");
                    state->mode = EST_MODE_RUN;
                }

                state->g_magnitude += accel_filtered / 2;
                state->g = vec3d_normalize(
                        vec3d_scalar_mul(
                            vec3d_add(state->g, vec3d_normalize(accel)), 0.5));

                if (tof_valid)
                {
                    state->tof_tare += state->tof_lpf.last_y / 2;
                }
            }

            break;
        }
        default:
            return false;
    }

    return true;
}

double est_get_level(struct EstimationState* state)
{
    double level_m = state->kf.x_hat_next.cells[0];
    return level_m;
}

