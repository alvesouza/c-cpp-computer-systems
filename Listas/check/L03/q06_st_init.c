/* L03 Q6 (CS:APP 3e PP 3.41): layout of struct test and the C body of st_init. */
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

struct test {
    short *p;
    struct {
        short x;
        short y;
    } s;
    struct test *next;
};

void st_init(struct test *st) {
    st->s.y  = st->s.x;
    st->p    = &(st->s.y);
    st->next = st;
}

int main(void) {
    printf("p=%zu s.x=%zu s.y=%zu next=%zu sizeof=%zu align=%zu\n",
           offsetof(struct test, p), offsetof(struct test, s.x), offsetof(struct test, s.y),
           offsetof(struct test, next), sizeof(struct test), _Alignof(struct test));
    struct test t = { .s = { 7, 0 } };
    st_init(&t);
    assert(t.s.y == 7 && t.p == &t.s.y && t.next == &t);
    return 0;
}
