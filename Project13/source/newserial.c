/*
 * Bit-Packed Serial Implementation of Conway's Game of Life
 *
 * Guido Betti 2026
 */

// ----- Libraries ----- //

#include "newconway.h"


// ----- Definitions ----- //

// Simulate n steps; the result is always left in a
int simulate(word_t* a, word_t* b, size_t cycles);


// ----- Main ----- //

int main(){
    // Packed world buffers
    word_t* m0 = alloc_world();
    word_t* m1 = alloc_world();

    if(!m0 || !m1) return 1;

    if(load_world(m0, PRESET)) return 2;

    //warmup
    simulate(m0, m1, 100);
    load_world(m0, PRESET);

#if DEBUG > 1
    // Debug: step one generation at a time, m1 keeps the previous one for coloring
    word_t* old = alloc_world();
    if(!old) return 1;

    for(size_t t = 0; t < T; ++t){
        copy_world(old, m0);
        simulate(m0, m1, 1);
        print_world(m0, old, t, 1);
        //usleep(100000);
    }

    free_world(old);
#else
    start_timer();

    simulate(m0, m1, T);

    double dt = stop_timer();
    printf("%.6f\n", dt);
#endif

    // Use the result to avoid O3 optimizing it away
    volatile size_t sink = count_alive(m0);
    (void)sink;
#if DEBUG
    fprintf(stderr, "alive cells: %zu\n", count_alive(m0));
#endif

    free_world(m0);
    free_world(m1);

    return 0;
}


// ----- Implementations ----- //

int simulate(word_t* a, word_t* b, size_t cycles)
{
    if(!a || !b) return 1;

    word_t *src = a, *dst = b, *tmp;

    for(size_t t = 0; t < cycles; ++t){
        const word_t* cur = src + WORDS_PER_ROW + 1; // first data word of row 0
        word_t* out = dst + WORDS_PER_ROW + 1;

        // Rows -1 and N are zero guard rows, so every row uses the same code
        for(size_t i = 0; i < N; ++i){
            step_row(out, cur - WORDS_PER_ROW, cur, cur + WORDS_PER_ROW);
            cur += WORDS_PER_ROW;
            out += WORDS_PER_ROW;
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
