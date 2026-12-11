/* L08 Q11 (original): the three classes of CS:APP Fig. 6.44 matrix multiply, timed.
 * Build: gcc -std=c17 -O2 -Wall -Wextra -o matmul matmul.c
 * Run:   ./matmul [n]      (default 1000; median of 3 runs per version, cycles not measured: ms only)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

static void mm_ijk(int n, const double *A, const double *B, double *C)
{
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            double sum = 0.0;
            for (int k = 0; k < n; k++) sum += A[i * n + k] * B[k * n + j];
            C[i * n + j] += sum;
        }
}

static void mm_jki(int n, const double *A, const double *B, double *C)
{
    for (int j = 0; j < n; j++)
        for (int k = 0; k < n; k++) {
            double r = B[k * n + j];
            for (int i = 0; i < n; i++) C[i * n + j] += A[i * n + k] * r;
        }
}

static void mm_kij(int n, const double *A, const double *B, double *C)
{
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            double r = A[i * n + k];
            for (int j = 0; j < n; j++) C[i * n + j] += r * B[k * n + j];
        }
}

static double now_ms(void)
{
    /* clock(): wall time on Windows (msvcrt/UCRT), CPU time on Linux; both fine single-threaded */
    return 1e3 * (double)clock() / CLOCKS_PER_SEC;
}

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 1000;
    size_t nn = (size_t)n * n;
    double *A = malloc(nn * sizeof *A), *B = malloc(nn * sizeof *B);
    double *C = malloc(nn * sizeof *C), *R = malloc(nn * sizeof *R);
    if (!A || !B || !C || !R) return 1;
    srand(42);
    for (size_t k = 0; k < nn; k++) { A[k] = rand() / (double)RAND_MAX; B[k] = rand() / (double)RAND_MAX; }
    memset(R, 0, nn * sizeof *R);
    mm_ijk(n, A, B, R);

    struct { const char *name; void (*f)(int, const double *, const double *, double *); } v[] = {
        {"ijk (AB)", mm_ijk}, {"jki (AC)", mm_jki}, {"kij (BC)", mm_kij}};
    printf("n = %d\n", n);
    for (int x = 0; x < 3; x++) {
        double t[3];
        double maxerr = 0.0;
        for (int r = 0; r < 3; r++) {
            memset(C, 0, nn * sizeof *C);
            double t0 = now_ms();
            v[x].f(n, A, B, C);
            t[r] = now_ms() - t0;
        }
        for (size_t k = 0; k < nn; k++) maxerr = fmax(maxerr, fabs(C[k] - R[k]));
        double lo = fmin(t[0], fmin(t[1], t[2])), hi = fmax(t[0], fmax(t[1], t[2]));
        double med = t[0] + t[1] + t[2] - lo - hi;
        printf("%s: median %9.1f ms (min %9.1f, max %9.1f), %.3f ns per inner iteration, max |C - C_ijk| = %.1e\n",
               v[x].name, med, lo, hi, med * 1e6 / ((double)nn * n), maxerr);
    }
    free(A); free(B); free(C); free(R);
    return 0;
}
