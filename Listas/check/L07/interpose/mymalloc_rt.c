/* Linux only: not built on Windows (no dlfcn.h); syntax-checked against a stub dlfcn.h. */
/* mymalloc_rt.c: gcc -shared -fPIC -o mymalloc.so mymalloc_rt.c -ldl
   run:           LD_PRELOAD=./mymalloc.so ./prog                       */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <unistd.h>

static long n_malloc, n_free;

void *malloc(size_t size) {
    static void *(*real)(size_t);
    if (!real) real = (void *(*)(size_t))dlsym(RTLD_NEXT, "malloc");
    n_malloc++;
    return real(size);
}

void free(void *ptr) {
    static void (*real)(void *);
    if (!real) real = (void (*)(void *))dlsym(RTLD_NEXT, "free");
    if (ptr) n_free++;
    real(ptr);
}

static void put_long(long v) {            /* no stdio: stdio may call malloc */
    char buf[24]; int i = sizeof buf;
    do { buf[--i] = (char)('0' + v % 10); v /= 10; } while (v);
    write(2, buf + i, sizeof buf - (size_t)i);
}

__attribute__((destructor)) static void report(void) {
    write(2, "run-time: malloc=", 17); put_long(n_malloc);
    write(2, " free=", 6);             put_long(n_free);
    write(2, "\n", 1);
}
