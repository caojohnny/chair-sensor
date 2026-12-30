#include <console.h>
#include <stdlib.h>
#include <string.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>

static void handle_help(void)
{
    printk("Commands:\r\n");
    printk("  help             - Show this help\r\n");
    printk("  setthresh <val>  - Set seated threshold value\r\n");
    printk("  setvalid <val>   - Set valid delta\r\n");
    printk("  setinvtime <val> - Set invalid time before retare\r\n");
    printk("  tare             - Tare\r\n");
    printk("  show             - Print threshold and current state\r\n");
    printk("  debug            - Toggle debug mode\r\n");
}

static void handle_show(const struct Console* console)
{
    printk("threshold (cm): %.8f\r\n", console->cfg->threshold_cm);
    printk("invalid_max (cm): %.8f\r\n", console->cfg->invalid_max_cm);
    printk("invalid_retare (s): %d\r\n", console->cfg->invalid_retare_s);

    printk("est mode: %d\r\n", (int) console->est_state->mode);

    printk("g_magnitude: %.8f\r\n", console->est_state->g_magnitude);
    printk("g: %.8f %.8f %.8f\r\n",
            console->est_state->g.x,
            console->est_state->g.y,
            console->est_state->g.z);
    printk("tof_tare: %.8f\r\n", console->est_state->tof_tare);

    printk("accel: %.8f %.8f\r\n", console->est_state->accel_hpf.last_x,
            console->est_state->accel_hpf.last_y);
    printk("tof: %.8f %.8f\r\n", console->est_state->tof_lpf.last_x,
            console->est_state->tof_lpf.last_y);
    printk("KF: %.8f %.8f\r\n", console->est_state->kf.x_hat_next.cells[0],
            console->est_state->kf.x_hat_next.cells[1]);
}

static void handle_command(struct Console* console, char* line)
{
    if (strcmp(line, "help") == 0)
    {
        handle_help();
        return;
    }

    if (strcmp(line, "show") == 0)
    {
        handle_show(console);
        return;
    }

    if (strncmp(line, "setthresh ", 10) == 0)
    {
        char* end_ptr = NULL;
        const char* arg = line + 10;
        double value = strtod(arg, &end_ptr);
        if (arg == end_ptr || *end_ptr != '\0')
        {
            printk("Invalid threshold value\r\n");
            return;
        }

        console->cfg->threshold_cm = value;
        config_write(console->cfg);

        printk("Updated threshold to %.2f\r\n", console->cfg->threshold_cm);

        return;
    }

    if (strncmp(line, "setvalid ", 9) == 0)
    {
        char* end_ptr = NULL;
        const char* arg = line + 9;
        double value = strtod(arg, &end_ptr);
        if (arg == end_ptr || *end_ptr != '\0')
        {
            printk("Invalid value\r\n");
            return;
        }

        console->cfg->invalid_max_cm = value;
        config_write(console->cfg);

        printk("Updated invalid_max_cm to %.2f\r\n", console->cfg->invalid_max_cm);

        return;
    }

    if (strncmp(line, "setinvtime ", 11) == 0)
    {
        char* end_ptr = NULL;
        const char* arg = line + 11;
        long value = strtol(arg, &end_ptr, 10);
        if (arg == end_ptr || *end_ptr != '\0')
        {
            printk("Invalid value\r\n");
            return;
        }

        console->cfg->invalid_retare_s = (int) value;
        config_write(console->cfg);

        printk("Updated invalid_retare_s to %d\r\n", console->cfg->invalid_retare_s);

        return;
    }

    if (strcmp(line, "tare") == 0)
    {
        console->est_state->mode = EST_MODE_INIT;
    }

    if (strcmp(line, "debug") == 0)
    {
        console->debug_mode_enabled = !console->debug_mode_enabled;
        return;
    }

    printk("Unknown command: %s\r\n", line);
}

bool console_init(struct Console* console,
        struct Config* cfg, 
        struct EstimationState* est_state, 
        const struct device* uart)
{
    if (!device_is_ready(uart))
    {
        return false;
    }

    console->uart = uart;

    console->line_len = 0U;
    ring_buf_init(&console->rx_ring, sizeof(console->rx_ring_buf), console->rx_ring_buf);

    console->cfg = cfg;
    console->est_state = est_state;

    console->debug_mode_enabled = false;

    return true;
}

bool console_step(struct Console* console)
{
    if (console == NULL || console->uart == NULL)
    {
        return false;
    }

    uint8_t byte = 0U;
    while (uart_poll_in(console->uart, &byte) == 0)
    {
        ring_buf_put(&console->rx_ring, &byte, 1U);
    }

    while (ring_buf_get(&console->rx_ring, &byte, 1U) > 0)
    {
        if (byte == '\r' || byte == '\n')
        {
            if (console->line_len > 0U)
            {
                console->line_buf[console->line_len] = '\0';
                handle_command(console, console->line_buf);
                console->line_len = 0U;
                return true;
            }
            continue;
        }

        if (console->line_len < (CONSOLE_BUF_LEN - 1U))
        {
            console->line_buf[console->line_len++] = (char) byte;
        }
        else
        {
            console->line_len = 0U;
        }
    }

    if (console->debug_mode_enabled)
    {
        double seat_level_cm = est_get_level(console->est_state) * 100;
        printk("%.4f\r\n", seat_level_cm);
    }

    return true;
}

