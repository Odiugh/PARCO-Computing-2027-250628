/*
 * Shared Functions and Constants for Conway's Game of Life
 *
 * Guido Betti 2026
 */

#pragma once

// ----- Libraries ----- //

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

// ----- Definitions ----- //

// Game simulation constants
#ifndef N
#define N 100
#endif

#ifndef T
#define T 100
#endif

#ifndef PRESET
#define PRESET "RANDOM"
#endif

#ifndef DEBUG
#define DEBUG 0
#endif

#ifndef RANDSEED
#define RANDSEED 42
#endif

// Buffer constants
typedef uint64_t word_t;

#define WORD_BITS    sizeof(word_t)*8 // 64, lowest index in least import position
#define WORDS        ((N + WORD_BITS - 1) / WORD_BITS)   // data words per row

// Padding to skip branches for border-logic
#define WORDS_PER_ROW  (WORDS + 2) // padding words (left-right)
#define ROWS_TOTAL   (N + 2) // padding lines (top-bottom)

// Tail masking for N%WORD_BITS != 0
#define TAIL_BITS    (N % WORD_BITS)
#define TAIL_MASK    (TAIL_BITS ? (((word_t)1 << TAIL_BITS) - 1) : ~(word_t)0) // 0

// aligned_alloc requires a multiple of the data size, +(WORD_BITS-1)) & ~(size_t)(WORD_BITS-1) pads to WORD_BITS multiple
#define BUFFER_SIZE  (((size_t)ROWS_TOTAL * WORDS_PER_ROW * sizeof(word_t) + (WORD_BITS-1)) & ~(size_t)(WORD_BITS-1))

// Pointer to the first data word of row
static inline word_t* row_ptr(word_t* world, size_t row);

// Read / write a single cell (only for debugging or slow functions)
static inline _Bool get_cell(const word_t* world, size_t row, size_t col);
static inline void set_cell(word_t* world, size_t row, size_t col, _Bool alive);

// Allocate in memory a zeroed, 64-byte aligned packed world
static inline word_t* alloc_world();

// Free a packed world
static inline int free_world(word_t* world);

// Copy a packed world (guards included)
static inline void copy_world(word_t* dst, const word_t* src);

// Number of alive cells
static inline size_t count_alive(const word_t* world);

// Load world from txt file, or "RANDOM" (slow)
static inline int load_world(word_t* world, const char* filename);

// Print the world for debug mode
static inline int print_world(const word_t* world, const word_t* old_world, size_t iteration, _Bool color);

// Compute one output row (WORDS data words) from the three source rows
static inline void step_row(word_t* restrict dst, const word_t* restrict above,
                            const word_t* restrict cur, const word_t* restrict below);

// Global structs for timekeeping
static struct timespec start, end;
// Timer functions for code cleanness
static inline int start_timer();
static inline double stop_timer();


// ----- Implementations ----- //

static inline word_t* row_ptr(word_t* world, size_t row){
    return world + (row + 1) * ROWS_TOTAL + 1;
}

static inline _Bool get_cell(const word_t* world, size_t row, size_t col){
    return (row_ptr((word_t*)world, row)[col / WORD_BITS] >> (col % WORD_BITS)) & 1;
}

static inline void set_cell(word_t* world, size_t row, size_t col, _Bool alive){
    word_t* w = &row_ptr(world, row)[col / WORD_BITS];
    word_t bit = (word_t)1 << (col % WORD_BITS);

    *w = alive ? (*w | bit) : (*w & ~bit);
}

static inline word_t* alloc_world(){
    word_t* world = aligned_alloc(64, BUFFER_SIZE);
    if (!world) return NULL;

    // Guards and data start dead
    memset(world, 0, BUFFER_SIZE);

    return world;
}

static inline int free_world(word_t* world){
    if(!world) return 1;

    free(world);

    return 0;
}

static inline void copy_world(word_t* dst, const word_t* src){
    memcpy(dst, src, BUFFER_SIZE);
}

static inline size_t count_alive(const word_t* world){
    size_t alive = 0;

    for(size_t i = 0; i < N; ++i){
        const word_t* row = row_ptr((word_t*)world, i);
        for(size_t w = 0; w < WORDS; ++w)
            alive += (size_t)__builtin_popcountll(row[w]);
    }

    return alive;
}

