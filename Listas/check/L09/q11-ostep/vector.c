/* L09 Q11 (OSTEP Ch. 14 homework, Q8): a realloc-backed vector versus a linked list.
   Usage: vector [n]   (default 10000000 appends; prints realloc calls, moves and timings) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct { int *a; size_t n, cap; size_t reallocs, moves; } vec_t;

/* Append x; grow capacity by doubling with realloc. Returns 0 on success, -1 on failure. */
static int vec_push(vec_t *v, int x) {
    if (v->n == v->cap) {
        size_t cap = v->cap ? 2 * v->cap : 16;
        int *a = realloc(v->a, cap * sizeof *a);
        if (!a) return -1;                    /* old block still valid: no leak */
        v->reallocs++;
        if (a != v->a && v->a) v->moves++;
        v->a = a; v->cap = cap;
    }
    v->a[v->n++] = x;
    return 0;
}

typedef struct node { int x; struct node *next; } node_t;

static double secs(clock_t t0) { return (double)(clock() - t0) / CLOCKS_PER_SEC; }

int main(int argc, char **argv) {
    size_t n = argc > 1 ? strtoull(argv[1], NULL, 10) : 10000000u;
    vec_t v = {0};
    clock_t t0 = clock();
    for (size_t i = 0; i < n; i++) if (vec_push(&v, (int)i)) return 1;
    long long s1 = 0;
    for (size_t i = 0; i < v.n; i++) s1 += v.a[i];
    double tv = secs(t0);

    t0 = clock();
    node_t *head = NULL, **tail = &head;
    for (size_t i = 0; i < n; i++) {
        node_t *q = malloc(sizeof *q);
        if (!q) return 1;
        q->x = (int)i; q->next = NULL; *tail = q; tail = &q->next;
    }
    long long s2 = 0;
    for (node_t *q = head; q; q = q->next) s2 += q->x;
    double tl = secs(t0);

    printf("n=%zu reallocs=%zu moves=%zu cap=%zu sums %s\n", n, v.reallocs, v.moves, v.cap,
           s1 == s2 ? "equal" : "DIFFER");
    printf("vector: %.3f s (append+sum), %zu bytes of payload\n", tv, v.cap * sizeof(int));
    printf("list:   %.3f s (append+sum), %zu bytes of nodes (+ allocator headers)\n", tl,
           n * sizeof(node_t));
    free(v.a);
    while (head) { node_t *q = head->next; free(head); head = q; }
    return 0;
}
