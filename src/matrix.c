#include <matrix.h>

// Vector utilities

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
