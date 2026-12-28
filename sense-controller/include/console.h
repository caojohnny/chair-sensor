#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/sys/ring_buffer.h>

#include <bluetooth.h>
#include <config.h>
#include <estimation.h>

#define CONSOLE_BUF_LEN (128U)

struct Console {
    const struct device* uart;

    struct ring_buf rx_ring;
    uint8_t rx_ring_buf[CONSOLE_BUF_LEN];
    char line_buf[CONSOLE_BUF_LEN];
    size_t line_len;

    struct Config* cfg;
    struct EstimationState* est_state;

    bool debug_mode_enabled;
};

bool console_init(struct Console* console,
        struct Config* cfg,
        struct EstimationState* est_state,
        const struct device* uart);

bool console_step(struct Console* console);

#endif // CONSOLE_H
