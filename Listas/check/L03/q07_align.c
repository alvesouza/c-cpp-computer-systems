/* L03 Q7-Q8 (CS:APP 3e PP 3.44 and 3.45): offsets, sizes and alignments.
   'long' is written 'long long' (MinGW is LLP64); every other type matches x86-64 Linux. */
#include <stddef.h>
#include <stdio.h>
#define long long long

struct P1 { short i; int c; int *j; short *d; };
struct P2 { int i[2]; char c[8]; short s[4]; long *j; };
struct P3 { long w[2]; int *c[2]; };
struct P4 { char w[16]; char *c[2]; };
struct P5 { struct P4 a[2]; struct P1 t; };

struct rec  { int *a; float b; char c; short d; long e; double f; int g; char *h; };
struct rec2 { int *a; char *h; double f; long e; float b; int g; short d; char c; };

#define O(T, m) printf(" %s=%zu", #m, offsetof(struct T, m))
#define END(T) printf("  | size=%zu align=%zu\n", sizeof(struct T), _Alignof(struct T))

int main(void) {
    printf("P1:"); O(P1,i); O(P1,c); O(P1,j); O(P1,d); END(P1);
    printf("P2:"); O(P2,i); O(P2,c); O(P2,s); O(P2,j); END(P2);
    printf("P3:"); O(P3,w); O(P3,c); END(P3);
    printf("P4:"); O(P4,w); O(P4,c); END(P4);
    printf("P5:"); O(P5,a); O(P5,t); END(P5);
    printf("rec:"); O(rec,a); O(rec,b); O(rec,c); O(rec,d); O(rec,e); O(rec,f); O(rec,g); O(rec,h); END(rec);
    printf("rec2:"); O(rec2,a); O(rec2,h); O(rec2,f); O(rec2,e); O(rec2,b); O(rec2,g); O(rec2,d); O(rec2,c); END(rec2);
    return 0;
}
