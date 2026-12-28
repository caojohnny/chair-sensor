#include <led.h>

bool led_init(struct LedController* controller, const struct gpio_dt_spec* gpio)
{
    if (!gpio_is_ready_dt(gpio)) {
		return false;
	}

	int rc = gpio_pin_configure_dt(gpio, GPIO_OUTPUT);
	if (rc) {
		return false;
	}

    controller->gpio = gpio;

    return true;
}

bool led_set_on(struct LedController* controller, bool on)
{
    int value;
    if (on)
    {
        value = 1;
    }
    else
    {
        value = 0;
    }

    return gpio_pin_set_dt(controller->gpio, value) == 0;
}
