#include <accelerometer.h>

#include <zephyr/drivers/i2c.h>

#define CTRL1_XL_REG (0x10)
#define ACCEL_REG_START (0x28U)
#define ACCEL_READING_LEN (6U)

#define XFER_FUNCTION (0.061 * 1e-3 * 9.81)

bool accelerometer_init(struct AccelerometerSensor* sensor, const struct device* dev, uint8_t dev_addr)
{
    if (!device_is_ready(dev)) {
        return false;
    }

    sensor->dev_addr = dev_addr;
    sensor->dev = dev;

    uint8_t ctrl1_xl =
        (0x7 << 5) |
        (0x0 << 2) |
        (0x0 << 1) |
        (0x0 << 0);
    int rc = i2c_reg_write_byte(dev, dev_addr, CTRL1_XL_REG, ctrl1_xl);

    return rc == 0;
}

static double reg_to_accel(uint8_t low, uint8_t high)
{
    uint16_t value = (((uint16_t) high) << 8) | low;
    double accel = ((int16_t) value) * XFER_FUNCTION;
    
    return accel;
}

bool accelerometer_read(const struct AccelerometerSensor* sensor, struct Vec3d* data_out)
{
    uint8_t buffer[ACCEL_READING_LEN] = {};
    int rc = i2c_burst_read(sensor->dev, sensor->dev_addr, ACCEL_REG_START, buffer, ACCEL_READING_LEN);
    if (rc != 0)
    {
        return false;
    }

    data_out->x = reg_to_accel(buffer[0], buffer[1]);
    data_out->y = reg_to_accel(buffer[2], buffer[3]);
    data_out->z = reg_to_accel(buffer[4], buffer[5]);

    return true; 
}
