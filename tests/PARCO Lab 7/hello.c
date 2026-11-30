/*
 * Exercise 1 - Hello World on different nodes and processes (TEMPLATE)
 *
 * Every process must print:
 *   - its rank in MPI_COMM_WORLD
 *   - the size of MPI_COMM_WORLD
 *   - the name of the node it runs on (MPI_Get_processor_name)
 *
 * Compile: mpicc -O2 -Wall -o hello hello.c
 * Run:     mpirun -np P ./hello
 */
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

int main(int argc, char *argv[]) {
    int rank = -1, size = -1;
    int name_len = 0;
    char name[MPI_MAX_PROCESSOR_NAME] = "unknown";

    MPI_Init(&argc, &argv);

    /* TODO: get the rank of this process in MPI_COMM_WORLD */

    /* TODO: get the number of processes in MPI_COMM_WORLD */

    /* TODO: get the name of the node with MPI_Get_processor_name(name, &name_len) */

    printf("Hello from rank %d of %d on %s\n", rank, size, name);

    MPI_Finalize();
    return 0;
}
