#include <zephyr/logging/log.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/uart.h>

#include <math.h>

#include <accelerometer.h>
#include <digital_filter.h>
#include <kalman_filter.h>
#include <tof.h>

LOG_MODULE_REGISTER(main);

#define ACCEL_ADDR (0x6AU)
#define CYCLE_DURATION_US (10000U)
#define CALIBRATION_WAIT_S (5U)

// Prevent the sensor init from locking up due to stuck SDA
static int early_i2c_recover(void)
{
    const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c0));

    if (!device_is_ready(i2c_dev)) {
        return -ENODEV;
    }

    return i2c_recover_bus(i2c_dev);
}
SYS_INIT(early_i2c_recover, POST_KERNEL, 60);

int main(void)
{
    // Console initialization
    const struct device *const dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
	uint32_t dtr = 0;

	while (!dtr) {
		uart_line_ctrl_get(dev, UART_LINE_CTRL_DTR, &dtr);
		k_sleep(K_MSEC(100));
	}

    // Sensor initialization
    struct AccelerometerSensor accel_sensor;
    const struct device *device_i2c = DEVICE_DT_GET(DT_NODELABEL(i2c0));
    bool rc = accelerometer_init(&accel_sensor, device_i2c, ACCEL_ADDR);
    if (!rc)
    {
        LOG_ERR("failed to init accelerometer");
        return -1;
    }

    struct TofSensor tof_sensor;
    const struct device *device_tof = DEVICE_DT_GET(DT_NODELABEL(vl53l4cd));
    rc = tof_init(&tof_sensor, device_tof);

    // Filter initialization
    // TOF LPF
    struct DigitalFilter1 tof_lpf;
    double tof_b[2] = {0.7548, 0.7548};
    double tof_a[2] = {1, -0.5096};
    filter_init(&tof_lpf, tof_b, tof_a); 

    // Accelerometer HPF
    struct DigitalFilter1 accel_hpf;
    double accel_b[2] = {0.9138, -0.9138};
    double accel_a[2] = {1, 0.8277};
    filter_init(&accel_hpf, accel_b, accel_a);

    // Kalman Filter
    struct KalmanFilter2d kf;
    double accel_dt = CYCLE_DURATION_US / 1e6;
    struct Matrix2d F = matrix2d_init(1, accel_dt, 0, 1);
    struct Vec2d G = vec2d_init(accel_dt * accel_dt / 2, accel_dt);
    struct Matrix2d P = matrix2d_init(2, 0.0033, 0.0033, 0.8);
    struct Matrix2d Q = matrix2d_init(accel_dt * accel_dt * accel_dt / 3, accel_dt * accel_dt / 2, accel_dt * accel_dt / 2, accel_dt);
    double R = 10;
    struct Vec2d H = vec2d_init(1, 0);
    struct Vec2d initial_value = vec2d_init(0, 0);
    kf_init(&kf, F, G, P, Q, R, H, initial_value);

    bool has_calibrated = false;
    uint32_t startup_wait_tick = 0U;
    uint32_t cal_acquire_tick = 0U;
    uint32_t cal_done_tick = 0U;
    double down_norm = 0U;
    struct Vec3d down_direction = {0U};
    double tof_cal = 0U;

    while (true)
    {
        uint32_t start = k_uptime_ticks();
        struct Vec3d accel;
        rc = accelerometer_read(&accel_sensor, &accel);
        if (!rc)
        {
            LOG_ERR("failed to read accelerometer");
            return -1;
        }

        double tof;
        rc = tof_read(&tof_sensor, &tof);

        if (!has_calibrated)
        {
            start = k_uptime_ticks();
            if (startup_wait_tick == 0U)
            {
                startup_wait_tick = start + k_sec_to_ticks_floor32(CALIBRATION_WAIT_S);
                cal_acquire_tick = startup_wait_tick + k_sec_to_ticks_floor32(CALIBRATION_WAIT_S);
                cal_done_tick = cal_acquire_tick + k_sec_to_ticks_floor32(CALIBRATION_WAIT_S);
            }

            if (start > startup_wait_tick && start < cal_acquire_tick)
            {
                down_norm = sqrt(accel.x * accel.x + accel.y * accel.y + accel.z * accel.z);
                down_direction = (struct Vec3d) {accel.x / down_norm, accel.y / down_norm, accel.z / down_norm};
                tof_cal = (tof_cal + tof) / 2;
            }

            if (start > cal_acquire_tick && start < cal_done_tick)
            {
                double scale_factor = (accel.x * down_direction.x) + (accel.y * down_direction.y) + (accel.z * down_direction.z);
                accel.x = down_direction.x * scale_factor;
                accel.y = down_direction.y * scale_factor;
                accel.z = down_direction.z * scale_factor;

                double accel_down = sqrt(accel.x * accel.x + accel.y * accel.y + accel.z * accel.z) - down_norm;
                double accel_filtered = filter_update(&accel_hpf, accel_down);
                down_norm += accel_filtered;

                if (rc)
                {
                    double tof_filtered = filter_update(&tof_lpf, tof - tof_cal);
                    tof_cal += tof_filtered;
                }
            }

            if (start > cal_done_tick)
            {
                has_calibrated = true;
            }
        }
        else
        {
            double scale_factor = (accel.x * down_direction.x) + (accel.y * down_direction.y) + (accel.z * down_direction.z);
            accel.x = down_direction.x * scale_factor;
            accel.y = down_direction.y * scale_factor;
            accel.z = down_direction.z * scale_factor;

            double accel_down = sqrt(accel.x * accel.x + accel.y * accel.y + accel.z * accel.z) - down_norm;
            double accel_filtered = filter_update(&accel_hpf, accel_down);
            kf_predict(&kf, accel_filtered);

            if (rc)
            {
                double tof_filtered = filter_update(&tof_lpf, tof - tof_cal);
                kf_correct(&kf, tof_filtered);
            }

            double seat_level_cm = kf.x_hat_next.cells[0] * 100;
            printk("%f\r\n", seat_level_cm);
        }

        int32_t elapsed = k_uptime_ticks() - start;
        int32_t remaining = (int32_t) k_us_to_ticks_floor32(CYCLE_DURATION_US) - elapsed;
        if (remaining > 0)
        {
            k_sleep_ticks(K_TICKS(remaining));
        }
    }

    return 0;
}

