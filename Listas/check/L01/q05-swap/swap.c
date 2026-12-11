/* K&R Exercise 4-14: swap(t,x,y) interchanges two arguments of type t. */
#include <stdio.h>

#define swap(t, x, y) do { t swap_tmp_ = (x); (x) = (y); (y) = swap_tmp_; } while (0)

int main(void) {
    int a = 1, b = 2;
    double u = 0.5, v = -4.0;
    int arr[3] = {10, 20, 30};
    int i = 0;

    swap(int, a, b);
    swap(double, u, v);
    swap(int, arr[0], arr[2]);
    if (a > b)
        swap(int, a, b);        /* do-while(0) makes this safe before else */
    else
        printf("not reached\n");
    swap(int, arr[i], arr[1]);  /* arguments evaluated more than once: no side effects here */
    printf("a=%d b=%d u=%g v=%g arr={%d,%d,%d}\n", a, b, u, v, arr[0], arr[1], arr[2]);
    return 0;
}