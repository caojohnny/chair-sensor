#ifndef ACCELEROMETER_H
#define ACCELEROMETER_H

#include <stdbool.h>
#include <stdint.h>

#include <zephyr/device.h>

#include <matrix.h>

struct AccelerometerSensor
{
    uint8_t dev_addr;
    const struct device* dev;
};

bool accelerometer_init(struct AccelerometerSensor* sensor, const struct device* dev, uint8_t dev_addr);

bool accelerometer_read(const struct AccelerometerSensor* sensor, struct Vec3d* data_out);

#endif // ACCELEROMETER_H

