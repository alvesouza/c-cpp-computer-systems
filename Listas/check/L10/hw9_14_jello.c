/* CS:APP 3e Homework 9.14: change hello.txt from "Hello, world!\n" to "Jello, world!\n" with mmap.
 * POSIX (sys/mman.h): build and run on Linux/WSL, not on Windows/MinGW.
 *   printf 'Hello, world!\n' > hello.txt && cc -std=c17 -Wall -Wextra hw9_14_jello.c -o jello && ./jello && cat hello.txt */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    int fd = open("hello.txt", O_RDWR);
    if (fd < 0) { perror("open hello.txt"); return 1; }
    struct stat st;
    if (fstat(fd, &st) < 0) { perror("fstat"); return 1; }
    if (st.st_size == 0) { fprintf(stderr, "hello.txt is empty\n"); return 1; }
    char *p = mmap(NULL, (size_t)st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) { perror("mmap"); return 1; }
    close(fd);                              /* the mapping keeps the file open */
    p[0] = 'J';                             /* MAP_SHARED: the store reaches the file */
    if (msync(p, (size_t)st.st_size, MS_SYNC) < 0) { perror("msync"); return 1; }
    if (munmap(p, (size_t)st.st_size) < 0) { perror("munmap"); return 1; }
    return 0;
}
