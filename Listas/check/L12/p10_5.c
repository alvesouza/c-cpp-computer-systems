/* CS:APP Practice Problem 10.5 (List L12, Question 3): dup2 makes fd1 share fd2's file position. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    int fd1, fd2;
    char c;

    if ((fd1 = open("foobar.txt", O_RDONLY, 0)) < 0) { perror("open"); exit(1); }
    if ((fd2 = open("foobar.txt", O_RDONLY, 0)) < 0) { perror("open"); exit(1); }
    if (read(fd2, &c, 1) != 1) { perror("read"); exit(1); }
    if (dup2(fd2, fd1) < 0) { perror("dup2"); exit(1); }
    if (read(fd1, &c, 1) != 1) { perror("read"); exit(1); }
    printf("c = %c\n", c);
    exit(0);
}
