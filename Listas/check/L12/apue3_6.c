/* APUE Exercise 3.6 (List L12, Question 5): O_APPEND, lseek, read and write.
   O_BINARY only matters on Windows; POSIX has no text mode. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif

int main(void)
{
    const char *file = "apue3_6.out";
    char buf[32];
    int fd = open(file, O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IRUSR | S_IWUSR);
    if (fd < 0 || write(fd, "abcdefghij", 10) != 10) { perror("create"); exit(1); }
    close(fd);

    if ((fd = open(file, O_RDWR | O_APPEND | O_BINARY)) < 0) { perror("open"); exit(1); }
    lseek(fd, 4, SEEK_SET);
    ssize_t n = read(fd, buf, 3);
    printf("read at offset 4: \"%.*s\"\n", (int)n, buf);
    lseek(fd, 0, SEEK_SET);
    write(fd, "XY", 2);
    printf("offset after write: %ld\n", (long)lseek(fd, 0, SEEK_CUR));
    lseek(fd, 0, SEEK_SET);
    n = read(fd, buf, sizeof buf);
    printf("file: \"%.*s\"\n", (int)n, buf);
    close(fd);
    return 0;
}
