#!/usr/bin/env python3
import sys, time
import numpy as np
from mpi4py import MPI

def gen(n, seed):
    return np.random.RandomState(seed).random_sample((n, n)) - 0.5

def read_mat(fn):
    with open(fn, 'rb') as f:
        n = int(np.fromfile(f, dtype=np.int32, count=1)[0])
        return np.fromfile(f, dtype=np.float64, count=n * n).reshape(n, n)

def write_mat(fn, m):
    with open(fn, 'wb') as f:
        np.array([m.shape[0]], dtype=np.int32).tofile(f)
        np.ascontiguousarray(m, dtype=np.float64).tofile(f)

def local_mul(Aloc, B):
    # BLAS-умножение блока строк. Обязательно OMP_NUM_THREADS=1,
    # иначе numpy сам распараллелит и сравнение будет нечестным.
    return Aloc @ B

comm = MPI.COMM_WORLD
rank, size = comm.Get_rank(), comm.Get_size()
args = sys.argv[1:]

A = B = None
out = None
n = 0
if rank == 0:
    if len(args) == 1:
        n = int(args[0]); A = gen(n, 1); B = gen(n, 2)
    elif len(args) == 3:
        A = read_mat(args[0]); B = read_mat(args[1]); n = A.shape[0]; out = args[2]
    else:
        print("usage: mm_mpi.py N | A.bin B.bin C.bin"); comm.Abort(1)
n = comm.bcast(n, root=0)
if rank != 0:
    B = np.empty((n, n), dtype=np.float64)

base, rem = divmod(n, size)
rows = [base + (i < rem) for i in range(size)]
counts = [r * n for r in rows]
displs = [sum(counts[:i]) for i in range(size)]
Aloc = np.empty((rows[rank], n), dtype=np.float64)
C = np.empty((n, n), dtype=np.float64) if rank == 0 else None

comm.Barrier()
t0 = MPI.Wtime()
comm.Scatterv([A, counts, displs, MPI.DOUBLE] if rank == 0 else None, Aloc, root=0)
comm.Bcast(B, root=0)

comm.Barrier()
tc0 = MPI.Wtime()
Cloc = local_mul(Aloc, B) if rows[rank] > 0 else np.empty((0, n))
tc1 = MPI.Wtime()

comm.Gatherv(np.ascontiguousarray(Cloc),
             [C, counts, displs, MPI.DOUBLE] if rank == 0 else None, root=0)
t1 = MPI.Wtime()

tcomp = comm.reduce(tc1 - tc0, op=MPI.MAX, root=0)
ttot = comm.reduce(t1 - t0, op=MPI.MAX, root=0)
if rank == 0:
    if out: write_mat(out, C)
    print(f"mpi_py,{size},{n},{tcomp:.6f},{ttot:.6f},{C.sum():.10e}")