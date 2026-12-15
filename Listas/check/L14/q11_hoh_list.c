/* L14 Q11 (OSTEP Ch. 29 homework (Code), Q4): the single-lock list of OSTEP Fig. 29.8 versus a
   hand-over-hand (lock-coupling) list with one mutex per node. Each thread does LOOKUPS lookups of
   pseudo-random keys (half present, half absent) and INSERTS head insertions on a list prefilled
   with N keys; every lookup result is checked. Prints the time per configuration.
   Build: gcc -std=c17 -O2 -Wall -Wextra -pthread q11_hoh_list.c -o q11_hoh_list
   Usage: q11_hoh_list [N] [LOOKUPS] [INSERTS]      (defaults 1000 20000 100)               */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* ---- OSTEP Fig. 29.7/29.8: one lock for the whole list ---- */
typedef struct __node_t { int key; struct __node_t *next; } node_t;
typedef struct __list_t { node_t *head; pthread_mutex_t lock; } list_t;

void List_Init(list_t *L) { L->head = NULL; pthread_mutex_init(&L->lock, NULL); }

int List_Insert(list_t *L, int key) {
    node_t *new = malloc(sizeof(node_t));          /* synchronization not needed */
    if (new == NULL) { perror("malloc"); return -1; }
    new->key = key;
    pthread_mutex_lock(&L->lock);                 /* just lock critical section */
    new->next = L->head;
    L->head = new;
    pthread_mutex_unlock(&L->lock);
    return 0;
}

int List_Lookup(list_t *L, int key) {
    int rv = -1;
    pthread_mutex_lock(&L->lock);
    node_t *curr = L->head;
    while (curr) {
        if (curr->key == key) { rv = 0; break; }
        curr = curr->next;
    }
    pthread_mutex_unlock(&L->lock);
    return rv;
}

/* ---- hand-over-hand: a lock for the head pointer plus one per node ---- */
typedef struct hnode { int key; struct hnode *next; pthread_mutex_t lock; } hnode_t;
typedef struct { hnode_t *head; pthread_mutex_t lock; } hlist_t;

void HList_Init(hlist_t *L) { L->head = NULL; pthread_mutex_init(&L->lock, NULL); }

/* Insert at the head: only the head pointer changes, so only the list lock is needed. Nodes are
   never removed, so a traverser holding a node's lock can always follow its next pointer. */
int HList_Insert(hlist_t *L, int key) {
    hnode_t *new = malloc(sizeof *new);
    if (new == NULL) { perror("malloc"); return -1; }
    new->key = key;
    pthread_mutex_init(&new->lock, NULL);
    pthread_mutex_lock(&L->lock);
    new->next = L->head;
    L->head = new;
    pthread_mutex_unlock(&L->lock);
    return 0;
}

/* Lookup with lock coupling: lock the next node before releasing the current one. */
int HList_Lookup(hlist_t *L, int key) {
    pthread_mutex_lock(&L->lock);
    hnode_t *curr = L->head;
    if (curr) pthread_mutex_lock(&curr->lock);
    pthread_mutex_unlock(&L->lock);
    while (curr) {
        if (curr->key == key) { pthread_mutex_unlock(&curr->lock); return 0; }
        hnode_t *next = curr->next;
        if (next) pthread_mutex_lock(&next->lock);
        pthread_mutex_unlock(&curr->lock);
        curr = next;
    }
    return -1;
}

/* ---- benchmark ---- */
static int N = 1000, LOOKUPS = 20000, INSERTS = 100;
static list_t L1;
static hlist_t L2;
static int use_hoh;

typedef struct { unsigned seed; int tid; long errors; } targ_t;

static void *worker(void *p) {
    targ_t *a = p;
    for (int i = 0; i < LOOKUPS; i++) {
        a->seed = a->seed * 1103515245u + 12345u;
        int k = (int)((a->seed >> 8) % (unsigned)(2 * N));   /* keys 0..N-1 present, N..2N-1 absent */
        int r = use_hoh ? HList_Lookup(&L2, k) : List_Lookup(&L1, k);
        if (r != (k < N ? 0 : -1)) a->errors++;
        if (i % (LOOKUPS / INSERTS) == 0) {                  /* new keys are negative: never looked up */
            int nk = -1 - (a->tid * INSERTS + i / (LOOKUPS / INSERTS));
            if ((use_hoh ? HList_Insert(&L2, nk) : List_Insert(&L1, nk)) != 0) a->errors++;
        }
    }
    return NULL;
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    if (argc > 1) N = atoi(argv[1]);
    if (argc > 2) LOOKUPS = atoi(argv[2]);
    if (argc > 3) INSERTS = atoi(argv[3]);
    long total_errors = 0;
    printf("N=%d keys, %d lookups and %d inserts per thread\n", N, LOOKUPS, INSERTS);
    for (use_hoh = 0; use_hoh <= 1; use_hoh++) {
        for (int T = 1; T <= 8; T *= 2) {
            List_Init(&L1); HList_Init(&L2);
            for (int k = N - 1; k >= 0; k--) { List_Insert(&L1, k); HList_Insert(&L2, k); }
            pthread_t th[8]; targ_t a[8];
            double t0 = now();
            for (int i = 0; i < T; i++) {
                a[i] = (targ_t){ .seed = 12345u + (unsigned)i, .tid = i, .errors = 0 };
                pthread_create(&th[i], NULL, worker, &a[i]);
            }
            for (int i = 0; i < T; i++) { pthread_join(th[i], NULL); total_errors += a[i].errors; }
            double dt = now() - t0;
            printf("%-14s T=%d: %8.3f s total, %7.1f ns per lookup per thread\n",
                   use_hoh ? "hand-over-hand" : "single lock", T, dt, dt * 1e9 / LOOKUPS);
            /* lists are leaked on purpose between rounds: memory is reclaimed at exit */
        }
    }
    printf("every lookup returned the expected result: %s\n", total_errors ? "NO" : "yes");
    return total_errors != 0;
}
