#include <tof.h>
#include <zephyr/drivers/sensor.h>

#include <zephyr/drivers/sensor/vl53l4cd.h>

#define SENSOR_BUF_LEN (32U)

SENSOR_DT_READ_IODEV(vl53_iodev,
        DT_COMPAT_GET_ANY_STATUS_OKAY(st_vl53l4cd),
        {SENSOR_CHAN_DISTANCE, 0});
RTIO_DEFINE(vl53_rtio, 1, 1);

bool tof_init(struct TofSensor *sensor, const struct device *dev)
{
    if (!device_is_ready(dev)) {
        return false;
    }

    sensor->dev = dev;

    return true;
}

bool tof_read(const struct TofSensor *sensor, double *data_out)
{
    uint8_t buf[SENSOR_BUF_LEN];
    const struct sensor_decoder_api *decoder;
    struct sensor_q31_data q31 = {0};
    uint32_t fit = 0;

    if (sensor_read(&vl53_iodev, &vl53_rtio, buf, SENSOR_BUF_LEN) != 0 ||
        sensor_get_decoder(sensor->dev, &decoder) != 0 ||
        decoder->decode(buf, (struct sensor_chan_spec){SENSOR_CHAN_DISTANCE, 0}, &fit, 1, &q31) <= 0) {
        return false;
    }

    int32_t mm = VL53L4CD_DISTANCE_Q31_TO_MM(q31.readings[0].value);
    *data_out = (double) mm / 1000.0;

    return true;
}
