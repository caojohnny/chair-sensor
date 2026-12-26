#ifndef DIGITAL_FILTER_H
#define DIGITAL_FILTER_H

struct DigitalFilter1
{
    // Filter coefficients
    double b[2];
    double a[2];

    // Filter state
    double last_x;
    double last_y;
};

void filter_init(struct DigitalFilter1* filter, double b[2], double a[2]);

double filter_update(struct DigitalFilter1* filter, double x);

#endif // DIGITAL_FILTER_H

