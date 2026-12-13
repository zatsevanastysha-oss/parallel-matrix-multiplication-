#!/bin/bash
#SBATCH -J mm_mpi
#SBATCH -p cascade
#SBATCH -N 3
#SBATCH --ntasks=112
#SBATCH --ntasks-per-node=48
#SBATCH --cpus-per-task=1
#SBATCH --hint=nomultithread
#SBATCH --exclusive
#SBATCH -t 02:00:00
#SBATCH -o mpi_%j.log

set -e

cd "$SLURM_SUBMIT_DIR"

N=${N:-4096}
REPS=${REPS:-3}

export OMP_NUM_THREADS=1
export MKL_NUM_THREADS=1
export OPENBLAS_NUM_THREADS=1
export MKL_DYNAMIC=FALSE

RESULT="results_mpi_${N}_${SLURM_JOB_ID}.csv"

echo "impl,p,n,t_compute,t_total,checksum" > "$RESULT"

(
    module purge
    module load compiler/gcc/11.2.0
    module load mpi/openmpi/4.1.6/gcc/11

    for p in 1 2 4 8 16 28 56 84 112; do
        for r in $(seq "$REPS"); do
            mpirun -np "$p" --map-by core --bind-to core ./mm_mpi "$N" >> "$RESULT"
        done
        echo "done mpi_c p=$p"
    done
)

(
    module purge
    module load python/intel3

    export I_MPI_HYDRA_BOOTSTRAP=slurm
    export I_MPI_PIN=1
    export I_MPI_PIN_DOMAIN=core

    for p in 1 2 4 8 16 28 56 84 112; do
        for r in $(seq "$REPS"); do
            /opt/software/intel/intelpython3/bin/mpirun -np "$p" -ppn 48 python3 mm_mpi.py "$N" >> "$RESULT"
        done
        echo "done mpi_py p=$p"
    done
)
