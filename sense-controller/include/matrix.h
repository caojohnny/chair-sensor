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

// Vec2d utilities

struct Vec2d vec2d_init(double a, double b);

struct Vec2d vec2d_add(struct Vec2d a, struct Vec2d b);

struct Vec2d vec2d_scalar_mul(struct Vec2d vec, double C);

struct Vec2d vec2d_row_mul(struct Vec2d vec, struct Matrix2d mat);

struct Matrix2d vec2d_col_row_mul(struct Vec2d a, struct Vec2d b);

double vec2d_dot_mul(struct Vec2d a, struct Vec2d b);

// Vec3d utilities

double vec3d_magnitude(struct Vec3d vec);

struct Vec3d vec3d_scalar_mul(struct Vec3d vec, double C);

struct Vec3d vec3d_add(struct Vec3d a, struct Vec3d b);

struct Vec3d vec3d_normalize(struct Vec3d vec);

double vec3d_dot(struct Vec3d a, struct Vec3d b);

struct Vec3d vec3d_projection(struct Vec3d a, struct Vec3d b);

// Matrix utilities

struct Matrix2d matrix2d_init(double a, double b, double c, double d);

struct Matrix2d matrix2d_transpose(struct Matrix2d mat);

struct Matrix2d matrix2d_add(struct Matrix2d a, struct Matrix2d b);

struct Matrix2d matrix2d_scalar_mul(struct Matrix2d mat, double C);

struct Vec2d matrix2d_column_mul(struct Matrix2d mat, struct Vec2d vec);

struct Matrix2d matrix2d_mat_mul(struct Matrix2d a, struct Matrix2d b);

#endif // MATRIX_H

