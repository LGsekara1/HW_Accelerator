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

    int i, j, k;
    int checksum = 0;

    alt_timestamp_type start;
    alt_timestamp_type end;

    alt_timestamp_type p1_cycles;
    alt_timestamp_type p2_cycles;
    alt_timestamp_type p3_cycles;

    /* Start timestamp timer ONCE */
    alt_timestamp_start();

    printf("\n");
    printf("========================================\n");
    printf(" VERSION A - SOFTWARE BENCHMARK\n");
    printf("========================================\n");

    /* =========================================================
     * P1 - Generate matrices
     * ========================================================= */

    start = alt_timestamp();

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            A[i][j] = i + j + 1;
            B[i][j] = i + j + 1;
        }
    }

    end = alt_timestamp();

    p1_cycles = end - start;


    /* =========================================================
     * P2 - Software matrix multiplication
     * ========================================================= */

    start = alt_timestamp();

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            C[i][j] = 0;

            for (k = 0; k < N; k++)
            {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }

    end = alt_timestamp();

    p2_cycles = end - start;


    /* =========================================================
     * P3 - Consume result
     *
     * IMPORTANT:
     * No printf() inside the timed region.
     * ========================================================= */

    start = alt_timestamp();

    checksum = 0;

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            checksum += C[i][j];
        }
    }

    end = alt_timestamp();

    p3_cycles = end - start;


    /* =========================================================
     * Print result OUTSIDE timing regions
     * ========================================================= */

    printf("\nMatrix C:\n");

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < N; j++)
        {
            printf("%6d ", C[i][j]);
        }

        printf("\n");
    }

    printf("\nChecksum = %d\n", checksum);

    printf("\n");
    printf("P1 - Generate matrices : %llu cycles\n", p1_cycles);
    printf("P2 - Software multiply  : %llu cycles\n", p2_cycles);
    printf("P3 - Consume result     : %llu cycles\n", p3_cycles);

    printf("----------------------------------------\n");

    printf("Total                  : %llu cycles\n",
           p1_cycles + p2_cycles + p3_cycles);

    printf("========================================\n");

    return 0;
}






//----------------------------- VB.1 - NiosV-Avalon-FPGA interface test----------------------------------------------

// #include <stdio.h>
// #include "system.h"
// #include "io.h"

// int main()
// {
//     unsigned int A;
//     unsigned int B;
//     unsigned int result;



//     unsigned int read_A;
//     unsigned int read_B;

//     A = 25;
//     B = 17;

//     printf("\n");
//     printf("=============================\n");
//     printf(" Nios V -> FPGA Test\n");
//     printf("=============================\n");

//     printf("Writing A = %u\n", A);
//     printf("Writing B = %u\n", B);

//     /*
//      * Write A to register 0
//      */
//     IOWR_32DIRECT(CUSTOMIP_0_BASE,0x00,A);

//     /*
//      * Write B to register 1
//      */
//     IOWR_32DIRECT(CUSTOMIP_0_BASE,0x04,B);

//     /*
//      * Read result from register 0,1 and 2
//      */

//     read_A = IORD_32DIRECT(CUSTOMIP_0_BASE, 0x00);
//     read_B = IORD_32DIRECT(CUSTOMIP_0_BASE, 0x04);
//     result = IORD_32DIRECT(CUSTOMIP_0_BASE,0x08);

//     printf("\n");
//     printf("Result read from FPGA = %u\n", result);

//     printf("A readback = %u\n", read_A);
// 	printf("B readback = %u\n", read_B);
// 	printf("Result     = %u\n", result);

//     if (result == A + B)
//     {
//         printf("TEST PASSED\n");
//     }
//     else
//     {
//         printf("TEST FAILED\n");
//     }

//     printf("=============================\n");





//     return 0;
// }


// ---------------------V B.2 Matrix accelerator via softcore processor--------------------------------------------------------

// #include <stdio.h>
// #include "system.h"
// #include "io.h"

// #define CONTROL_OFFSET 0x000
// #define STATUS_OFFSET  0x004

