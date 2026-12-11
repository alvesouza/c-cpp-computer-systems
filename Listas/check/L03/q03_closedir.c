/* L03 Q3 (Seacord, Effective C, ch. 6, Exercise 1): repair the use-after-free of Listing 6-4.
   DIR/closedir are system types, so a stand-in struct and close() are used to run the fix
   anywhere (MinGW has no <dirent.h> DIR with d_fd/d_buf members). */
#include <stdio.h>
#include <stdlib.h>

typedef struct { int d_fd; char *d_buf; } MY_DIR;

static int closed_fd = -1;
static int my_close(int fd) { closed_fd = fd; return 0; }

/* Fixed version: read everything needed from *dirp before freeing it. */
int my_closedir(MY_DIR *dirp) {
    int fd = dirp->d_fd;     /* copy out while dirp is still valid */
    free(dirp->d_buf);
    free(dirp);
    return my_close(fd);
}

int main(void) {
    MY_DIR *d = malloc(sizeof *d);
    if (!d) return 1;
    d->d_fd = 42;
    d->d_buf = malloc(64);
    int r = my_closedir(d);
    printf("closedir returned %d, closed fd %d\n", r, closed_fd);
    return !(r == 0 && closed_fd == 42);
}
