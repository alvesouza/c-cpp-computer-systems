/* CS:APP Homework Problem 10.6 (List L12, Question 1), with open/close instead of the csapp wrappers. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    int fd1, fd2;

    if ((fd1 = open("foo.txt", O_RDONLY, 0)) < 0) { perror("foo.txt"); exit(1); }
    if ((fd2 = open("bar.txt", O_RDONLY, 0)) < 0) { perror("bar.txt"); exit(1); }
    close(fd2);
    if ((fd2 = open("baz.txt", O_RDONLY, 0)) < 0) { perror("baz.txt"); exit(1); }
    printf("fd2 = %d\n", fd2);
    (void)fd1;
    exit(0);
}
