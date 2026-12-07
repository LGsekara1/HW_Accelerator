#ifndef MATRIX_H
#define MATRIX_H

#include <stdint.h>

#define N 4

typedef int32_t matrix_t;

void P1(matrix_t A[N][N], matrix_t B[N][N]);

void P2_software(
    matrix_t A[N][N],
    matrix_t B[N][N],
    matrix_t C[N][N]
);

int32_t P3(matrix_t C[N][N]);

int compare_matrices(
    matrix_t A[N][N],
    matrix_t B[N][N]
);

#endif