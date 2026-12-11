/* mymalloc_rt.c --- run-time wrappers (CS:APP 3e §7.13.3). Linux/WSL only:
       gcc -shared -fPIC -o build/mymalloc.so interpose/mymalloc_rt.c -ldl
       LD_PRELOAD=./build/mymalloc.so ./build/prog
   TODO (Task 5c): same counters and report, prefixed "run-time:", printed from a destructor
   with write(2): printf may call malloc and re-enter this wrapper. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stddef.h>

void *malloc(size_t size)
{
    static void *(*real)(size_t);
    if (!real)
        real = (void *(*)(size_t))dlsym(RTLD_NEXT, "malloc");
    return real(size);
}

void free(void *ptr)
{
    static void (*real)(void *);
    if (!real)
        real = (void (*)(void *))dlsym(RTLD_NEXT, "free");
    real(ptr);
}