// #define A_OFFSET       0x008
// #define B_OFFSET       0x048
// #define C_OFFSET       0x088


// int main()
// {
//     int A[4][4] = {
//         { 1,  2,  3,  4 },
//         { 5,  6,  7,  8 },
//         { 9, 10, 11, 12 },
//         {13, 14, 15, 16}
//     };

//     int B[4][4] = {
//         {16, 15, 14, 13},
//         {12, 11, 10,  9},
//         { 8,  7,  6,  5},
//         { 4,  3,  2,  1}
//     };

//     int C[4][4];

//     int i, j;
//     int errors = 0;

//     printf("\n");
//     printf("=============================\n");
//     printf(" Matrix Accelerator B1 Test\n");
//     printf("=============================\n");

//     printf("BASE = 0x%08X\n", CUSTOMIP_0_BASE);


//     // =========================================================
//     // Write A
//     // =========================================================

//     printf("\nWriting matrix A...\n");

//     for (i = 0; i < 4; i++)
//     {
//         for (j = 0; j < 4; j++)
//         {
//             IOWR_32DIRECT(
//             		CUSTOMIP_0_BASE,
//                 A_OFFSET + (i * 4 + j) * 4,
//                 A[i][j]
//             );
//         }
//     }


//     // =========================================================
//     // Write B
//     // =========================================================

//     printf("Writing matrix B...\n");

//     for (i = 0; i < 4; i++)
//     {
//         for (j = 0; j < 4; j++)
//         {
//             IOWR_32DIRECT(
//             		CUSTOMIP_0_BASE,
//                 B_OFFSET + (i * 4 + j) * 4,
//                 B[i][j]
//             );
//         }
//     }


//     // =========================================================
//     // Read A back
//     // =========================================================

//     printf("\nReading A back from FPGA:\n");

//     for (i = 0; i < 4; i++)
//     {
//         for (j = 0; j < 4; j++)
//         {
//             int value;

//             value = IORD_32DIRECT(
//             		CUSTOMIP_0_BASE,
//                 A_OFFSET + (i * 4 + j) * 4
//             );

//             printf("%4d ", value);

//             if (value != A[i][j])
//                 errors++;
//         }

//         printf("\n");
//     }


//     // =========================================================
//     // Read B back
//     // =========================================================

//     printf("\nReading B back from FPGA:\n");

//     for (i = 0; i < 4; i++)
//     {
//         for (j = 0; j < 4; j++)
//         {
//             int value;

//             value = IORD_32DIRECT(
//             		CUSTOMIP_0_BASE,
//                 B_OFFSET + (i * 4 + j) * 4
//             );

//             printf("%4d ", value);

//             if (value != B[i][j])
//                 errors++;
//         }

//         printf("\n");
//     }


//     // =========================================================
//     // Write known values to C
//     // =========================================================

//     printf("\nWriting test values to C...\n");

//     for (i = 0; i < 4; i++)
//     {
//         for (j = 0; j < 4; j++)
//         {
//             IOWR_32DIRECT(
//             		CUSTOMIP_0_BASE,
//                 C_OFFSET + (i * 4 + j) * 4,
//                 100 + (i * 4 + j)
//             );
//         }
//     }


//     // =========================================================
//     // Read C back
//     // =========================================================

//     printf("\nReading C back from FPGA:\n");

//     for (i = 0; i < 4; i++)
//     {
//         for (j = 0; j < 4; j++)
//         {
//             C[i][j] = IORD_32DIRECT(
//             		CUSTOMIP_0_BASE,
//                 C_OFFSET + (i * 4 + j) * 4
//             );

//             printf("%4d ", C[i][j]);
//         }

//         printf("\n");
//     }


//     // =========================================================
//     // Test START register
//     // =========================================================

//     printf("\nTesting CONTROL register...\n");

//     IOWR_32DIRECT(
//     		CUSTOMIP_0_BASE,
//         CONTROL_OFFSET,
//         1
//     );

//     printf("CONTROL = %d\n",
//            IORD_32DIRECT(
//         		   CUSTOMIP_0_BASE,
//                CONTROL_OFFSET
//            ));


