#include <console.h>
#include <stdlib.h>
#include <string.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>

static void handle_help(void)
{
    printk("Commands:\r\n");
    printk("  help            - Show this help\r\n");
    printk("  settotal <val>  - Set seated threshold value\r\n");
    printk("  show            - Print total time\r\n");
    printk("  debug           - Toggle debug\r\n");
}

static void handle_show(const struct Console* console)
{
    printk("total_time (s): %lld\r\n", console->cfg->total_time_s);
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

    if (strncmp(line, "settotal ", 9) == 0)
    {
        char* end_ptr = NULL;
        const char* arg = line + 9;
        long value = strtol(arg, &end_ptr, 10);
        if (arg == end_ptr || *end_ptr != '\0')
        {
            printk("Invalid value\r\n");
            return;
        }

        console->cfg->total_time_s = value;
        config_write(console->cfg);

        printk("Updated total to %lld\r\n", console->cfg->total_time_s);

        return;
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
        uint64_t total_time_s = console->cfg->total_time_s;
        printk("total_time (s): %lld\r\n", total_time_s);
    }

    return true;
}

