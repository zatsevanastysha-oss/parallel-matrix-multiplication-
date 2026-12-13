#!/bin/bash
#SBATCH -J mm_threads
#SBATCH -p cascade
#SBATCH -N 1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=48
#SBATCH --hint=nomultithread
#SBATCH --exclusive
#SBATCH -t 02:00:00
#SBATCH -o threads_%j.log

set -e

module purge
module load compiler/gcc/11.2.0

cd "$SLURM_SUBMIT_DIR"

N=${N:-4096}
REPS=${REPS:-3}

export OMP_PROC_BIND=close
export OMP_PLACES=cores
export OMP_DYNAMIC=FALSE

RESULT="results_threads_${N}_${SLURM_JOB_ID}.csv"

echo "impl,p,n,t_compute,t_total,checksum" > "$RESULT"

for p in 1 2 4 8 16 24 32 48; do
    for r in $(seq "$REPS"); do
        srun -n1 -c48 --cpu-bind=cores ./mm_pthreads "$p" "$N" >> "$RESULT"
        srun -n1 -c48 --cpu-bind=cores ./mm_omp "$p" "$N" >> "$RESULT"
    done
    echo "done p=$p"
done
