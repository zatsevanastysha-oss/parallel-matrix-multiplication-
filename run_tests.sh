#!/bin/bash
export OMP_NUM_THREADS=1
fail=0
for A in tests/*_A.bin; do
  t=${A%_A.bin}; B=${t}_B.bin; REF=${t}_C.bin
  for p in 1 2 3 8; do   # p=8 > n для hand3/n1 — проверка граничных случаев
    for impl in "./mm_pthreads $p" "./mm_omp $p" "mpirun --oversubscribe -np $p ./mm_mpi" \
                "mpirun --oversubscribe -np $p python3 mm_mpi.py"; do
      $impl $A $B out.bin > /dev/null || { echo "CRASH: $impl $t"; fail=1; continue; }
      printf "%-45s %-10s " "$impl" "$(basename $t)"
      python3 compare.py out.bin $REF || fail=1
    done
  done
done
exit $fail