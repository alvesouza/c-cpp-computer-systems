/* The book's solution to Problem 2.30, verbatim. Correct only if x+y wraps: build with -fwrapv. */
int tadd_ok_book(int x, int y) {
    int sum = x+y;
    int neg_over = x < 0 && y < 0 && sum >= 0;
    int pos_over = x >= 0 && y >= 0 && sum < 0;
    return !neg_over && !pos_over;
}