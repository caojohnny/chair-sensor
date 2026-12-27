#include <matrix.h>

#include <math.h>

// Vec2d utilities

struct Vec2d vec2d_init(double a, double b)
{
    return (struct Vec2d) {
        .cells = {a, b}
    };
}

struct Vec2d vec2d_add(struct Vec2d a, struct Vec2d b)
{
    return (struct Vec2d) {
        .cells = {a.cells[0] + b.cells[0], a.cells[1] + b.cells[1]}
    };
}

struct Vec2d vec2d_scalar_mul(struct Vec2d vec, double C)
{
    return (struct Vec2d) {
        .cells = {C * vec.cells[0], C * vec.cells[1]}
    };
}

struct Vec2d vec2d_row_mul(struct Vec2d vec, struct Matrix2d mat)
{
    return (struct Vec2d) {
        .cells = {
            vec.cells[0] * mat.cells[0][0] + vec.cells[1] * mat.cells[1][0],
            vec.cells[0] * mat.cells[0][1] + vec.cells[1] * mat.cells[1][1],
        }
    };
}

struct Matrix2d vec2d_col_row_mul(struct Vec2d a, struct Vec2d b)
{
    return (struct Matrix2d) {
        .cells = {
            {a.cells[0] * b.cells[0], a.cells[0] * b.cells[1]},
            {a.cells[1] * b.cells[0], a.cells[1] * b.cells[1]},
        }
    };
}

double vec2d_dot_mul(struct Vec2d a, struct Vec2d b)
{
    return a.cells[0] * b.cells[0] + a.cells[1] * b.cells[1];
}

// Vec3d utilities

double vec3d_magnitude(struct Vec3d vec)
{
    return sqrt(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z);
}

struct Vec3d vec3d_scalar_mul(struct Vec3d vec, double C)
{
    return (struct Vec3d) {
        .x = C * vec.x,
        .y = C * vec.y,
        .z = C * vec.z
    };
}

struct Vec3d vec3d_add(struct Vec3d a, struct Vec3d b)
{
    return (struct Vec3d) {
        .x = a.x + b.x,
        .y = a.y + b.y,
        .z = a.z + b.z
    };
}

struct Vec3d vec3d_normalize(struct Vec3d vec)
{
    return vec3d_scalar_mul(vec, 1 / vec3d_magnitude(vec));
}

double vec3d_dot(struct Vec3d a, struct Vec3d b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

struct Vec3d vec3d_projection(struct Vec3d a, struct Vec3d b)
{
    double scale_factor = vec3d_dot(a, b) / vec3d_magnitude(b);
    struct Vec3d direction = vec3d_normalize(b);

    return vec3d_scalar_mul(direction, scale_factor);
}

// Matrix utilities

struct Matrix2d matrix2d_init(double a, double b, double c, double d)
{
    return (struct Matrix2d) {
        .cells = {{a, b}, {c, d}}
    };
}

struct Matrix2d matrix2d_transpose(struct Matrix2d mat)
{
    return (struct Matrix2d) {
        .cells = {
            {mat.cells[0][0], mat.cells[1][0]},
            {mat.cells[0][1], mat.cells[1][1]}
        }
    };
}

struct Matrix2d matrix2d_add(struct Matrix2d a, struct Matrix2d b)
{
    return (struct Matrix2d) {
        .cells = {
            {a.cells[0][0] + b.cells[0][0], a.cells[0][1] + b.cells[0][1]},
            {a.cells[1][0] + b.cells[1][0], a.cells[1][1] + b.cells[1][1]},
        }
    };
}

struct Matrix2d matrix2d_scalar_mul(struct Matrix2d mat, double C)
{
    return (struct Matrix2d) {
        .cells = {
            {C * mat.cells[0][0], C * mat.cells[0][1]},
            {C * mat.cells[1][0], C * mat.cells[1][1]},
        }
    };
}

struct Vec2d matrix2d_column_mul(struct Matrix2d mat, struct Vec2d vec)
{
    return (struct Vec2d) {
        .cells = {
            (mat.cells[0][0] * vec.cells[0]) + (mat.cells[0][1] * vec.cells[1]),
            (mat.cells[1][0] * vec.cells[0]) + (mat.cells[1][1] * vec.cells[1]),
        }
    };
}

struct Matrix2d matrix2d_mat_mul(struct Matrix2d a, struct Matrix2d b)
{
    struct Vec2d b_col_1 = vec2d_init(b.cells[0][0], b.cells[1][0]);
    struct Vec2d b_col_2 = vec2d_init(b.cells[0][1], b.cells[1][1]);

    struct Vec2d c_col_1 = matrix2d_column_mul(a, b_col_1);
    struct Vec2d c_col_2 = matrix2d_column_mul(a, b_col_2);

    return (struct Matrix2d) {
        .cells = {
            {c_col_1.cells[0], c_col_2.cells[0]},
            {c_col_1.cells[1], c_col_2.cells[1]}
        }
    };
}
