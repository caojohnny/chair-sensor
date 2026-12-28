#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/storage/flash_map.h>

struct Config {
    uint64_t total_time_s;

    const struct flash_area* flash;
};

bool config_init(struct Config* cfg);

bool config_read(struct Config* cfg);

bool config_write(struct Config* cfg);

#endif // CONFIG_H

