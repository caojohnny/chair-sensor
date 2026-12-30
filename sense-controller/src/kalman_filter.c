#include <kalman_filter.h>

void kf_init(struct KalmanFilter2d* kf,
        struct Matrix2d F,
        struct Vec2d G,
        struct Matrix2d P,
        struct Matrix2d Q,
        double R,
        struct Vec2d H,
        struct Vec2d initial_value)
{
    kf->F = F;
    kf->G = G;
    kf->Q = Q;
    kf->R = R;
    kf->H = H;
    kf->initial_value = initial_value;
    kf->P = P;

    kf->x_hat_next = initial_value;
    kf->P_next = P;
}

void kf_predict(struct KalmanFilter2d* kf, double u)
{
    // x_hat_next = F*x_hat_next + G*u
    kf->x_hat_next = vec2d_add(
        matrix2d_column_mul(kf->F, kf->x_hat_next),
        vec2d_scalar_mul(kf->G, u)
    );
    
    // P_next = F*P_next*F' + Q
    kf->P_next = matrix2d_add(
        matrix2d_mat_mul(
            matrix2d_mat_mul(kf->F, kf->P_next),
            matrix2d_transpose(kf->F)
        ),
        kf->Q
    );
}

void kf_correct(struct KalmanFilter2d* kf, double z)
{
    // K_next = P_next*H'/(H*P_next*H' + R)
    struct Vec2d K_next = vec2d_scalar_mul(
        matrix2d_column_mul(kf->P_next, kf->H),
        1 / (vec2d_dot_mul(vec2d_row_mul(kf->H, kf->P_next), kf->H) + kf->R)
    );

    // x_hat_next = x_hat_next + K_next*(z - (H*x_hat_next)) 
    kf->x_hat_next = vec2d_add(
        kf->x_hat_next, 
        vec2d_scalar_mul(K_next, z - vec2d_dot_mul(kf->H, kf->x_hat_next))
    );
    
    // P_next = (I - K_next*H)*P_next
    struct Matrix2d I = matrix2d_init(1, 0, 0, 1);
    kf->P_next = matrix2d_mat_mul(
        matrix2d_add(I, matrix2d_scalar_mul(vec2d_col_row_mul(K_next, kf->H), -1)),
        kf->P_next
    );
}
