/* TLPI Exercise 13-5 (List L12, Question 12): tail [-n num] file with lseek(), read(), write().
 *
 * The file is scanned backwards in BUF_SIZE blocks aligned to multiples of BUF_SIZE, so every
 * byte is read at most once and each read covers whole page-cache pages; the tail is then
 * copied forwards. Build: gcc -std=c17 -Wall -Wextra tail.c  [-DBUF_SIZE=16 to test small blocks]
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef _WIN32
#include <io.h>              /* _setmode: stop Windows turning \n into \r\n on stdout */
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif
#ifndef BUF_SIZE
#define BUF_SIZE 4096
#endif

static void die(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

/* Read exactly n bytes from the current offset of fd; the file must not shrink meanwhile. */
static void read_all(int fd, char *p, size_t n)
{
    while (n > 0) {
        ssize_t r = read(fd, p, n);
        if (r < 0) { if (errno == EINTR) continue; die("read"); }
        if (r == 0) { fputs("tail: file shrank while reading\n", stderr); exit(EXIT_FAILURE); }
        p += r; n -= (size_t)r;
    }
}

/* Write all n bytes, retrying on short counts and EINTR. */
static void write_all(int fd, const char *p, size_t n)
{
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w < 0) { if (errno == EINTR) continue; die("write"); }
        p += w; n -= (size_t)w;
    }
}

/* Offset at which the last n lines of fd (size bytes long) start. A final '\n' ends the
   last line, so the byte at size-1 is never counted as a line separator. */
static off_t tail_start(int fd, off_t size, long n)
{
    char buf[BUF_SIZE];
    long seen = 0;
    off_t end = size;                                   /* [end, size) already scanned */

    if (n == 0)
        return size;
    while (end > 0) {
        off_t start = (end - 1) / BUF_SIZE * BUF_SIZE;  /* aligned block below end */
        if (lseek(fd, start, SEEK_SET) < 0) die("lseek");
        read_all(fd, buf, (size_t)(end - start));
        for (off_t i = end - 1; i >= start; i--)
            if (i != size - 1 && buf[i - start] == '\n' && ++seen == n)
                return i + 1;
        end = start;
    }
    return 0;                                           /* fewer than n lines: whole file */
}

int main(int argc, char *argv[])
{
    long n = 10;
    const char *path;
    char *endp;

    if (argc == 2) {
        path = argv[1];
    } else if (argc == 4 && strcmp(argv[1], "-n") == 0) {
        errno = 0;
        n = strtol(argv[2], &endp, 10);
        if (errno || *endp || endp == argv[2] || n < 0) { fprintf(stderr, "tail: bad count %s\n", argv[2]); return 1; }
        path = argv[3];
    } else {
        fprintf(stderr, "usage: %s [-n num] file\n", argv[0]);
        return 1;
    }
#ifdef _WIN32
    _setmode(STDOUT_FILENO, O_BINARY);
#endif
    int fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) die(path);
    off_t size = lseek(fd, 0, SEEK_END);
    if (size < 0) die("lseek");
    off_t pos = tail_start(fd, size, n);
    if (lseek(fd, pos, SEEK_SET) < 0) die("lseek");

    char buf[BUF_SIZE];
    ssize_t r;
    while ((r = read(fd, buf, BUF_SIZE)) != 0) {
        if (r < 0) { if (errno == EINTR) continue; die("read"); }
        write_all(STDOUT_FILENO, buf, (size_t)r);
    }
    close(fd);
    return 0;
}
