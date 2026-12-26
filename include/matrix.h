#ifndef MATRIX_H
#define MATRIX_H

struct Vec2d
{
    double cells[2];
};

struct Vec3d
{
    double x;
    double y;
    double z;
};

struct Matrix2d
{
    double cells[2][2];
};

// Vector utilities

struct Vec2d vec2d_init(double a, double b);

struct Vec2d vec2d_add(struct Vec2d a, struct Vec2d b);

struct Vec2d vec2d_scalar_mul(struct Vec2d vec, double C);

struct Vec2d vec2d_row_mul(struct Vec2d vec, struct Matrix2d mat);

struct Matrix2d vec2d_col_row_mul(struct Vec2d a, struct Vec2d b);

double vec2d_dot_mul(struct Vec2d a, struct Vec2d b);

// Matrix utilities

struct Matrix2d matrix2d_init(double a, double b, double c, double d);

struct Matrix2d matrix2d_transpose(struct Matrix2d mat);

struct Matrix2d matrix2d_add(struct Matrix2d a, struct Matrix2d b);

struct Matrix2d matrix2d_scalar_mul(struct Matrix2d mat, double C);

struct Vec2d matrix2d_column_mul(struct Matrix2d mat, struct Vec2d vec);

struct Matrix2d matrix2d_mat_mul(struct Matrix2d a, struct Matrix2d b);

#endif // MATRIX_H

