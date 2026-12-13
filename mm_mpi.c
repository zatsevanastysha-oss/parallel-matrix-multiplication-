#include <mpi.h>
#include "common.h"

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int n = 0;
    double *A = NULL, *B = NULL, *C = NULL;
    const char *out = NULL;
    if (rank == 0) load_inputs(argc, argv, 1, &n, &A, &B, &out);
    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    if (rank != 0) B = malloc((size_t)n * n * sizeof(double));
    if (rank == 0) C = malloc((size_t)n * n * sizeof(double));

    /* распределение строк: первые rem процессов получают на строку больше */
    int *counts = malloc(size * sizeof(int)), *displs = malloc(size * sizeof(int));
    int base = n / size, rem = n % size, off = 0;
    for (int i = 0; i < size; i++) {
        int rows = base + (i < rem);
        counts[i] = rows * n;
        displs[i] = off;
        off += counts[i];
    }
    int myrows = counts[rank] / n;
    double *Aloc = malloc((size_t)(counts[rank] > 0 ? counts[rank] : 1) * sizeof(double));
    double *Cloc = malloc((size_t)(counts[rank] > 0 ? counts[rank] : 1) * sizeof(double));

    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();
    MPI_Scatterv(A, counts, displs, MPI_DOUBLE, Aloc, counts[rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(B, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    double tc0 = MPI_Wtime();
    mm_block(Aloc, B, Cloc, myrows, n);
    double tc1 = MPI_Wtime();

    MPI_Gatherv(Cloc, counts[rank], MPI_DOUBLE, C, counts, displs, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    double t1 = MPI_Wtime();

    double tcomp = tc1 - tc0, tcomp_max, ttot = t1 - t0, ttot_max;
    MPI_Reduce(&tcomp, &tcomp_max, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&ttot, &ttot_max, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        if (out) write_mat(out, C, n);
        printf("mpi_c,%d,%d,%.6f,%.6f,%.10e\n", size, n, tcomp_max, ttot_max, checksum(C, n));
    }
    MPI_Finalize();
    return 0;
}