#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

struct DisplayController
{
};

bool display_init(struct DisplayController* disp);

bool display_step(struct DisplayController* disp,
        uint64_t total_time_s);

#endif // DISPLAY_H

