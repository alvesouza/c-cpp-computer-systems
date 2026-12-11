/* CS:APP Practice Problem 9.5 (List L12, Question 10): copy a file to stdout through mmap.
   Linux only (mmap); build: gcc -std=c17 -Wall -Wextra mmapcopy.c */
#define _DEFAULT_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static void die(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(int argc, char **argv)
{
    struct stat st;
    int fd;

    if (argc != 2) { fprintf(stderr, "usage: %s <filename>\n", argv[0]); exit(EXIT_FAILURE); }
    if ((fd = open(argv[1], O_RDONLY)) < 0) die(argv[1]);
    if (fstat(fd, &st) < 0) die("fstat");
    if (st.st_size == 0) return 0;                /* mmap of length 0 fails with EINVAL */

    char *p = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (p == MAP_FAILED) die("mmap");
    close(fd);                                    /* the mapping keeps the file referenced */

    size_t left = (size_t)st.st_size;
    char *q = p;
    while (left > 0) {                            /* stdout may be a pipe: short writes */
        ssize_t w = write(STDOUT_FILENO, q, left);
        if (w < 0) { if (errno == EINTR) continue; die("write"); }
        q += w; left -= (size_t)w;
    }
    if (munmap(p, (size_t)st.st_size) < 0) die("munmap");
    return 0;
}
