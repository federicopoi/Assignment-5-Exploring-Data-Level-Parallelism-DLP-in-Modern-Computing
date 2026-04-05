#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <arm_neon.h>

#define N 100000000
#define RUNS 5

void scalar_add(float *A, float *B, float *C, int n) {
    for (int i = 0; i < n; i++) {
        C[i] = A[i] + B[i];
    }
}

void neon_add(float *A, float *B, float *C, int n) {
    int i;
    for (i = 0; i <= n - 4; i += 4) {
        float32x4_t va = vld1q_f32(&A[i]);
        float32x4_t vb = vld1q_f32(&B[i]);
        float32x4_t vc = vaddq_f32(va, vb);
        vst1q_f32(&C[i], vc);
    }
    for (; i < n; i++) {
        C[i] = A[i] + B[i];
    }
}

double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

int main() {
    printf("========================================\n");
    printf("Scalar vs NEON SIMD Array Addition\n");
    printf("Array size: %d elements (%.1f MB per array)\n",
           N, (double)N * sizeof(float) / (1024 * 1024));
    printf("========================================\n\n");

    float *A = (float *)malloc(N * sizeof(float));
    float *B = (float *)malloc(N * sizeof(float));
    float *C_scalar = (float *)malloc(N * sizeof(float));
    float *C_simd   = (float *)malloc(N * sizeof(float));

    srand(42);
    for (int i = 0; i < N; i++) {
        A[i] = (float)rand() / RAND_MAX;
        B[i] = (float)rand() / RAND_MAX;
    }

    double scalar_total = 0;
    for (int r = 0; r < RUNS; r++) {
        double t0 = get_time_ms();
        scalar_add(A, B, C_scalar, N);
        double t1 = get_time_ms();
        scalar_total += (t1 - t0);
    }
    double scalar_avg = scalar_total / RUNS;

    double simd_total = 0;
    for (int r = 0; r < RUNS; r++) {
        double t0 = get_time_ms();
        neon_add(A, B, C_simd, N);
        double t1 = get_time_ms();
        simd_total += (t1 - t0);
    }
    double simd_avg = simd_total / RUNS;

    int errors = 0;
    for (int i = 0; i < N; i++) {
        if (C_scalar[i] != C_simd[i]) errors++;
    }

    printf("Results (average of %d runs):\n", RUNS);
    printf("  Scalar:  %.2f ms\n", scalar_avg);
    printf("  NEON:    %.2f ms\n", simd_avg);
    printf("  Speedup: %.2fx\n", scalar_avg / simd_avg);
    printf("\nCorrectness: %s (%d mismatches)\n",
           errors == 0 ? "PASS" : "FAIL", errors);
    printf("\nSample output (first 4 elements):\n");
    for (int i = 0; i < 4; i++) {
        printf("  C[%d] = %.6f + %.6f = %.6f\n", i, A[i], B[i], C_simd[i]);
    }

    free(A); free(B); free(C_scalar); free(C_simd);
    printf("\n========================================\n");
    return 0;
}
