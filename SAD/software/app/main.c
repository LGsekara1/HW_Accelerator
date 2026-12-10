
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "system.h"
#include "io.h"

#include "sys/alt_timestamp.h"
#include "alt_types.h"

#include "stereo_sad.h"
#include "sad_profile.h"

/* ============================================================
 * Accelerator configuration
 * ============================================================ */

#define SAD_BASE          STEREO_SAD_ACCEL_0_BASE

#define IMAGE_WIDTH       SAD_WIDTH
#define IMAGE_HEIGHT      SAD_HEIGHT
#define IMAGE_SIZE        (IMAGE_WIDTH * IMAGE_HEIGHT)

#define BLOCK_SIZE        SAD_WINDOW
#define HALF_BLOCK        (BLOCK_SIZE / 2)
/* Center coordinates whose bottom-right RTL window contains every lane. */
#define FIRST_Y           (BLOCK_SIZE - 1 - HALF_BLOCK)
#define FIRST_X           (FIRST_Y + SAD_LANES - 1)
#define LAST_X            (IMAGE_WIDTH - 1 - HALF_BLOCK)
#define LAST_Y            (IMAGE_HEIGHT - 1 - HALF_BLOCK)

/* ============================================================
 * External SRAM allocation
 * ============================================================ */

#define SRAM_BASE         0x00000000UL

#define LEFT_IMAGE_ADDR   (SRAM_BASE)
#define RIGHT_IMAGE_ADDR  (SRAM_BASE + IMAGE_SIZE)

#define SW_RESULT_ADDR    (SRAM_BASE + 2 * IMAGE_SIZE)
#define HW_RESULT_ADDR    (SRAM_BASE + 3 * IMAGE_SIZE)

#define HW_RESULT_SIZE    (IMAGE_SIZE * sizeof(uint32_t))

/* ============================================================
 * Verification settings
 * ============================================================ */

#define RESULT_SENTINEL     0xDEADBEEFUL

#define POLL_BUDGET         100000UL
#define TIMEOUT_SECONDS     30UL

/* ============================================================
 * SRAM access helpers
 *
 * Use HAL direct I/O operations for uncached accesses.
 * ============================================================ */

static inline void sram_write8(uint32_t addr, uint8_t value)
{
    IOWR_8DIRECT(SRAM_BASE, addr - SRAM_BASE, value);
}

static inline uint8_t sram_read8(uint32_t addr)
{
    return IORD_8DIRECT(SRAM_BASE, addr - SRAM_BASE);
}

static inline void sram_write32(
    uint32_t addr,
    uint32_t value
)
{
    uint32_t offset = addr - SRAM_BASE;

    IOWR_16DIRECT(
        SRAM_BASE,
        offset,
        (uint16_t)(value & 0xFFFFU)
    );

    IOWR_16DIRECT(
        SRAM_BASE,
        offset + 2,
        (uint16_t)(value >> 16)
    );
}

static inline uint32_t sram_read32(uint32_t addr)
{
    uint32_t offset = addr - SRAM_BASE;

    uint16_t low = IORD_16DIRECT(
        SRAM_BASE, offset
    );

    uint16_t high = IORD_16DIRECT(
        SRAM_BASE, offset + 2
    );

    return ((uint32_t)high << 16) |
            (uint32_t)low;
}

/* ============================================================
 * Deterministic pseudo-random pixel generator
 * ============================================================ */

static uint8_t generate_pixel(unsigned x, unsigned y)
{
#if SAD_WINDOW == 1
    /* A random byte can tie at another lane for a 1x1 window. All supported
     * lanes see distinct bytes on this ramp, so the expected winner is unique. */
    return (uint8_t)(x + y);
#else
    uint32_t v = y * IMAGE_WIDTH + x;

    v ^= v >> 16;
    v *= 0x7FEB352DUL;
    v ^= v >> 15;
    v *= 0x846CA68BUL;
    v ^= v >> 16;

    return (uint8_t)v;
#endif
}

/* ============================================================
 * Generate stereo images with known disparity
 *
 * Right(x,y) = Left(x+d,y)
 *
 * Therefore:
 * Right(x-d,y) = Left(x,y)
 * ============================================================ */