//     // =========================================================
//     // Test STATUS
//     // =========================================================

//     printf("STATUS  = %d\n",
//            IORD_32DIRECT(
//         		   CUSTOMIP_0_BASE,
//                STATUS_OFFSET
//            ));


//     // =========================================================
//     // Final result
//     // =========================================================

//     printf("\n");

//     if (errors == 0)
//         printf("B1 TEST PASSED\n");
//     else
//         printf("B1 TEST FAILED: %d errors\n", errors);

//     printf("=============================\n");

//     return 0;
// }


//------------------------------------VB.3 Matrix multiplier niosv-fpga-------------------------------
//
//
//#include <stdio.h>
//#include "system.h"
//#include "io.h"
//#include "sys/alt_timestamp.h"
//
//#define CONTROL_OFFSET 0x000
//#define STATUS_OFFSET  0x004
//
//#define A_OFFSET       0x008
//#define B_OFFSET       0x048
//#define C_OFFSET       0x088
//
//
//int main()
//{
//	int A[4][4] = {
//	        { 1,  2,  3,  4 },
//	        { 5,  6,  7,  8 },
//	        { 9, 10, 11, 12 },
//	        {13, 14, 15, 16}
//	    };
//
//    int B[4][4] = {
//        {16, 15, 14, 13},
//        {12, 11, 10,  9},
//        { 8,  7,  6,  5},
//        { 4,  3,  2,  1}
//    };
//
//    int C[4][4];
//
//    int expected[4][4];
//
//    int i, j, k;
//    int errors = 0;
//
//
//
//
//    printf("\n");
//    printf("=============================\n");
//    printf(" Matrix Accelerator B2 Test\n");
//    printf("=============================\n");
//
//
//    // =========================================================
//    // Calculate expected result in software
//    // =========================================================
//
//    for (i = 0; i < 4; i++)
//    {
//        for (j = 0; j < 4; j++)
//        {
//            expected[i][j] = 0;
//
//            for (k = 0; k < 4; k++)
//            {
//                expected[i][j] += A[i][k] * B[k][j];
//            }
//        }
//    }
//
//
//    // =========================================================
//    // Write A
//    // =========================================================
//
//    printf("\nWriting A...\n");
//
//    for (i = 0; i < 4; i++)
//    {
//        for (j = 0; j < 4; j++)
//        {
//            IOWR_32DIRECT(
//            		CUSTOMIP_0_BASE,
//                A_OFFSET + (i * 4 + j) * 4,
//                A[i][j]
//            );
//        }
//    }
//
//
//    // =========================================================
//    // Write B
//    // =========================================================
//
//    printf("Writing B...\n");
//
//    for (i = 0; i < 4; i++)
//    {
//        for (j = 0; j < 4; j++)
//        {
//            IOWR_32DIRECT(
//            		CUSTOMIP_0_BASE,
//                B_OFFSET + (i * 4 + j) * 4,
//                B[i][j]
//            );
//        }
//    }
//
//
//
//    // =========================================================
//    // Start accelerator
//    // =========================================================
//
//    printf("Writing START...\n");
//
//    IOWR_32DIRECT(
//        CUSTOMIP_0_BASE,
//        CONTROL_OFFSET,
//        1
//    );
//
//    printf("CONTROL = %lu\n",
//        (unsigned long)IORD_32DIRECT(
//            CUSTOMIP_0_BASE,
//            CONTROL_OFFSET));
//
//    printf("STATUS = %lu\n",
//        (unsigned long)IORD_32DIRECT(
//            CUSTOMIP_0_BASE,
//            STATUS_OFFSET));
//
//    // =========================================================
//    // Wait for DONE
//    // =========================================================
//    printf("Waiting for FPGA...\n");
//
//    int timeout = 0;
//
//
//
//
//    while ((IORD_32DIRECT(
//    		CUSTOMIP_0_BASE,
//            STATUS_OFFSET) & 1) == 0)
//{
//    timeout++;
//
//    if (timeout > 1000000)
//        {
//        printf("TIMEOUT!\n");
//
//        printf("CONTROL = %lu\n",
//               (unsigned long)IORD_32DIRECT(
//            		   CUSTOMIP_0_BASE,
//                   CONTROL_OFFSET));
//
//        printf("STATUS = %lu\n",
//               (unsigned long)IORD_32DIRECT(
//            		   CUSTOMIP_0_BASE,
//                   STATUS_OFFSET));
//
//        break;
//        }
//    }
//
//
//    if (timeout) {
//    printf("FPGA multiplication did NOT complete.\n");
//    return 1;
//    }
//
//    printf("FPGA multiplication complete.\n");
//
//    // =========================================================
//    // Read C
//    // =========================================================
//
//    start = alt_timestamp_start();
//
//    printf("\nFPGA result C:\n");
//
//    for (i = 0; i < 4; i++)
//    {
//        for (j = 0; j < 4; j++)
//        {
//            C[i][j] = IORD_32DIRECT(
//            		CUSTOMIP_0_BASE,
//                C_OFFSET + (i * 4 + j) * 4
//            );
//
//            printf("%6d ", C[i][j]);
//        }
//
//        printf("\n");
//    }
//
//    // =========================================================
//    // Expected result
//    // =========================================================
//
////    printf("\nExpected result:\n");
////
////    for (i = 0; i < 4; i++)
////    {
////        for (j = 0; j < 4; j++)
////        {
////            printf("%6d ", expected[i][j]);
////        }
////
////        printf("\n");
////    }
//
//
//    // =========================================================
//    // Compare
//    // =========================================================
//
//    for (i = 0; i < 4; i++)
//    {
//        for (j = 0; j < 4; j++)
//        {
//            if (C[i][j] != expected[i][j])
//            {
//                errors++;
//            }
//        }
//    }
//
//
//    printf("\n");
//
//    if (errors == 0)
//    {
//        printf("B2 TEST PASSED\n");
//    }
//    else
//    {
//        printf("B2 TEST FAILED: %d errors\n", errors);
//    }
//
//    printf("=============================\n");
//
//    return 0;
//}

