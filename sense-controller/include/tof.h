#ifndef TOF_H
#define TOF_H

#include <stdbool.h>

#include <zephyr/device.h>

struct TofSensor
{
    const struct device* dev;
};

bool tof_init(struct TofSensor* sensor, const struct device* dev);

bool tof_read(const struct TofSensor* sensor, double* data_out);

#endif // TOF_H

