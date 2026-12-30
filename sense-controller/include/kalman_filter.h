#ifndef KALMAN_FILTER_H
#define KALMAN_FILTER_H

#include <matrix.h>

struct KalmanFilter2d
{
    // Prediction
    struct Matrix2d F;
    struct Vec2d G;
    struct Matrix2d Q;

    // Correction
    double R;
    struct Vec2d H;

    // Init states
    struct Vec2d initial_value;
    struct Matrix2d P;
    
    // State variables
    struct Vec2d x_hat_next;
    struct Matrix2d P_next;
};

void kf_init(struct KalmanFilter2d* kf,
        struct Matrix2d F,
        struct Vec2d G,
        struct Matrix2d P,
        struct Matrix2d Q,
        double R,
        struct Vec2d H,
        struct Vec2d initial_value);

void kf_predict(struct KalmanFilter2d* kf, double u);

void kf_correct(struct KalmanFilter2d* kf, double z);

#endif // KALMAN_FILTER_H
