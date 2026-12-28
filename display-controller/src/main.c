#include <zephyr/logging/log.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/uart.h>

#include <math.h>

#include <bluetooth.h>
#include <config.h>
#include <console.h>
#include <display.h>
#include <led.h>

#define CYCLE_DURATION_US (1000000U)
#define FLASH_WRITE_INTERVAL_S (60U)

LOG_MODULE_REGISTER(main);

// Recover any stuck SDA lines on boot
static int early_i2c_recover(void)
{
    const struct device* device_i2c = DEVICE_DT_GET(DT_NODELABEL(i2c0));
    if (!device_is_ready(device_i2c)) {
        return -1;
    }

    return i2c_recover_bus(device_i2c);
}
SYS_INIT(early_i2c_recover, POST_KERNEL, 60);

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
    rc = console_init(&console, &config, device_uart);
    if (!rc)
    {
        LOG_ERR("console init");
        return -1;
    }

    // Display
    const struct device *hours_display = DEVICE_DT_GET(DT_NODELABEL(hours_display));
    const struct device *mmss_display = DEVICE_DT_GET(DT_NODELABEL(mmss_display));

    struct DisplayController disp;
    rc = display_init(&disp, hours_display, mmss_display);
    if (!rc)
    {
        LOG_ERR("display init");
        return -1;
    }

    int64_t next_wake = k_uptime_ticks();
    const int64_t cycle_ticks = k_us_to_ticks_near64(CYCLE_DURATION_US);
    while (true)
    {
        next_wake += cycle_ticks;

        enum BtLogicState current_state = bt_get_last_state();
        if (current_state == BT_STATE_LOW)
        {
            led_set_on(&led, true);
            config.total_time_s++;

            // Periodically save the total time
            if ((config.total_time_s % FLASH_WRITE_INTERVAL_S) == 0)
            {
                rc = config_write(&config);
                if (!rc)
                {
                    LOG_ERR("display step");
                }
            }
        }
        else
        {
            led_set_on(&led, false);
        }

        rc = display_step(&disp, config.total_time_s);
        if (!rc)
        {
            LOG_ERR("display step");
        }

        rc = console_step(&console);
        if (!rc)
        {
            LOG_ERR("console step");
            return -1;
        }

        int64_t now = k_uptime_ticks();
        int64_t remaining = next_wake - now;
        if (remaining > 0)
        {
            k_sleep(K_TIMEOUT_ABS_TICKS(next_wake));
        }
    }

    return 0;
}

