import numpy as np, os
os.makedirs('tests', exist_ok=True)

def save(fn, m):
    with open(fn, 'wb') as f:
        np.array([m.shape[0]], dtype=np.int32).tofile(f)
        m.astype(np.float64).tofile(f)

rng = np.random.default_rng(42)
cases = {
    'hand3': (np.array([[1,2,3],[4,5,6],[7,8,9]], float),
              np.array([[9,8,7],[6,5,4],[3,2,1]], float)),   # ответ: [[30,24,18],[84,69,54],[138,114,90]]
    'ident5': (rng.random((5,5)), np.eye(5)),
    'n1':     (np.array([[3.0]]), np.array([[4.0]])),
    'odd7':   (rng.random((7,7)) - .5, rng.random((7,7)) - .5),
    'rand64': (rng.random((64,64)) - .5, rng.random((64,64)) - .5),
    'rand100':(rng.random((100,100)) - .5, rng.random((100,100)) - .5),
}
for name, (A, B) in cases.items():
    save(f'tests/{name}_A.bin', A)
    save(f'tests/{name}_B.bin', B)
    save(f'tests/{name}_C.bin', A @ B)   # эталон
print("tests generated:", list(cases))