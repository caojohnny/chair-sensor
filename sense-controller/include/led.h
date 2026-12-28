#ifndef LED_H
#define LED_H

#include <zephyr/drivers/gpio.h>

struct LedController
{
    const struct gpio_dt_spec* gpio;
};

bool led_init(struct LedController* controller, const struct gpio_dt_spec* gpio);

bool led_set_on(struct LedController* controller, bool on);

#endif // LED_H

