/* CS:APP Practice Problem 10.1 (List L12, Question 1), with open/close instead of the csapp wrappers. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    int fd1, fd2;

    if ((fd1 = open("foo.txt", O_RDONLY, 0)) < 0) { perror("foo.txt"); exit(1); }
    close(fd1);
    if ((fd2 = open("baz.txt", O_RDONLY, 0)) < 0) { perror("baz.txt"); exit(1); }
    printf("fd2 = %d\n", fd2);
    exit(0);
}
