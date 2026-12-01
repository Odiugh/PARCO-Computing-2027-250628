/*
 * Bit-Packed Parallel Implementation of Conway's Game of Life
 *
 * Guido Betti 2026
 */

// ----- Libraries ----- //

#include <omp.h>
#include "conway.h"


// ----- Definitions ----- //

#ifndef NUM_THREADS
#define NUM_THREADS 0
#endif

// Simulate n steps and leave the result in a
int simulate(word_t* a, word_t* b, size_t cycles);

// Global variables for timekeeping
static double start, stop;
// Timer functions for code cleanness
static inline int start_timer();
static inline double stop_timer();


// ----- Main ----- //

int main(){
    // World buffers
    word_t* m0 = alloc_world();
    word_t* m1 = alloc_world();

    if(!m0 || !m1) return 1;

    if(load_world(m0, PRESET)) return 2;

    //warmup
    simulate(m0, m1, WARMUP);
    load_world(m0, PRESET);

#if DEBUG > 1
    // Do one step at a time and print it
    word_t* old = alloc_world();
    if(!old) return 1;

    start_timer();
    for(size_t t = 0; t < T; ++t){
        copy_world(old, m0);
        simulate(m0, m1, 1);
        print_world(m0, old, t, 1);
    }
    double dt = stop_timer();

    free_world(old);
#else
    start_timer();

    simulate(m0, m1, T);

    double dt = stop_timer();
#endif

    // Use the result to avoid O3 optimizing it away
    volatile size_t sink = count_alive(m0);
    (void)sink; // just to skip unused variable compiler warning

#if DEBUG
    printf("Alive cells: %zu\n", count_alive(m0));
#endif

    free_world(m0);
    free_world(m1);

    printf("%.6f\n", dt);

    return 0;
}


// ----- Implementations ----- //

int simulate(word_t* a, word_t* b, size_t cycles)
{
    if(!a || !b) return 1;

    word_t *src = a, *dst = b, *tmp;

    for(size_t t = 0; t < cycles; ++t){
        // Reset pointers and skip guard row and col
        word_t* current = src + WORDS_PER_ROW + 1;
        word_t* next = dst + WORDS_PER_ROW + 1;

        #pragma omp parallel for num_threads(NUM_THREADS) schedule(static)
        for(size_t i = 0; i < N; ++i){
            word_t* c = current + WORDS_PER_ROW*i;
            word_t* n = next + WORDS_PER_ROW*i;

            compute_row(n, c - WORDS_PER_ROW, c, c + WORDS_PER_ROW);
        }

        // Swap buffers to avoid rewriting
        tmp = src;
        src = dst;
        dst = tmp;
    }

    // After an odd number of steps the result is in b
    if(src != a)
        copy_world(a, b);

    return 0;
}

static inline int start_timer(){
    start = omp_get_wtime();
    return 0;
}

static inline double stop_timer(){
    stop = omp_get_wtime();
    return stop-start;
}