/* TLPI Exercise 5-6 (List L12, Question 4): print the file after each write().
   O_BINARY only matters on Windows (no newline translation); POSIX has no text mode. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif

static const char *file = "tlpi5_6.out";

/* Print the whole file, NUL bytes shown as \0, read through a fresh descriptor. */
static void show(const char *after)
{
    char buf[64];
    int fd = open(file, O_RDONLY | O_BINARY);
    ssize_t n = read(fd, buf, sizeof buf);
    close(fd);
    printf("%-22s \"", after);
    for (ssize_t i = 0; i < n; i++)
        buf[i] ? putchar(buf[i]) : fputs("\\0", stdout);
    printf("\" (%d bytes)\n", (int)n);
}

int main(void)
{
    int fd1, fd2, fd3;

    fd1 = open(file, O_RDWR | O_CREAT | O_TRUNC | O_BINARY, S_IRUSR | S_IWUSR);
    fd2 = dup(fd1);
    fd3 = open(file, O_RDWR | O_BINARY);
    if (fd1 < 0 || fd2 < 0 || fd3 < 0) { perror("open/dup"); exit(1); }
    write(fd1, "Hello,", 6);  show("write(fd1, \"Hello,\")");
    write(fd2, "world", 6);   show("write(fd2, \"world\")");
    lseek(fd2, 0, SEEK_SET);
    write(fd1, "HELLO,", 6);  show("write(fd1, \"HELLO,\")");
    write(fd3, "Gidday", 6);  show("write(fd3, \"Gidday\")");
    return 0;
}
