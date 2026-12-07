#include <stdio.h>

#define N 4

int main()
{
    int A[N][N];
    int B[N][N];
    int C[N][N];

    int i;
    int j;
    int k;

    printf("Matrix multiplication test\n");

    /*
     * P1
     * Generate matrices A and B
     */

    printf("P1: Creating matrices...\n");

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            A[i][j] = i + j + 1;
            B[i][j] = i + j + 1;
        }
    }

    /*
     * P2
     * Matrix multiplication
     *
     * C = A x B
     */

    printf("P2: Multiplying matrices...\n");

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            C[i][j] = 0;

            for (k = 0; k < N; k++)
            {
                C[i][j] =
                    C[i][j] +
                    A[i][k] * B[k][j];
            }
        }
    }

    /*
     * P3
     * Process the resulting matrix
     */

    printf("P3: Processing result...\n");

    int result = 0;

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            result = result + C[i][j];
        }
    }

    printf("P3 result = %d\n", result);

    printf("Done!\n");

    return 0;
}