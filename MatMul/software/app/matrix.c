#include "matrix.h"

void P1(matrix_t A[N][N], matrix_t B[N][N])
{
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            A[i][j] = i + j + 1;
            B[i][j] = (2 * i) + j + 1;
        }
    }
}

void P2_software(
    matrix_t A[N][N],
    matrix_t B[N][N],
    matrix_t C[N][N])
{
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            C[i][j] = 0;

            for (int k = 0; k < N; k++)
            {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

int32_t P3(matrix_t C[N][N])
{
    int32_t result = 0;

    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            result += C[i][j];
        }
    }

    return result;
}

int compare_matrices(
    matrix_t A[N][N],
    matrix_t B[N][N])
{
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            if (A[i][j] != B[i][j])
                return 0;
        }
    }

    return 1;
}