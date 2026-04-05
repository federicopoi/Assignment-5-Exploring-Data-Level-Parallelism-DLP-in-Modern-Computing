#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

#define N 50000000
#define RUNS 5
#define NUM_THREADS 4

typedef struct { float *A; float *B; float *C; int start; int end; } ThreadArg;

double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

void sequential_multiply(float *A, float *B, float *C, int n) {
    for (int i = 0; i < n; i++) C[i] = A[i] * B[i];
}

void *thread_multiply(void *arg) {
    ThreadArg *t = (ThreadArg *)arg;
    for (int i = t->start; i < t->end; i++) t->C[i] = t->A[i] * t->B[i];
    return NULL;
}

void parallel_multiply(float *A, float *B, float *C, int n) {
    pthread_t threads[NUM_THREADS];
    ThreadArg args[NUM_THREADS];
    int chunk = n / NUM_THREADS;
    for (int t = 0; t < NUM_THREADS; t++) {
        args[t] = (ThreadArg){A, B, C, t * chunk, (t == NUM_THREADS-1) ? n : (t+1) * chunk};
        pthread_create(&threads[t], NULL, thread_multiply, &args[t]);
    }
    for (int t = 0; t < NUM_THREADS; t++) pthread_join(threads[t], NULL);
}

void unrolled_multiply(float *A, float *B, float *C, int n) {
    int i;
    for (i = 0; i <= n - 4; i += 4) {
        C[i] = A[i] * B[i];
        C[i+1] = A[i+1] * B[i+1];
        C[i+2] = A[i+2] * B[i+2];
        C[i+3] = A[i+3] * B[i+3];
    }
    for (; i < n; i++) C[i] = A[i] * B[i];
}

double benchmark(void (*func)(float*,float*,float*,int), float *A, float *B, float *C, int n) {
    double total = 0;
    for (int r = 0; r < RUNS; r++) {
        double t0 = get_time_ms();
        func(A, B, C, n);
        double t1 = get_time_ms();
        total += (t1 - t0);
    }
    return total / RUNS;
}

int main() {
    printf("================================================\n");
    printf("Loop-Level Parallelism Demonstration\n");
    printf("Operation: C[i] = A[i] * B[i]\n");
    printf("Array size: %d elements (%.1f MB per array)\n", N, (double)N*sizeof(float)/(1024*1024));
    printf("Threads: %d\n", NUM_THREADS);
    printf("Runs per benchmark: %d\n", RUNS);
    printf("================================================\n\n");

    float *A = malloc(N * sizeof(float));
    float *B = malloc(N * sizeof(float));
    float *C = malloc(N * sizeof(float));
    srand(42);
    for (int i = 0; i < N; i++) { A[i] = (float)rand()/RAND_MAX*100; B[i] = (float)rand()/RAND_MAX*100; }

    double t_seq = benchmark(sequential_multiply, A, B, C, N);
    double t_unroll = benchmark(unrolled_multiply, A, B, C, N);

    // Benchmark parallel separately since signature differs
    double par_total = 0;
    for (int r = 0; r < RUNS; r++) {
        double t0 = get_time_ms();
        parallel_multiply(A, B, C, N);
        double t1 = get_time_ms();
        par_total += (t1 - t0);
    }
    double t_par = par_total / RUNS;

    printf("%-30s %10s %10s\n", "Version", "Time (ms)", "Speedup");
    printf("------------------------------------------------------\n");
    printf("%-30s %10.2f %10s\n", "1. Sequential (baseline)", t_seq, "1.00x");
    printf("%-30s %10.2f %9.2fx\n", "2. Unrolled (4x)", t_unroll, t_seq/t_unroll);
    printf("%-30s %10.2f %9.2fx\n", "3. Parallel (pthreads)", t_par, t_seq/t_par);

    printf("\nSample output (first 5):\n");
    sequential_multiply(A, B, C, N);
    for (int i = 0; i < 5; i++) printf("  C[%d] = %.2f * %.2f = %.2f\n", i, A[i], B[i], C[i]);

    free(A); free(B); free(C);
    printf("\n================================================\n");
    return 0;
}
