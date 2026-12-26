#include <digital_filter.h>

void filter_init(struct DigitalFilter1* filter, double b[2], double a[2])
{
    filter->b[0] = b[0];
    filter->b[1] = b[1];
    filter->a[0] = a[0];
    filter->a[1] = a[1];
    filter->last_x = 0;
    filter->last_y = 0; 
}

double filter_update(struct DigitalFilter1* filter, double x)
{
    double y = (filter->b[0] * x + filter->b[1] * filter->last_x + filter->a[1] * filter->last_y) / filter->a[0];
    filter->last_x = x;
    filter->last_y = y;

    return y;
}