static void generate_stereo_pair(unsigned disparity)
{
    /* Generate the left image sequentially */

    for (unsigned y = 0; y < IMAGE_HEIGHT; y++)
    {
        for (unsigned x = 0; x < IMAGE_WIDTH; x += 2)
        {
            uint8_t p0 = generate_pixel(x, y);
            uint8_t p1 = generate_pixel(x + 1, y);

            uint16_t packed =
                (uint16_t)p0 |
                ((uint16_t)p1 << 8);

            uint32_t offset =
                y * IMAGE_WIDTH + x;

            IOWR_16DIRECT(
                SRAM_BASE,
                LEFT_IMAGE_ADDR - SRAM_BASE + offset,
                packed
            );
        }
    }

    sad_fence();

    /* Generate the right image sequentially */

    for (unsigned y = 0; y < IMAGE_HEIGHT; y++)
    {
        for (unsigned x = 0; x < IMAGE_WIDTH; x += 2)
        {
            uint8_t p0 = 0;
            uint8_t p1 = 0;

            if (x + disparity < IMAGE_WIDTH)
            {
                p0 = generate_pixel(
                    x + disparity, y
                );
            }

            if (x + 1 + disparity < IMAGE_WIDTH)
            {
                p1 = generate_pixel(
                    x + 1 + disparity, y
                );
            }

            uint16_t packed =
                (uint16_t)p0 |
                ((uint16_t)p1 << 8);

            uint32_t offset =
                y * IMAGE_WIDTH + x;

            IOWR_16DIRECT(
                SRAM_BASE,
                RIGHT_IMAGE_ADDR - SRAM_BASE + offset,
                packed
            );
        }
    }

    sad_fence();
}


/* ============================================================
 * Verify image data in SRAM
 * ============================================================ */


static int verify_input_images(unsigned disparity)
{
    unsigned errors = 0;
    unsigned left_errors = 0;
    unsigned right_errors = 0;
    unsigned transient_errors = 0;

    sad_fence();

    for (unsigned image = 0; image < 2; image++)
    {
        uint32_t base = image == 0
                      ? LEFT_IMAGE_ADDR
                      : RIGHT_IMAGE_ADDR;

        for (unsigned y = 0; y < IMAGE_HEIGHT; y++)
        {
            for (unsigned x = 0; x < IMAGE_WIDTH; x++)
            {
                uint32_t index = y * IMAGE_WIDTH + x;
                uint32_t addr = base + index;

                unsigned source_x =
                    x + (image == 0 ? 0 : disparity);

                uint8_t expected =
                    source_x < IMAGE_WIDTH
                    ? generate_pixel(source_x, y)
                    : 0;

                uint8_t actual = sram_read8(addr);

                if (actual != expected)
                {
                    uint8_t r1 = sram_read8(addr);
                    uint8_t r2 = sram_read8(addr);
                    uint8_t r3 = sram_read8(addr);

                    if (r1 == expected ||
                        r2 == expected ||
                        r3 == expected)
                    {
                        transient_errors++;
                    }

                    if (errors < 32)
                    {
                        printf(
                            "%s (%u,%u) "
                            "Addr=%08lX "
                            "Exp=%02X Got=%02X "
                            "XOR=%02X "
                            "Retry=%02X,%02X,%02X\n",
                            image == 0 ? "LEFT" : "RIGHT",
                            x, y,
                            (unsigned long)addr,
                            expected,
                            actual,
                            expected ^ actual,
                            r1, r2, r3
                        );
                    }

                    errors++;

                    if (image == 0)
                        left_errors++;
                    else
                        right_errors++;
                }
            }
        }
    }

    printf("\nInput SRAM verification:\n");
    printf("Left errors      : %u\n", left_errors);
    printf("Right errors     : %u\n", right_errors);
    printf("Transient errors : %u\n", transient_errors);
    printf("Total errors     : %u\n", errors);

    return errors == 0 ? 0 : -1;
}


/* ============================================================
 * Initialize hardware output buffer
 * ============================================================ */


static int initialize_output_buffer(void)
{
    unsigned errors = 0;

    for (unsigned i = 0; i < IMAGE_SIZE; i++)
    {
        sram_write32(
            HW_RESULT_ADDR + i * 4,
            RESULT_SENTINEL
        );
    }

    sad_fence();

    for (unsigned i = 0; i < IMAGE_SIZE; i++)
    {
        uint32_t addr = HW_RESULT_ADDR + i * 4;
        uint32_t actual = sram_read32(addr);

        if (actual != RESULT_SENTINEL)
        {
            if (errors < 16)
            {
                printf(
                    "Sentinel error: "
                    "Addr=%08lX Exp=%08lX Got=%08lX\n",
                    (unsigned long)addr,
                    (unsigned long)RESULT_SENTINEL,
                    (unsigned long)actual
                );
            }

            errors++;
        }
    }

    printf("Output initialization errors: %u\n",
           errors);

    return errors == 0 ? 0 : -1;
}

