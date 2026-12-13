#include <omp.h>
#include "common.h"

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s T N | T A B C\n", argv[0]); return 1; }
    int T = atoi(argv[1]), n;
    double *A, *B; const char *out;
    load_inputs(argc, argv, 2, &n, &A, &B, &out);
    double *C = malloc((size_t)n * n * sizeof(double));
    omp_set_num_threads(T);

    double t0 = omp_get_wtime();
    #pragma omp parallel for schedule(static)
    for (int i = 0; i < n; i++) {
        double *c = C + (size_t)i * n;
        for (int j = 0; j < n; j++) c[j] = 0.0;
        for (int k = 0; k < n; k++) {
            double a = A[(size_t)i * n + k];
            const double *b = B + (size_t)k * n;
            for (int j = 0; j < n; j++) c[j] += a * b[j];
        }
    }
    double t1 = omp_get_wtime();

    if (out) write_mat(out, C, n);
    printf("openmp,%d,%d,%.6f,%.6f,%.10e\n", T, n, t1 - t0, t1 - t0, checksum(C, n));
    return 0;
}