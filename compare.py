import sys, numpy as np

def read(fn):
    with open(fn, 'rb') as f:
        n = int(np.fromfile(f, dtype=np.int32, count=1)[0])
        return np.fromfile(f, dtype=np.float64, count=n*n).reshape(n, n)

a, b = read(sys.argv[1]), read(sys.argv[2])
ok = a.shape == b.shape and np.allclose(a, b, rtol=1e-9, atol=1e-10)
err = np.max(np.abs(a - b)) if a.shape == b.shape else float('inf')
print(f"{'OK  ' if ok else 'FAIL'} max_abs_err={err:.2e}")
sys.exit(0 if ok else 1)