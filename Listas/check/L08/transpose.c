/* L08 Q10 (CS:APP 3e HW 6.45): naive vs blocked transpose of a dim x dim int matrix.
 * Build: gcc -std=c17 -O2 -Wall -Wextra -o transpose transpose.c
 * Run:   ./transpose [dim]      (default 2048; prints the median of 7 runs per variant, in ms)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void transpose(int *dst, int *src, int dim)          /* the book's version */
{
    for (int i = 0; i < dim; i++)
        for (int j = 0; j < dim; j++)
            dst[j * dim + i] = src[i * dim + j];
}

/* Same result, processed in bs x bs tiles so the tile rows of src and dst stay cached. */
static void transpose_blocked(int *dst, int *src, int dim, int bs)
{
    for (int ii = 0; ii < dim; ii += bs)
        for (int jj = 0; jj < dim; jj += bs) {
            int iend = ii + bs < dim ? ii + bs : dim;
            int jend = jj + bs < dim ? jj + bs : dim;
            for (int i = ii; i < iend; i++)
                for (int j = jj; j < jend; j++)
                    dst[j * dim + i] = src[i * dim + j];
        }
}

static double now_ms(void)
{
    /* clock(): wall time on Windows (msvcrt/UCRT), CPU time on Linux; both fine single-threaded */
    return 1e3 * (double)clock() / CLOCKS_PER_SEC;
}

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv)
{
    int dim = argc > 1 ? atoi(argv[1]) : 2048;
    size_t n = (size_t)dim * dim;
    int *src = malloc(n * sizeof *src), *ref = malloc(n * sizeof *ref), *dst = malloc(n * sizeof *dst);
    if (!src || !ref || !dst) return 1;
    for (size_t k = 0; k < n; k++) src[k] = (int)(k * 2654435761u);
    transpose(ref, src, dim);

    const int bss[] = {0, 8, 16, 32, 64};   /* 0 = naive */
    printf("dim = %d\n", dim);
    for (size_t v = 0; v < sizeof bss / sizeof bss[0]; v++) {
        double t[7];
        for (int r = 0; r < 7; r++) {
            memset(dst, 0, n * sizeof *dst);
            double t0 = now_ms();
            if (bss[v] == 0) transpose(dst, src, dim);
            else transpose_blocked(dst, src, dim, bss[v]);
            t[r] = now_ms() - t0;
        }
        qsort(t, 7, sizeof t[0], cmp);
        int ok = memcmp(dst, ref, n * sizeof *dst) == 0;
        if (bss[v] == 0) printf("naive       : median %8.2f ms (min %8.2f, max %8.2f) %s\n", t[3], t[0], t[6], ok ? "ok" : "WRONG");
        else printf("blocked %3d : median %8.2f ms (min %8.2f, max %8.2f) %s\n", bss[v], t[3], t[0], t[6], ok ? "ok" : "WRONG");
    }
    free(src); free(ref); free(dst);
    return 0;
}
