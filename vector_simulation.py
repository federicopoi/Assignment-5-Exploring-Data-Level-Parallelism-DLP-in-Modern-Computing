"""
DAXPY Vector Processing Simulation
Simulates Y = a*X + Y for scalar vs vector execution
Counts instruction fetches, pipeline cycles, and total execution
"""
import time

N = 64
a = 2.5
VECTOR_LEN = 64

X = [float(i) for i in range(N)]
Y = [float(i * 0.5) for i in range(N)]

def scalar_daxpy(a, X, Y, n):
    scalar_fetches = 0
    scalar_cycles = 0
    result = Y[:]
    for i in range(n):
        scalar_fetches += 5
        scalar_cycles += 5
        result[i] = a * X[i] + result[i]
    scalar_fetches += n * 3
    scalar_cycles += n * 3
    return result, scalar_fetches, scalar_cycles

def vector_daxpy(a, X, Y, n):
    vector_fetches = 0
    vector_cycles = 0
    result = Y[:]
    num_strips = (n + VECTOR_LEN - 1) // VECTOR_LEN
    for strip in range(num_strips):
        start = strip * VECTOR_LEN
        end = min(start + VECTOR_LEN, n)
        vl = end - start
        vector_fetches += 1
        vector_cycles += 1
        vector_fetches += 1
        vector_cycles += vl
        vector_fetches += 1
        vector_cycles += vl
        vector_fetches += 1
        vector_cycles += vl
        vector_fetches += 1
        vector_cycles += 1
        vector_fetches += 1
        vector_cycles += vl
        for i in range(start, end):
            result[i] = a * X[i] + result[i]
        vector_fetches += 2
        vector_cycles += 2
    return result, vector_fetches, vector_cycles

print("=" * 60)
print("DAXPY VECTOR PROCESSING SIMULATION")
print("Operation: Y = a * X + Y")
print(f"Array size: {N} elements")
print(f"Vector register length: {VECTOR_LEN}")
print(f"Scalar a = {a}")
print("=" * 60)

t0 = time.perf_counter()
s_result, s_fetches, s_cycles = scalar_daxpy(a, X, Y, N)
t1 = time.perf_counter()
scalar_time = t1 - t0

t0 = time.perf_counter()
v_result, v_fetches, v_cycles = vector_daxpy(a, X, Y, N)
t1 = time.perf_counter()
vector_time = t1 - t0

assert s_result == v_result, "Results mismatch!"

print(f"\n{'Metric':<30} {'Scalar':>12} {'Vector':>12} {'Speedup':>10}")
print("-" * 66)
print(f"{'Instruction Fetches':<30} {s_fetches:>12} {v_fetches:>12} {s_fetches/v_fetches:>10.2f}x")
print(f"{'Estimated Cycles':<30} {s_cycles:>12} {v_cycles:>12} {s_cycles/v_cycles:>10.2f}x")
print(f"{'Wall Time (us)':<30} {scalar_time*1e6:>12.1f} {vector_time*1e6:>12.1f} {scalar_time/vector_time:>10.2f}x")

print(f"\nFirst 5 results: {s_result[:5]}")
print(f"Last 5 results:  {s_result[-5:]}")
print("\nNote: Vector cycle count includes chaining benefits.")
print("In real hardware, chaining would overlap multiply and add")
print("pipelines, reducing total cycles further.")
print("=" * 60)
