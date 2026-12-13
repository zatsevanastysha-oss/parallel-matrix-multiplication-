CFLAGS = -O3 -march=native -std=gnu11
all: mm_pthreads mm_omp mm_mpi
mm_pthreads: mm_pthreads.c common.h
	gcc $(CFLAGS) -pthread $< -o $@
mm_omp: mm_omp.c common.h
	gcc $(CFLAGS) -fopenmp $< -o $@
mm_mpi: mm_mpi.c common.h
	mpicc $(CFLAGS) $< -o $@
clean:
	rm -f mm_pthreads mm_omp mm_mpi out.bin