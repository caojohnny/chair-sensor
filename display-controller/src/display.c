#include <display.h>

#include <zephyr/device.h>
#include <zephyr/drivers/led.h>

#define SECONDS_PER_MINUTE (60U)
#define MINUTES_PER_HOUR (60U)
#define SECONDS_PER_HOUR (SECONDS_PER_MINUTE * MINUTES_PER_HOUR)

#define DIGITS_PER_MODULE (4U)

// 7 segment display
#define BITS_PER_DIGIT (7U)

#define COLON_LED_INDEX 17

// Number to 7-segment digit bitmask
static const uint8_t value_to_bits[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

// Base LED indices. Displayed index[3] index[2] ... index[0]
static const uint8_t digit_base_led_indices[4] = {32, 24, 8, 0};

struct Hms
{
    uint16_t hours;
    uint16_t minutes;
    uint16_t seconds;
};

bool display_init(struct DisplayController* disp,
        const struct device* hours_dev,
        const struct device* mmss_dev)
{
    if (!device_is_ready(hours_dev)) {
        return false;
    }

    if (!device_is_ready(mmss_dev)) {
        return false;
    }

    disp->hours_dev = hours_dev;
    disp->mmss_dev = mmss_dev;

    return true;
}

static struct Hms seconds_to_hms(uint64_t seconds)
{
    uint16_t h = seconds / SECONDS_PER_HOUR;
    uint16_t m = (seconds % SECONDS_PER_HOUR) / SECONDS_PER_MINUTE;
    uint16_t s = (seconds % SECONDS_PER_HOUR) % SECONDS_PER_MINUTE;

    return (struct Hms) {
        .hours = h,
        .minutes = m,
        .seconds = s 
    };
}

// Display in this manner: out[n-1] ... out[2] out[1] out[0]
static void populate_digits(uint16_t* out, uint16_t n_digits, uint16_t value)
{
    uint16_t place = 1;

    for (uint16_t i = 1; i <= n_digits; ++i)
    {
        uint16_t digit = (value % (place * 10)) / place;

        uint16_t digit_index = i - 1;
        out[digit_index] = digit;

        place *= 10;
    }
}

bool set_digit(const struct device* dev, uint8_t digit_pos, uint8_t digit_value)
{
    uint32_t base_led_index = digit_base_led_indices[digit_pos];
    uint8_t digit_bits = value_to_bits[digit_value];

    for (uint8_t i = 0; i < BITS_PER_DIGIT; ++i)
    {
        int rc;
        if (digit_bits & BIT(i))
        {
            rc = led_on(dev, base_led_index + i);
        }
        else
        {
            rc = led_off(dev, base_led_index + i);
        }

        if (rc) {
            return false;
        }
    }

    return true;
}

bool set_digits(const struct device* dev, uint16_t digits[DIGITS_PER_MODULE])
{
    for (uint16_t i = 0; i < DIGITS_PER_MODULE; ++i)
    {
        if (!set_digit(dev, i, digits[i]))
        {
            return false;
        }
    }

    return true;
}

bool display_step(struct DisplayController* disp,
        uint64_t total_time_s)
{
    struct Hms hms = seconds_to_hms(total_time_s);

    // Hours
    uint16_t hours_digits[DIGITS_PER_MODULE]; 
    populate_digits(hours_digits, 4, hms.hours);
    bool rc = set_digits(disp->hours_dev, hours_digits);
    if (!rc)
    {
        return false;
    }

    // Minutes/seconds
    uint16_t mmss_digits[DIGITS_PER_MODULE];
    populate_digits(mmss_digits + 2, 2, hms.minutes);
    populate_digits(mmss_digits, 2, hms.seconds);
    rc = set_digits(disp->mmss_dev, mmss_digits);
    if (!rc)
    {
        return false;
    }

    // Enable colon
    if (led_on(disp->mmss_dev, COLON_LED_INDEX))
    {
        return false;
    }

    return true;
}
