#include <stdio.h>
#include "matrix.h"

static inline unsigned long read_cycles(void)
{
    unsigned long cycles;

    asm volatile (
        "rdcycle %0"
        : "=r"(cycles)
    );

    return cycles;
}

int main(void)
{
    static matrix_t A[N][N];
    static matrix_t B[N][N];
    static matrix_t C[N][N];

    unsigned long t0;
    unsigned long t1;

    unsigned long p1_cycles;
    unsigned long p2_cycles;
    unsigned long p3_cycles;

    printf("=== SOFTWARE BASELINE ===\n");

    t0 = read_cycles();
    P1(A, B);
    t1 = read_cycles();
    p1_cycles = t1 - t0;

    t0 = read_cycles();
    P2_software(A, B, C);
    t1 = read_cycles();
    p2_cycles = t1 - t0;

    t0 = read_cycles();
    int result = P3(C);
    t1 = read_cycles();
    p3_cycles = t1 - t0;

    printf("P1 cycles       = %lu\n", p1_cycles);
    printf("P2 cycles       = %lu\n", p2_cycles);
    printf("P3 cycles       = %lu\n", p3_cycles);
    printf("Total cycles    = %lu\n",
           p1_cycles + p2_cycles + p3_cycles);

    printf("P3 result       = %d\n", result);

    return 0;
}