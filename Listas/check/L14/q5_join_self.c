/* L14 Q5 (TLPI 29-1): what does pthread_join(pthread_self(), NULL) do, and how to guard it.
   POSIX (pthreads). Runs on Linux; also builds with MinGW-w64 winpthreads on Windows. */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static void *peer(void *arg) { (void)arg; return NULL; }

/* Join tid unless it names the calling thread (TLPI's guard). */
static int join_unless_self(pthread_t tid) {
    if (pthread_equal(tid, pthread_self())) return EDEADLK;
    return pthread_join(tid, NULL);
}

int main(void) {
    int r = pthread_join(pthread_self(), NULL);
    printf("pthread_join(pthread_self()) returned %d (%s); EDEADLK = %d\n", r, strerror(r), EDEADLK);
    pthread_t t;
    pthread_create(&t, NULL, peer, NULL);
    printf("join_unless_self(self) = %d, join_unless_self(peer) = %d\n",
           join_unless_self(pthread_self()), join_unless_self(t));
    return 0;
}
