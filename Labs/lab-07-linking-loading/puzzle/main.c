/* Puzzle: predict the link result and the output for each configuration in the README. */
#include <stdio.h>

int count = 1;
void bump(void);
void reset(void);
#ifdef USE_EXTRA
int extra(void);
#endif

int main(void)
{
    bump();
    bump();
    printf("%d\n", count);
    reset();
    printf("%d\n", count);
#ifdef USE_EXTRA
    printf("%d\n", extra());
#endif
    return 0;
}