/* ============================================================
 * Hardware result decoding
 * ============================================================ */

static inline unsigned get_disparity(uint32_t word)
{
    return (word >> HW_DISPARITY_SHIFT)
           & HW_DISPARITY_MASK;
}

static inline unsigned get_sad_cost(uint32_t word)
{
    return word & HW_SAD_MASK;
}

static inline int is_valid(uint32_t word)
{
    return (word & HW_VALID_MASK) != 0;
}

/* ============================================================
 * Run accelerator with timestamp-based timeout
 * ============================================================ */

static int run_accelerator(
    uint32_t timer_freq,
    uint64_t *elapsed_ticks
)
{
    enum sad_result rc;

    uint64_t start;
    uint64_t end;

    uint64_t timeout_ticks =
        (uint64_t)timer_freq * TIMEOUT_SECONDS;

    start = alt_timestamp();

    rc = sad_start(
        SAD_BASE,
        LEFT_IMAGE_ADDR,
        RIGHT_IMAGE_ADDR,
        HW_RESULT_ADDR
    );

    if (rc != SAD_OK)
    {
        printf("sad_start failed: %d\n", rc);
        return -1;
    }

    do
    {
        rc = sad_wait(SAD_BASE, POLL_BUDGET);

        if (rc == SAD_TIMEOUT)
        {
            uint64_t now = alt_timestamp();

            if ((now - start) >= timeout_ticks)
            {
                printf("ERROR: Accelerator timeout\n");

                printf("Status: 0x%08lX\n",
                    (unsigned long)IORD_32DIRECT(
                        SAD_BASE,
                        SAD_CONTROL_STATUS
                    )
                );

                return -1;
            }
        }

    } while (rc == SAD_TIMEOUT);

    end = alt_timestamp();

    if (rc != SAD_OK)
    {
        printf("sad_wait failed: %d\n", rc);
        return -1;
    }

    *elapsed_ticks = end - start;

    return 0;
}

/* ============================================================
 * Verify complete hardware disparity map
 *
 * Compare every full window for which all disparity candidates exist.
 * Hardware coordinates refer to bottom-right of window.
 * ============================================================ */

static int verify_results(unsigned expected_disparity)
{
    unsigned total = 0;
    unsigned unchanged = 0;
    unsigned invalid = 0;
    unsigned disparity_errors = 0;
    unsigned sad_errors = 0;

    for (unsigned y = FIRST_Y;
         y <= LAST_Y;
         y++)
    {
        for (unsigned x = FIRST_X;
             x <= LAST_X;
             x++)
        {
            unsigned hw_x = x + HALF_BLOCK;
            unsigned hw_y = y + HALF_BLOCK;

            uint32_t index =
                hw_y * IMAGE_WIDTH + hw_x;

            uint32_t word = sram_read32(
                HW_RESULT_ADDR +
                index * sizeof(uint32_t)
            );

            total++;

            if (word == RESULT_SENTINEL)
            {
                unchanged++;
                continue;
            }

            if (!is_valid(word))
            {
                invalid++;
                continue;
            }

            unsigned disparity = get_disparity(word);
            unsigned sad = get_sad_cost(word);

            if (disparity != expected_disparity)
            {
                if (disparity_errors < 5)
                {
                    printf(
                        "Mismatch (%u,%u): "
                        "Expected=%u Actual=%u "
                        "Raw=0x%08lX\n",
                        x, y,
                        expected_disparity,
                        disparity,
                        (unsigned long)word
                    );
                }

                disparity_errors++;
            }

            if (sad != 0)
            {
                sad_errors++;
            }
        }
    }

    printf("\nVerification results\n");

    printf("Compared pixels  : %u\n", total);
    printf("Unchanged words  : %u\n", unchanged);
    printf("Invalid results  : %u\n", invalid);
    printf("Disparity errors : %u\n", disparity_errors);
    printf("SAD cost errors  : %u\n", sad_errors);

    if (unchanged == 0 &&
        invalid == 0 &&
        disparity_errors == 0 &&
        sad_errors == 0)
    {
        printf("VERIFICATION PASS\n");
        return 0;
    }

    printf("VERIFICATION FAIL\n");

    return -1;
}

/* ============================================================
 * Print selected raw output words
 * ============================================================ */

