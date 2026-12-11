/* TLPI Exercise 13-4 (List L12, Question 8): stdio buffer vs a direct write(). */
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("If I had more time, \n");
    write(STDOUT_FILENO, "I would have written you a shorter letter.\n", 43);
    return 0;
}
