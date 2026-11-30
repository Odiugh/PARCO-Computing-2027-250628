/*
 * Exercises 2 and 3 - Ping-pong (TEMPLATE)
 *
 * Two MPI processes exchange a message of S bytes back and forth N times.
 * Rank 0 measures the time of the whole loop with MPI_Wtime() and prints
 * the average round-trip time, the one-way latency and the bandwidth.
 *
 * The same program is used for
 *   Exercise 2: both ranks on the SAME node      (intra-node)
 *   Exercise 3: the two ranks on DIFFERENT nodes (inter-node)
 *
 * Compile: mpicc -O2 -Wall -o pingpong pingpong.c
 * Run:     mpirun -np 2 ./pingpong [N S]
 *          N = number of round trips   (default 1000)
 *          S = message size in bytes   (default 8)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>

#define WARMUP 10   // untimed round trips (connection set-up, caches, ...)

int main(int argc, char *argv[]) {
    int rank, size;
    int N = 1000;          // number of round trips
    int S = 8;             // message size in bytes
    char *buf = NULL;
    char my_name[MPI_MAX_PROCESSOR_NAME];
    char peer_name[MPI_MAX_PROCESSOR_NAME];
    int name_len;
    double t0, t1;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // The ping-pong needs exactly two processes
    if (size != 2) {
        if (rank == 0)
            fprintf(stderr, "Error: run with exactly 2 processes (mpirun -np 2).\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (argc == 3) {
        N = atoi(argv[1]);
        S = atoi(argv[2]);
    } else if (argc != 1) {
        if (rank == 0)
            fprintf(stderr, "Usage: mpirun -np 2 ./pingpong [N S]\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    if (N <= 0 || S <= 0) {
        if (rank == 0)
            fprintf(stderr, "Error: N and S must be positive.\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    buf = (char *)malloc(S);
    if (!buf) {
        fprintf(stderr, "Rank %d: cannot allocate %d bytes\n", rank, S);
        MPI_Abort(MPI_COMM_WORLD, 2);
    }
    for (int i = 0; i < S; i++) buf[i] = (char)(i % 128);

    // Rank 1 tells rank 0 where it runs: same node (Ex. 2) or not (Ex. 3)?
    MPI_Get_processor_name(my_name, &name_len);
    /* TODO: rank 1 sends my_name (name_len + 1 chars, MPI_CHAR, tag 99) to
     *       rank 0; rank 0 receives it into peer_name.                      */
    peer_name[0] = '\0';

    /* TODO (warm-up): do WARMUP round trips that are NOT timed.
     *   rank 0: MPI_Send to rank 1, then MPI_Recv from rank 1
     *   rank 1: MPI_Recv from rank 0, then MPI_Send to rank 0
     * Use buf, S bytes, MPI_CHAR, tag 0.                                   */

    /* TODO: synchronize both ranks (MPI_Barrier) and start the timer on t0 */
    t0 = 0.0;

    /* TODO: N timed round trips (same pattern as the warm-up) */

    /* TODO: stop the timer */
    t1 = 0.0;

    if (rank == 0) {
        // The message must come back unchanged
        int ok = 1;
        for (int i = 0; i < S; i++)
            if (buf[i] != (char)(i % 128)) { ok = 0; break; }

        double total_time = t1 - t0;
        double avg_rtt    = 0.0;   /* TODO: average time of one round trip      */
        double latency    = 0.0;   /* TODO: one-way latency (from avg_rtt)      */
        double bandwidth  = 0.0;   /* TODO: S / latency, in MB/s (1 MB = 1e6 B) */

        printf("Rank 0 on %s, rank 1 on %s (%s)\n", my_name, peer_name,
               strcmp(my_name, peer_name) == 0 ? "same node" : "different nodes");
        printf("Message size S  = %d bytes, round trips N = %d\n", S, N);
        printf("Data check      : %s\n", ok ? "OK" : "ERROR");
        printf("Total time      : %e s\n", total_time);
        printf("Avg round trip  : %e s\n", avg_rtt);
        printf("One-way latency : %.3f us\n", latency * 1.0e6);
        printf("Bandwidth       : %.2f MB/s\n", bandwidth);
    }

    free(buf);
    MPI_Finalize();
    return 0;
}
