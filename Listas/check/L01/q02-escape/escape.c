#include <stdio.h>

int main(void)
{
    printf("hello, world\c\n");
    printf("a\qb\yc\%d\n", 1);
    printf("bell\a, vtab\v, formfeed\f, octal\101, hex\x42\n");
    return 0;
}
