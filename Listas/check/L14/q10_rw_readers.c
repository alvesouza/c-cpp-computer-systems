/* L14 Q10 (CS:APP 3e Homework 12.19): readers-writers with STRONG reader priority:
   a writer leaving its critical section always restarts waiting readers if any exist.
   Technique: "passing the baton" -- one mutex semaphore guards all counters; a thread that must
   wait records itself and sleeps on a private-class semaphore; the leaving thread decides who runs
   next and hands over the right to enter (updating the counters on the woken threads' behalf).
   POSIX threads + unnamed POSIX semaphores. Runs on Linux; also builds with MinGW-w64 winpthreads. */
#include <assert.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>

static sem_t mutex;           /* = 1, protects every counter below */
static sem_t rsem, wsem;      /* = 0, where waiting readers / writers sleep */
static int readcnt;           /* readers inside the critical section */
static int writing;           /* 1 while a writer is inside */
static int rwait, wwait;      /* readers / writers blocked on rsem / wsem */

static void reader_enter(void) {
    sem_wait(&mutex);
    if (writing) { rwait++; sem_post(&mutex); sem_wait(&rsem); }  /* readcnt raised by the waker */
    else { readcnt++; sem_post(&mutex); }
}
static void reader_exit(void) {
    sem_wait(&mutex);
    if (--readcnt == 0 && wwait > 0) { wwait--; writing = 1; sem_post(&wsem); }
    sem_post(&mutex);
}
static void writer_enter(void) {
    sem_wait(&mutex);
    if (writing || readcnt > 0) { wwait++; sem_post(&mutex); sem_wait(&wsem); }  /* writing set by waker */
    else { writing = 1; sem_post(&mutex); }
}
static void writer_exit(void) {
    sem_wait(&mutex);
    writing = 0;
    if (rwait > 0) {                       /* readers first, always */
        int k = rwait; rwait = 0; readcnt += k;
        while (k--) sem_post(&rsem);
    } else if (wwait > 0) { wwait--; writing = 1; sem_post(&wsem); }
    sem_post(&mutex);
}

/* ---- test harness: invariants checked inside the critical sections ---- */
static int in_readers, in_writers;          /* guarded by chk */
static long reads, writes, shared_value;
static pthread_mutex_t chk = PTHREAD_MUTEX_INITIALIZER;
enum { NR = 6, NW = 3, ITERS = 20000 };

static void *reader(void *arg) {
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        reader_enter();
        pthread_mutex_lock(&chk); in_readers++; assert(in_writers == 0); reads++; pthread_mutex_unlock(&chk);
        pthread_mutex_lock(&chk); in_readers--; pthread_mutex_unlock(&chk);
        reader_exit();
    }
    return NULL;
}
static void *writer(void *arg) {
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        writer_enter();
        pthread_mutex_lock(&chk); in_writers++; assert(in_writers == 1 && in_readers == 0); writes++; pthread_mutex_unlock(&chk);
        shared_value++;                     /* plain write: only safe if the protocol excludes everyone */
        pthread_mutex_lock(&chk); in_writers--; pthread_mutex_unlock(&chk);
        writer_exit();
    }
    return NULL;
}

int main(void) {
    sem_init(&mutex, 0, 1); sem_init(&rsem, 0, 0); sem_init(&wsem, 0, 0);
    pthread_t t[NR + NW];
    for (int i = 0; i < NR; i++) pthread_create(&t[i], NULL, reader, NULL);
    for (int i = 0; i < NW; i++) pthread_create(&t[NR + i], NULL, writer, NULL);
    for (int i = 0; i < NR + NW; i++) pthread_join(t[i], NULL);
    printf("reads=%ld writes=%ld shared_value=%ld (expected %d)\n", reads, writes, shared_value, NW * ITERS);
    return !(reads == (long)NR * ITERS && writes == (long)NW * ITERS && shared_value == (long)NW * ITERS);
}
