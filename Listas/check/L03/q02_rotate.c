/* L03 Q2 (Gustedt, Modern C, ch. 11, Exs 1): rotate the values of three objects cyclically. */
#include <assert.h>
#include <stdio.h>

/* Shifts the values cyclically: *p0 <- *p1 <- *p2 <- old *p0, i.e. (a,b,c) -> (b,c,a).
   All three pointers must point to valid double objects; aliasing among them is allowed. */
void double_rotate(double *p0, double *p1, double *p2) {
    double tmp = *p0;
    *p0 = *p1;
    *p1 = *p2;
    *p2 = tmp;
}

int main(void) {
    double a = 1.0, b = 2.0, c = 3.0;
    double_rotate(&a, &b, &c);
    printf("%g %g %g\n", a, b, c);
    assert(a == 2.0 && b == 3.0 && c == 1.0);
    double_rotate(&a, &a, &c);          /* aliasing: (2,2,1) -> (2,1,2): a=a, a=c, c=old a */
    printf("%g %g\n", a, c);
    assert(a == 1.0 && c == 2.0);
    return 0;
}
