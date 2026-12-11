/* CS:APP Practice Problem 10.2 (List L12, Question 2): two opens, two file positions. */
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
    if (read(fd1, &c, 1) != 1 || read(fd2, &c, 1) != 1) { perror("read"); exit(1); }
    printf("c = %c\n", c);
    exit(0);
}
