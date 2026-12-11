/* vector.h --- the CS:APP 3e §7.6.2 example library (libvector), usable from C and C++. */
#ifndef VECTOR_H
#define VECTOR_H
#ifdef __cplusplus
extern "C" {
#endif

/* z[i] = x[i] + y[i] for 0 <= i < n. Increments addcnt. */
void addvec(const int *x, const int *y, int *z, int n);
/* z[i] = x[i] * y[i] for 0 <= i < n. Increments multcnt. */
void multvec(const int *x, const int *y, int *z, int n);

extern int addcnt;   /* calls to addvec so far: a global the library defines (GOT access in PIC) */
extern int multcnt;

#ifdef __cplusplus
}
#endif
#endif
