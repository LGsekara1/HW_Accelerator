//------------------------------VA.1 - Multiplier on softcore--------------------------------------------

//#include <stdio.h>
//
//#define N 4
//
//int main()
//{
//    int A[N][N];
//    int B[N][N];
//    int C[N][N];
//
//    int i;
//    int j;
//    int k;
//
//    printf("Matrix multiplication test\n");
//
//    printf("P1: Creating matrices...\n");
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            A[i][j] = i + j + 1;
//            B[i][j] = i + j + 1;
//        }
//    }
//
//    printf("P2: Multiplying matrices...\n");
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            C[i][j] = 0;
//
//            for (k = 0; k < N; k++)
//            {
//                C[i][j] =
//                    C[i][j] +
//                    A[i][k] * B[k][j];
//            }
//        }
//    }
//
//    printf("P3: Processing result...\n");
//
//    int result = 0;
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            result = result + C[i][j];
//        }
//    }
//
//    printf("P3 result = %d\n", result);
//
//    printf("Done!\n");
//
//    return 0;
//}

//------------------------------VA.2 - Multiplier on softcore profiled--------------------------------------------

#include <stdio.h>
#include "sys/alt_timestamp.h"

#define N 4



int main()
{
    int A[N][N];
    int B[N][N];
    int C[N][N];

    int i;
    int j;
    int k;




    alt_timestamp_type start;
	alt_timestamp_type end;

	alt_timestamp_type p1_cycles;
	alt_timestamp_type p2_cycles;
	alt_timestamp_type p3_cycles;

    int result = 0;

    printf("\n");
    printf("==============================\n");
    printf(" VERSION A - SOFTWARE ONLY\n");
    printf("==============================\n");


    /*
     * P1
     */
    alt_timestamp_start();
    printf("P1 starting ... \n");

//    start = read_cycles();
    start = alt_timestamp();
    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            A[i][j] = i + j + 1;
            B[i][j] = i + j + 1;
        }
    }

//    end = read_cycles();
    end = alt_timestamp();
    p1_cycles = end - start;

    printf("P1 ending...\n");
//    printf("P1 cycles = %llu\n",p1_cycles);


    /*
     * P2
     * Software matrix multiplication
     */

    alt_timestamp_start();
    printf("P2 starting ... \n");

    //start = read_cycles();
    start = alt_timestamp();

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

    end = alt_timestamp();
//
    p2_cycles = end - start;
    printf("P2 ending...\n");
//    printf("P2 cycles = %l\n",p2_cycles);

    /*
     * P3
     */
    alt_timestamp_start();
    printf("P3 starting ... \n");

    start = alt_timestamp();

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            printf("%6d ", C[i][j]);
        }
        printf("\n");
    }

    end = alt_timestamp();

    p3_cycles = end - start;
    printf("P3 ending...\n");
//    printf("P3 cycles = %l\n",p3_cycles);

    /*
     * Print results
     */

    printf("\n");
    printf("P1 cycles = %llu\n", p1_cycles);
    printf("P2 cycles = %llu\n", p2_cycles);
    printf("P3 cycles = %llu\n", p3_cycles);

    printf("\n");

    printf("Total cycles = %llu\n",
           p1_cycles +
           p2_cycles +
           p3_cycles);

    printf("\n");

    printf("P3 result = %d\n", result);

    printf("\n");
    printf("==============================\n");

    return 0;
}

