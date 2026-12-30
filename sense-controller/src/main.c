#include <zephyr/logging/log.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/uart.h>

#include <math.h>

#include <accelerometer.h>
#include <bluetooth.h>
#include <config.h>
#include <console.h>
#include <estimation.h>
#include <led.h>
#include <tof.h>

#define ACCEL_ADDR (0x6AU)

#define STANDBY_DURATION_MS (5000U)
#define ALIGN_DURATION_MS (30000U)

#define CYCLE_DURATION_US (10000U)
#define US_PER_S (1000000U)

LOG_MODULE_REGISTER(main);

// Prevent the sensor init from locking up due to stuck SDA
static int early_i2c_recover(void)
{
    const struct device* device_i2c = DEVICE_DT_GET(DT_NODELABEL(i2c0));
    if (!device_is_ready(device_i2c)) {
        return -1;
    }

    return i2c_recover_bus(device_i2c);
}
SYS_INIT(early_i2c_recover, POST_KERNEL, 60);

static void init_filters(struct EstimationState* state)
{
    // TOF LPF
    double tof_b[2] = {0.7548, 0.7548};
    double tof_a[2] = {1, -0.5096};
    filter_init(&state->tof_lpf, tof_b, tof_a); 

    // Accelerometer HPF
    double accel_b[2] = {0.9138, -0.9138};
    double accel_a[2] = {1, 0.8277};
    filter_init(&state->accel_hpf, accel_b, accel_a);

    // Kalman Filter
    double accel_dt = CYCLE_DURATION_US / 1e6;
    struct Matrix2d F = matrix2d_init(1, accel_dt, 0, 1);
    struct Vec2d G = vec2d_init(accel_dt * accel_dt / 2, accel_dt);
    struct Matrix2d P = matrix2d_init(2, 0.0033, 0.0033, 0.8);
    struct Matrix2d Q = matrix2d_init(accel_dt * accel_dt * accel_dt / 3, accel_dt * accel_dt / 2, accel_dt * accel_dt / 2, accel_dt);
    double R = 10;
    struct Vec2d H = vec2d_init(1, 0);
    struct Vec2d initial_value = vec2d_init(0, 0);
    kf_init(&state->kf, F, G, P, Q, R, H, initial_value);
}

int main(void)
{
    // Console initialization
    const struct device *const device_uart = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

    /* uint32_t dtr = 0;
	while (!dtr) {
		uart_line_ctrl_get(device_uart, UART_LINE_CTRL_DTR, &dtr);

		k_sleep(K_MSEC(100));
	} */

    // LED
    const struct gpio_dt_spec led_gpio = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
    struct LedController led;
    bool rc = led_init(&led, &led_gpio);
    if (!rc)
    {
        LOG_ERR("led init");
        return -1;
    }

    // Sensor initialization
    struct AccelerometerSensor accel_sensor;
    const struct device *device_i2c = DEVICE_DT_GET(DT_NODELABEL(i2c0));
    rc = accelerometer_init(&accel_sensor, device_i2c, ACCEL_ADDR);
    if (!rc)
    {
        LOG_ERR("failed to init accelerometer");
        return -1;
    }

    struct TofSensor tof_sensor;
    const struct device *device_tof = DEVICE_DT_GET(DT_NODELABEL(vl53l4cd));
    rc = tof_init(&tof_sensor, device_tof);

    // Estimation
    struct EstimationState est_state;
    est_init(&est_state,
        STANDBY_DURATION_MS,
        ALIGN_DURATION_MS);

    init_filters(&est_state);

    // Bluetooth
    rc = bt_uart_init();
    if (!rc)
    {
        LOG_ERR("bluetooth init");
        return -1;
    }

    // Config
    struct Config config;
    rc = config_init(&config);
    if (!rc)
    {
        LOG_ERR("config init");
        return -1;
    }

    rc = config_read(&config);
    if (!rc)
    {
        LOG_ERR("config read");
        return -1;
    }

    // Console
    struct Console console;
    rc = console_init(&console, &config, &est_state, device_uart);
    if (!rc)
    {
        LOG_ERR("console init");
        return -1;
    }

    enum BtLogicState last_seated_state = BT_STATE_HIGH;
    uint64_t tof_invalid_cycles = 0;

    int64_t next_wake = k_uptime_ticks();
    const int64_t cycle_ticks = k_us_to_ticks_near64(CYCLE_DURATION_US);
    while (true)
    {
        next_wake += cycle_ticks;

        if (est_state.mode == EST_MODE_INIT)
        {
            last_seated_state = BT_STATE_HIGH;

            // Turn LED on to indicate initialization
            led_set_on(&led, true);

            // Reset state on init and re-tares
            bt_send_state(last_seated_state);
        }

        struct Vec3d accel;
        rc = accelerometer_read(&accel_sensor, &accel);
        if (!rc)
        {
            LOG_ERR("failed to read accelerometer");
            return -1;
        }

        double tof;
        bool tof_valid = tof_read(&tof_sensor, &tof);

        rc = est_step(&est_state, accel, tof, tof_valid);
        if (!rc)
        {
            LOG_ERR("est_step failed");
            return -1;
        }

        // Measurement validity rejection
        if (est_state.mode == EST_MODE_RUN && tof_valid)
        {
            double delta_cm = fabs(tof - est_state.tof_tare) * 100;
            if (delta_cm > config.invalid_max_cm)
            {
                tof_valid = false;
            }
        }

        if (!tof_valid)
        {
            tof_invalid_cycles++;
        }
        else
        {
            tof_invalid_cycles = 0;
        }

        uint64_t invalid_duration_us = tof_invalid_cycles * CYCLE_DURATION_US;
        uint64_t retare_threshold_us = config.invalid_retare_s * US_PER_S; 
        if (invalid_duration_us >= retare_threshold_us)
        {
            est_state.mode = EST_MODE_INIT;

            // Reset invalid cycles
            tof_invalid_cycles = 0;

            LOG_INF("retare due to invalid TOF exceeding threshold");
        }

        if (est_state.mode == EST_MODE_RUN)
        {
            // When running, hold LED off
            led_set_on(&led, false);

            double seat_level_cm = est_get_level(&est_state) * 100;

            enum BtLogicState new_seated_state;
            if (seat_level_cm < config.threshold_cm)
            {
                new_seated_state = BT_STATE_LOW;
            }
            else
            {
                new_seated_state = BT_STATE_HIGH;
            }

            if (new_seated_state != last_seated_state)
            {
                bt_send_state(new_seated_state);
            }

            last_seated_state = new_seated_state;
        }

        rc = console_step(&console);
        if (!rc)
        {
            LOG_ERR("console step");
            return -1;
        }

        int64_t remaining = next_wake - k_uptime_ticks();
        if (remaining > 0)
        {
            k_sleep(K_TIMEOUT_ABS_TICKS(next_wake));
        }
    }

    return 0;
}