static void print_sample(unsigned x, unsigned y)
{
    unsigned index =
        (y + HALF_BLOCK) * IMAGE_WIDTH +
        (x + HALF_BLOCK);

    uint32_t word = sram_read32(
        HW_RESULT_ADDR + index * sizeof(uint32_t)
    );

    printf(
        "D[%u,%u]: Raw=0x%08lX "
        "Valid=%d Disparity=%u SAD=%u\n",
        x, y,
        (unsigned long)word,
        is_valid(word),
        get_disparity(word),
        get_sad_cost(word)
    );
}

/* ============================================================
 * Execute one complete synthetic test
 * ============================================================ */

static int execute_test(
    unsigned disparity,
    uint32_t timer_freq
)
{
    uint64_t elapsed_ticks;
    uint64_t elapsed_us;

    printf("\n====================================\n");
    printf(" Synthetic disparity test: %u\n", disparity);
    printf("====================================\n");

    printf("Generating stereo images...\n");
    fflush(stdout);

    generate_stereo_pair(disparity);

    printf("Verifying input SRAM...\n");

    if (verify_input_images(disparity) != 0)
    {
        printf("ERROR: Input SRAM verification failed\n");
        return -1;
    }

    printf("Initializing output buffer...\n");

    if (initialize_output_buffer() != 0)
    {
        printf("Output initialization FAILED\n");
        return -1;
    }
    printf("Starting hardware SAD...\n");
    fflush(stdout);

    if (run_accelerator(
            timer_freq,
            &elapsed_ticks
        ) != 0)
    {
        return -1;
    }

    elapsed_us =
        (elapsed_ticks * 1000000ULL) / timer_freq;

    printf("Hardware SAD complete\n");

    printf("Final status : 0x%08lX\n",
        (unsigned long)IORD_32DIRECT(
            SAD_BASE,
            SAD_CONTROL_STATUS
        )
    );

    printf("Elapsed ticks: %llu\n",
        (unsigned long long)elapsed_ticks);

    printf("Execution time: %llu us\n",
        (unsigned long long)elapsed_us);

    printf("\nSample results:\n");

    print_sample(FIRST_X, FIRST_Y);
    print_sample((FIRST_X + LAST_X) / 2, (FIRST_Y + LAST_Y) / 2);
    print_sample(LAST_X, LAST_Y);

    return verify_results(disparity);
}

/* ============================================================
 * Main
 * ============================================================ */

int main(void)
{
    printf("\n====================================\n");
    printf(" Nios V Hardware SAD Verification\n");
    printf("====================================\n");

    printf("SAD base : 0x%08lX\n",
        (unsigned long)SAD_BASE);

    printf("Image    : %d x %d\n",
        IMAGE_WIDTH, IMAGE_HEIGHT);

    printf("Window   : %d x %d\n",
        BLOCK_SIZE, BLOCK_SIZE);

    printf("Lanes    : %d\n", SAD_LANES);

    uint32_t id = IORD_32DIRECT(SAD_BASE, SAD_ID);

    printf("Device ID: 0x%08lX\n",
        (unsigned long)id);

    if (id != 0x53414431UL)
    {
        printf("ERROR: Incorrect accelerator ID\n");
        return -1;
    }

    if (alt_timestamp_start() < 0)
    {
        printf("ERROR: Timestamp unavailable\n");
        return -1;
    }

    uint32_t timer_freq = alt_timestamp_freq();

    if (timer_freq == 0)
    {
        printf("ERROR: Invalid timer frequency\n");
        return -1;
    }

    printf("Timer frequency: %lu Hz\n",
        (unsigned long)timer_freq);

    const unsigned test_disparities[] = {
        0,
        SAD_LANES / 5,
        SAD_LANES - 1
    };

    for (unsigned i = 0;
         i < sizeof(test_disparities) /
             sizeof(test_disparities[0]);
         i++)
    {
        if (i && test_disparities[i] == test_disparities[i - 1])
            continue;
        if (execute_test(
                test_disparities[i],
                timer_freq
            ) != 0)
        {
            printf("\nTEST FAILED - STOPPING\n");
            fflush(stdout);

            /*
             * Do not reuse buffers after a timeout.
             * Accelerator may still own them.
             */

            while (1);
        }
    }

    printf("\n====================================\n");
    printf(" ALL HARDWARE SAD TESTS PASSED\n");
    printf("====================================\n");

    fflush(stdout);

    while (1);

    return 0;
}
