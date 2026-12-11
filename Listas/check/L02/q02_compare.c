/* CS:APP 3e Practice Problem 2.21, evaluated by the compiler (int is 32 bits here). */
#include <stdio.h>

#define TYPE(e) _Generic((e), int: "int", unsigned: "unsigned", long: "long", \
                         long long: "long long", default: "other")
#define ROW(a, op, b) printf("%-32s %-9s %d\n", #a " " #op " " #b, TYPE((a) + (b)), (a) op (b))

int main(void) {
    ROW(-2147483647-1, ==, 2147483648U);
    ROW(-2147483647-1, <, 2147483647);
    ROW(-2147483647-1U, <, 2147483647);
    ROW(-2147483647-1, <, -2147483647);
    ROW(-2147483647-1U, <, -2147483647);
    printf("type of 2147483648 (no suffix): %s\n", TYPE(2147483648));
    return 0;
}