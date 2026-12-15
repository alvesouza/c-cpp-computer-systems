/* L09: a debugging allocator on top of malloc (CS 61 Pset 1 shape), used in the solution of Q11.
   Detects invalid (wild) frees, double frees, boundary writes and leaks without ever
   reading memory that has been returned to the underlying allocator.
   Build: gcc -std=c17 -O2 -Wall dbg_alloc.c -o dbg_alloc */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CANARY   0xC5u               /* byte value written just past each payload */
#define NCANARY  8
#define QUARANTINE 64                /* recently freed payloads kept unreleased */

typedef struct meta {                /* 48 bytes: payload stays 16-byte aligned */
    size_t size;
    const char *file;
    long line;
    struct meta *prev, *next;        /* active list: leak report + membership test */
    uint64_t pad;
} meta;

static meta *active;                 /* doubly linked list of live allocations */
static void *quarantine[QUARANTINE]; /* ring of freed payload pointers */
static int qhead;

/* dbg_malloc: malloc(sz) recording file:line; NULL on failure or overflow. */
void *dbg_malloc(size_t sz, const char *file, long line)
{
    if (sz > SIZE_MAX - sizeof(meta) - NCANARY) return NULL;     /* overflow guard */
    meta *m = malloc(sizeof(meta) + sz + NCANARY);
    if (!m) return NULL;
    *m = (meta){sz, file, line, NULL, active, 0};
    if (active) active->prev = m;
    active = m;
    memset((char *)(m + 1) + sz, CANARY, NCANARY);
    return m + 1;
}

static int in_list(const meta *m)
{
    for (const meta *a = active; a; a = a->next)   /* ponytail: O(live) scan; hash set if slow */
        if (a == m) return 1;
    return 0;
}

static int in_quarantine(const void *p)
{
    for (int i = 0; i < QUARANTINE; i++)
        if (quarantine[i] == p) return 1;
    return 0;
}

/* dbg_free: classify and report bad frees; release good ones through the quarantine. */
void dbg_free(void *p, const char *file, long line)
{
    if (!p) return;
    meta *m = (meta *)p - 1;
    if (!in_list(m)) {               /* decided before touching *m */
        fprintf(stdout, "%s:%ld: %s free of %p\n", file, line,
                in_quarantine(p) ? "double" : "invalid", p);
        return;
    }
    for (int i = 0; i < NCANARY; i++)
        if (((unsigned char *)p)[m->size + i] != CANARY) {
            fprintf(stdout, "%s:%ld: boundary write past %p (allocated at %s:%ld)\n",
                    file, line, p, m->file, m->line);
            break;
        }
    if (m->prev) m->prev->next = m->next; else active = m->next;
    if (m->next) m->next->prev = m->prev;
    if (quarantine[qhead])           /* oldest quarantined block really goes back */
        free((meta *)quarantine[qhead] - 1);
    quarantine[qhead] = p;
    qhead = (qhead + 1) % QUARANTINE;
}

void dbg_leak_report(void)
{
    for (const meta *a = active; a; a = a->next)
        printf("LEAK CHECK: %s:%ld: allocated object %p with size %zu\n",
               a->file, a->line, (void *)(a + 1), a->size);
}

#define MALLOC(sz) dbg_malloc((sz), __FILE__, __LINE__)
#define FREE(p)    dbg_free((p), __FILE__, __LINE__)

int main(void)
{
    char *a = MALLOC(10), *b = MALLOC(20), *c = MALLOC(30);
    int x;
    printf("payload alignment mod 16: %d\n", (int)((uintptr_t)a % 16));
    FREE(a);
    FREE(a);                         /* double free */
    FREE(&x);                        /* invalid free (stack address) */
    FREE(b + 4);                     /* invalid free (inside a live block) */
    b[20] = 'X';                     /* one past the end */
    FREE(b);                         /* boundary write reported, block still freed */
    dbg_leak_report();               /* c was never freed */
    FREE(c);
    return 0;
}
