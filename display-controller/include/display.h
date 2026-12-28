#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

struct DisplayController
{
    const struct device* hours_dev;
    const struct device* mmss_dev;
};

bool display_init(struct DisplayController* disp,
        const struct device* hours_dev,
        const struct device* mmss_dev);

bool display_step(struct DisplayController* disp,
        uint64_t total_time_s);

#endif // DISPLAY_H

