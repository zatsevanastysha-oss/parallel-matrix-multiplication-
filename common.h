#ifndef COMMON_H
#define COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

/*Текущее время в секундах*/
static inline double wall_time(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + 1e-9 * t.tv_nsec;
}

/* Заполняет матрицу m размером n x n случайными значениями */
static inline void gen_mat(double *m, int n, uint64_t seed) {
    uint64_t s = seed * 6364136223846793005ULL + 1442695040888963407ULL;
    for (size_t i = 0; i < (size_t)n * n; i++) {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        m[i] = (double)(s >> 11) / (double)(1ULL << 53) - 0.5;
    }
}

/* Считывает матрицу из файла f, возвращает указатель на массив, size_t чтобы n*n не перепонлился при больших n*/
static inline double *read_mat(const char *f, int *n) {
    FILE *fp = fopen(f, "rb");
    if (!fp) { perror(f); exit(1); }
    int32_t h;
    if (fread(&h, 4, 1, fp) != 1) { fprintf(stderr, "bad header\n"); exit(1); }
    *n = h;
    size_t cnt = (size_t)h * h;
    double *m = malloc(cnt * sizeof(double));
    if (fread(m, sizeof(double), cnt, fp) != cnt) { fprintf(stderr, "bad data\n"); exit(1); }
    fclose(fp);
    return m;
}

/* Записывает матрицу m размером n x n в файл f */
static inline void write_mat(const char *f, const double *m, int n) {
    FILE *fp = fopen(f, "wb");
    if (!fp) { perror(f); exit(1); }
    int32_t h = n;
    fwrite(&h, 4, 1, fp);
    fwrite(m, sizeof(double), (size_t)n * n, fp);
    fclose(fp);
}

/* Вычисляет сумму всех элементов матрицы c размером n x n */
static inline double checksum(const double *c, int n) {
    double s = 0;
    for (size_t i = 0; i < (size_t)n * n; i++) s += c[i];
    return s;
}

/* Умножает `rows` строк A (rows x n) на B (n x n) -> C (rows x n), порядок i-k-j */
static inline void mm_block(const double *A, const double *B, double *C, int rows, int n) {
    for (int i = 0; i < rows; i++) {
        double *c = C + (size_t)i * n;
        for (int j = 0; j < n; j++) c[j] = 0.0;
        for (int k = 0; k < n; k++) {
            double a = A[(size_t)i * n + k];
            const double *b = B + (size_t)k * n;
            for (int j = 0; j < n; j++) c[j] += a * b[j];
        }
    }
}

/* Аргументы: после `base` либо "N", либо "A.bin B.bin C.bin" */
static inline void load_inputs(int argc, char **argv, int base,
                               int *n, double **A, double **B, const char **out) {
    if (argc - base == 1) {
        *n = atoi(argv[base]);
        *A = malloc((size_t)*n * *n * sizeof(double));
        *B = malloc((size_t)*n * *n * sizeof(double));
        gen_mat(*A, *n, 1);
        gen_mat(*B, *n, 2);
        *out = NULL;
    } else if (argc - base == 3) {
        int nb;
        *A = read_mat(argv[base], n);
        *B = read_mat(argv[base + 1], &nb);
        if (nb != *n) { fprintf(stderr, "size mismatch\n"); exit(1); }
        *out = argv[base + 2];
    } else {
        fprintf(stderr, "usage: prog [p] N | prog [p] A.bin B.bin C.bin\n");
        exit(1);
    }
}
#endif