static inline int load_world(word_t* world, const char* filename){
    if(!world || !filename) return 1;

    // Start from an all-dead world (guards are already zero and stay untouched)
    for(size_t i = 0; i < N; ++i)
        memset(row_ptr(world, i), 0, WORDS * sizeof(word_t));

    if(!strcmp(filename, "RANDOM")){
        srand(RANDSEED);
        for (size_t i = 0; i < N; ++i) {
            for (size_t j = 0; j < N; ++j) {
                set_cell(world, i, j, rand()%2);
            }
        }
        return 0;
    }

    FILE *f = fopen(filename, "r");
    if (!f) { perror(filename); return 1; }

    size_t row = 0, col = 0;    // position inside the file's matrix
    int ch;

    while ((ch = fgetc(f)) != EOF) {
        if (ch == '0' || ch == '1') {
            if (row < N && col < N)          // skip cells that don't fit
                set_cell(world, row, col, ch == '1');
            ++col;
        } else if (ch == '\n') {
            if (col > 0) {                   // empty lines are not rows
                ++row;
            }
            col = 0;
        }
    }

    fclose(f);

    return 0;
}

static inline void step_row(word_t* restrict dst, const word_t* restrict above, const word_t* restrict cur, const word_t* restrict below){
    for(size_t w = 0; w < WORDS; ++w){
        // Above row left, middle, right
        word_t above_middle = above[w];
        word_t above_left   = (above_middle << 1) | (above[w - 1] >> (WORD_BITS - 1));
        word_t above_right  = (above_middle >> 1) | (above[w + 1] << (WORD_BITS - 1));
        // Above row full adder, bit0 is 1, bit1 is 2
        word_t above_tmp    = above_left ^ above_middle;
        word_t above_bit0   = above_tmp ^ above_right; // sum bit0
        word_t above_bit1   = (above_left & above_middle) | (above_right & above_tmp); // sum bit1

        // Current row left, middle (the cell itself), right
        word_t cur_middle   = cur[w];
        word_t cur_left     = (cur_middle << 1) | (cur[w - 1] >> (WORD_BITS - 1));
        word_t cur_right    = (cur_middle >> 1) | (cur[w + 1] << (WORD_BITS - 1));
        // Current row half adder (without the cell itself)
        word_t cur_bit0     = cur_left ^ cur_right; // reminder
        word_t cur_bit1     = cur_left & cur_right; // sum

        // Below row left, middle, right
        word_t below_middle  = below[w];
        word_t below_left    = (below_middle << 1) | (below[w - 1] >> (WORD_BITS - 1));
        word_t below_right   = (below_middle >> 1) | (below[w + 1] << (WORD_BITS - 1));
        // Below row full adder
        word_t below_tmp     = below_left ^ below_middle;
        word_t below_bit0    = below_tmp ^ below_right; // sum bit0
        word_t below_bit1    = (below_left & below_middle) | (below_right & below_tmp); // sum bit1

        // Bit0 full adder
        word_t tmp   = above_bit0 ^ cur_bit0;
        word_t bit0 = tmp ^ below_bit0;
        word_t bit1  = (above_bit0 & cur_bit0) | (below_bit0 & tmp);

        // Check that only one value 2 bit (bit1s) is true
        word_t ac  = above_bit1 ^ cur_bit1;
        word_t bb  = below_bit1 ^ bit1;
        word_t ac_sum = above_bit1 & cur_bit1;
        word_t bb_sum = below_bit1 & bit1;
        word_t one_bit1 = (ac ^ bb) & ~(ac_sum | bb_sum);

        // Alive if neighbours 3 (one_bit1 + bit0) or neighbours 2 (one_bit1) and alive (cur_middle)
        dst[w] = one_bit1 & (bit0 | cur_middle);
    }

    // Keep the unused tail bits dead (no-op when N % WORD_BITS == 0)
    dst[WORDS - 1] &= TAIL_MASK;
}

static inline int start_timer(){
    return clock_gettime(CLOCK_MONOTONIC, &start);
}

static inline double stop_timer(){
    clock_gettime(CLOCK_MONOTONIC, &end);

    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

static inline int print_world(const word_t* world, const word_t* old_world, size_t iteration, _Bool color){
    if(!world || !old_world) return 1;

    // Clear screen;
    //system("clear");

    // Iteration number logging
    printf("Iteration %zu ", iteration);
    for(size_t i = 0; i < N/2; ++i)
        printf("--");
    printf("\n");

    for(size_t i = 0; i < N; ++i){
        for(size_t j = 0; j < N; ++j){
            _Bool now = get_cell(world, i, j), before = get_cell(old_world, i, j);
            char* color_code;
            if(color){
                color_code = (
                    now && before ? "\033[43m" : ( // alive, no changes
                    !now && !before ? "\033[0m": ( // dead, no changes
                    now ? "\033[42m" : "\033[41m")) // alive, just born : dead, was alive
                );
            } else {
                color_code = now ? "\033[47m" : "\033[0m";
            }

            printf("%s[]", color_code);
        }
        printf("\033[0m\n");
    }

    for(size_t i = 0; i < N; ++i)
        printf("--");
    printf("\n");

    return 0;
}