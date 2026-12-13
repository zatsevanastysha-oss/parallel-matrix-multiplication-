#include <pthread.h>
#include "common.h"

/** Задача для потока */
typedef struct { const double *A, *B; double *C; int n, r0, r1; } task_t;

/** Главная функция. Сдвигаем указатель на первую строку r0 и считаем (r1 - r0) строк */
static void *worker(void *p) {
    task_t *t = p;
    mm_block(t->A + (size_t)t->r0 * t->n, t->B,
             t->C + (size_t)t->r0 * t->n, t->r1 - t->r0, t->n);
    return NULL;
}


int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s T N | T A B C\n", argv[0]); return 1; }
    int T = atoi(argv[1]), n; /*Т - число потоков*/
    double *A, *B; const char *out;
    load_inputs(argc, argv, 2, &n, &A, &B, &out);
    double *C = malloc((size_t)n * n * sizeof(double));
    if (T > n) T = n;                       /* потоков не больше строк */

    pthread_t *th = malloc(T * sizeof(pthread_t));
    task_t *tk = malloc(T * sizeof(task_t));
    int base = n / T, rem = n % T, r = 0; /*равномерное распределение строк между потоками*/

    double t0 = wall_time(); /*время*/
    for (int i = 0; i < T; i++) {
        int rows = base + (i < rem); /*первые rem потоков получают по одной строке больше*/
        tk[i] = (task_t){A, B, C, n, r, r + rows};
        r += rows;
        pthread_create(&th[i], NULL, worker, &tk[i]); /*пуск потока*/
    }
    for (int i = 0; i < T; i++) pthread_join(th[i], NULL); /*ждем*/
    double t1 = wall_time();

    if (out) write_mat(out, C, n); /*сохраняем результат*/
    printf("pthreads,%d,%d,%.6f,%.6f,%.10e\n", T, n, t1 - t0, t1 - t0, checksum(C, n));
    return 0;
}