//------------------------------------VB.4 profiling the matrix multiplier---------------------------------
//
//#include <stdio.h>
//#include "system.h"
//#include "io.h"
//#include "sys/alt_timestamp.h"
//
//#define N 4
//
//#define CONTROL_OFFSET 0x000
//#define STATUS_OFFSET  0x004
//
//#define A_OFFSET       0x008
//#define B_OFFSET       0x048
//#define C_OFFSET       0x088
//
//
//int main()
//{
//    int A[N][N] = {
//        { 1,  2,  3,  4 },
//        { 5,  6,  7,  8 },
//        { 9, 10, 11, 12 },
//        {13, 14, 15, 16}
//    };
//
//    int B[N][N] = {
//        {16, 15, 14, 13},
//        {12, 11, 10,  9},
//        { 8,  7,  6,  5},
//        { 4,  3,  2,  1}
//    };
//
//    int C[N][N];
//
//    int i, j, k;
//    int errors = 0;
//    int checksum = 0;
//
//    alt_timestamp_type start;
//    alt_timestamp_type end;
//
//    alt_timestamp_type p1_generate_cycles;
//    alt_timestamp_type p1_transfer_cycles;
//    alt_timestamp_type p2_cycles;
//    alt_timestamp_type p3_readback_cycles;
//
//    alt_timestamp_type total_cycles;
//
//
//    /* =========================================================
//     * Start timestamp timer ONCE
//     * ========================================================= */
//
//    alt_timestamp_start();
//
//
//    printf("\n");
//    printf("========================================\n");
//    printf(" VERSION B - FPGA BENCHMARK\n");
//    printf("========================================\n");
//
//
//    /* =========================================================
//     * P1a - Generate matrices
//     *
//     * This is included to make the comparison with Version A
//     * possible.
//     * ========================================================= */
//
//    start = alt_timestamp();
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            A[i][j] = i + j + 1;
//
//            B[i][j] = i+j+1;
//        }
//    }
//
//    end = alt_timestamp();
//
//    p1_generate_cycles = end - start;
//
//
//    /* =========================================================
//     * P1b - Transfer A and B to FPGA
//     *
//     * 16 writes for A
//     * 16 writes for B
//     * Total = 32 Avalon-MM writes
//     * ========================================================= */
//
//    start = alt_timestamp();
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            IOWR_32DIRECT(
//                CUSTOMIP_0_BASE,
//                A_OFFSET + (i * N + j) * 4,
//                A[i][j]
//            );
//        }
//    }
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            IOWR_32DIRECT(
//                CUSTOMIP_0_BASE,
//                B_OFFSET + (i * N + j) * 4,
//                B[i][j]
//            );
//        }
//    }
//
//    end = alt_timestamp();
//
//    p1_transfer_cycles = end - start;
//
//
//    /* =========================================================
//     * P2 - FPGA matrix multiplication
//     *
//     * START
//     *   ↓
//     * FPGA calculation
//     *   ↓
//     * DONE
//     *
//     * No printf() inside timing region.
//     * ========================================================= */
//
//    start = alt_timestamp();
//
//    IOWR_32DIRECT(
//        CUSTOMIP_0_BASE,
//        CONTROL_OFFSET,
//        1
//    );
//
//    while ((IORD_32DIRECT(
//                CUSTOMIP_0_BASE,
//                STATUS_OFFSET) & 1) == 0)
//    {
//        /* Wait for FPGA DONE */
//    }
//
//    end = alt_timestamp();
//
//    p2_cycles = end - start;
//
//
//    /* =========================================================
//     * P3 - Read C from FPGA
//     *
//     * No printf() inside timing region.
//     * ========================================================= */
//
//    start = alt_timestamp();
//
//    checksum = 0;
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            C[i][j] = IORD_32DIRECT(
//                CUSTOMIP_0_BASE,
//                C_OFFSET + (i * N + j) * 4
//            );
//
//            checksum += C[i][j];
//        }
//    }
//
//    end = alt_timestamp();
//
//    p3_readback_cycles = end - start;
//
//
//    /* =========================================================
//     * Verify result
//     * ========================================================= */
//
//    int expected[N][N];
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            expected[i][j] = 0;
//
//            for (k = 0; k < N; k++)
//            {
//                expected[i][j] += A[i][k] * B[k][j];
//            }
//        }
//    }
//
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            if (C[i][j] != expected[i][j])
//            {
//                errors++;
//            }
//        }
//    }
//
//
//    /* =========================================================
//     * Total
//     * ========================================================= */
//
//    total_cycles =
//        p1_generate_cycles +
//        p1_transfer_cycles +
//        p2_cycles +
//        p3_readback_cycles;
//
//
//    /* =========================================================
//     * Print results OUTSIDE timing regions
//     * ========================================================= */
//
//    printf("\nFPGA Matrix C:\n");
//
//    for (i = 0; i < N; i++)
//    {
//        for (j = 0; j < N; j++)
//        {
//            printf("%6d ", C[i][j]);
//        }
//
//        printf("\n");
//    }
//
//
//    printf("\nChecksum = %d\n", checksum);
//
//
//    printf("\n");
//    printf("P1a - Generate matrices : %llu cycles\n",
//           p1_generate_cycles);
//
//    printf("P1b - Transfer A/B      : %llu cycles\n",
//           p1_transfer_cycles);
//
//    printf("P2  - FPGA computation  : %llu cycles\n",
//           p2_cycles);
//
//    printf("P3  - Read C            : %llu cycles\n",
//           p3_readback_cycles);
//
//    printf("----------------------------------------\n");
//
//    printf("Total FPGA pipeline     : %llu cycles\n",
//           total_cycles);
//
//
//    if (errors == 0)
//    {
//        printf("\nB2 VERIFICATION PASSED\n");
//    }
//    else
//    {
//        printf("\nB2 VERIFICATION FAILED: %d errors\n",
//               errors);
//    }
//
//
//    printf("========================================\n");
//
//    return 0;
//}
