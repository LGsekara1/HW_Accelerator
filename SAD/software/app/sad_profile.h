/* Generated from sad_profiles.json; do not edit. */
#pragma once
#define SAD_WIDTH 384
#define SAD_HEIGHT 288
#define SAD_CORES 1
#define SAD_WINDOW 5
#define SAD_LANES 40
#define SAD_MAX_PAIRS 1
#define SAD_COST_BITS 13
#define SAD_DISP_BITS 6

/* Legacy SRAM result word: valid at bit 31, then zero padding, disparity, cost. */
#define HW_VALID_MASK       (1UL << 31)
#define HW_SAD_MASK         ((1UL << SAD_COST_BITS) - 1UL)
#define HW_DISPARITY_SHIFT  SAD_COST_BITS
#define HW_DISPARITY_MASK   ((1UL << SAD_DISP_BITS) - 1UL)
